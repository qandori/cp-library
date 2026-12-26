#ifndef AFFINE_TREAP_BLOCK_HPP
#define AFFINE_TREAP_BLOCK_HPP

#include "range_affine.hpp"
#include "range_affine_sum_simd.hpp"
#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <optional>
#include <type_traits>
#include <vector>

#if defined(__AVX2__) && defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC push_options
#pragma GCC optimize("O3")
#endif
namespace reversible_treap_detail {

template<class T, int Width, int Limit, bool compact = false>
class AffineBlock {
	using U = unsigned;
	using Wide = std::uint64_t;
	using Vec = __m256i;
	using Action = range_affine_detail::Affine<T>;
	static constexpr bool modular = !std::is_same_v<T, Wide>;
	using Word = std::conditional_t<modular, U, Wide>;
	static constexpr U mod = modular ? Action::modulus : 3;
	static constexpr U inverse = [] {
		U x = mod;
		for (int i = 0; i < 5; ++i) x *= 2 - mod * x;
		return 0U - x;
	}();
	static constexpr Word missing = ~Word(0);
	static constexpr Word one = modular ? (Wide(1) << 32) % mod : 1;
	static_assert(Width >= 12 && Limit >= Width);
	static constexpr int minimum = Width / 6;
	struct Transform { Word a, b; };
	using Cell = std::conditional_t<compact, U, Word>;
	using Cells = std::array<Cell, 2 * Width + 16>;
	struct alignas(64) AlignedCells : Cells {};
	using Buffer = std::conditional_t<modular, AlignedCells, Cells>;
	using Tree = range_affine_sum_detail::SimdTree<mod>;
public:
	static constexpr int capacity = Limit;
	struct Pool {
		std::vector<Buffer> blocks;
		std::vector<int> free;
		std::vector<Word> cached;
		int acquire() {
			if (free.empty()) {
				blocks.emplace_back();
				if constexpr (compact) cached.push_back(missing);
				return int(blocks.size()) - 1;
			}
			int i = free.back();
			if constexpr (compact) cached[i] = missing;
			free.pop_back();
			return i;
		}
		void clear() { blocks.clear(); free.clear(); cached.clear(); }
		void reserve(std::size_t n) {
			blocks.reserve(2 * n / Width + 4);
			if constexpr (compact) cached.reserve(2 * n / Width + 4);
		}
		std::size_t bytes() const {
			return blocks.capacity() * sizeof(Buffer) + free.capacity() * sizeof(int) + cached.capacity() * sizeof(Word);
		}
	};

private:
	std::vector<U> pos, tag;
	std::vector<Word> sums, scale, shift;
	int count = 0, streak = 0;
	Word all = 0;
	bool applied = false, indexed = false, deferred = false;
	Tree cache;

	static Word encode(T x) {
		if constexpr (modular) return U(x.val());
		else return x;
	}
	static T decode(Word x) {
		if constexpr (modular) {
			if (x >= mod) x -= mod;
			return T(x);
		}
		else return x;
	}
	static Word reduce(Wide x) {
		if constexpr (modular) return x % mod;
		else return x;
	}
	static Word add(Word a, Word b) {
		Word x = a + b;
		if constexpr (modular) return x < 2 * mod ? x : x - 2 * mod;
		else return x;
	}
	static Word sub(Word a, Word b) {
		if constexpr (modular) return add(a, 2 * mod - b);
		else return a - b;
	}
	static Word multiply(Word a, Word b) {
		Wide x = Wide(a) * b;
		if constexpr (modular) return (x + Wide(U(x) * inverse) * mod) >> 32;
		else return x;
	}
	static Word scaled(Word x) { return reduce(Wide(x) * one); }
	static Transform compose(Transform f, Transform g) {
		return {multiply(f.a, g.a), add(multiply(f.a, g.b), f.b)};
	}
	static Vec load(const void *x) { return _mm256_loadu_si256(reinterpret_cast<const Vec *>(x)); }
	static void store(void *x, Vec v) { _mm256_storeu_si256(reinterpret_cast<Vec *>(x), v); }
	static Vec mask(int n) {
		return _mm256_cmpgt_epi32(_mm256_set1_epi32(n), _mm256_setr_epi32(0, 1, 2, 3, 4, 5, 6, 7));
	}
	static Vec accumulate(Vec x, Vec y) {
		return _mm256_add_epi64(_mm256_add_epi64(x, _mm256_and_si256(y, _mm256_set1_epi64x(0xffffffff))), _mm256_srli_epi64(y, 32));
	}
	static Wide horizontal(Vec x) {
		auto half = _mm_add_epi64(_mm256_castsi256_si128(x), _mm256_extracti128_si256(x, 1));
		return Wide(_mm_cvtsi128_si64(half)) + _mm_extract_epi64(half, 1);
	}
	template<class V>
	static Wide total(const V *p, int n) {
		if constexpr (sizeof(V) == 4) {
			Vec s = _mm256_setzero_si256();
			int i = 0;
#pragma GCC unroll 2
			for (; i + 16 <= n; i += 16) s = accumulate(s, _mm256_add_epi32(load(p + i), load(p + i + 8)));
			if (i + 8 <= n) { s = accumulate(s, load(p + i)); i += 8; }
			return horizontal(accumulate(s, _mm256_and_si256(mask(n - i), load(p + i))));
		} else {
			Word s = 0;
			for (int i = 0; i < n; ++i) s += p[i];
			return s;
		}
	}
	template<class V>
	static Word sum(const V *p, int n) { return reduce(total(p, n)); }
	static Vec translation_bias(Word b) { return _mm256_set1_epi32(U((Wide(b) << 32) / mod) + 1); }
	static Vec broadcast(Vec x, const typename Tree::Factor &a, Vec b = _mm256_setzero_si256()) {
		Vec odd = _mm256_srli_epi64(x, 32), m = _mm256_set1_epi32(mod);
		Vec z = _mm256_add_epi32(_mm256_mullo_epi32(x, a.inverse_product), b);
		auto half = [&](Vec v, Vec q) {
			return _mm256_add_epi64(_mm256_mul_epu32(v, a.multiplier), _mm256_mul_epu32(q, m));
		};
		return _mm256_blend_epi32(_mm256_srli_epi64(half(x, z), 32), half(odd, _mm256_srli_epi64(z, 32)), 0xaa);
	}
	static Vec mapped_sum(Vec x, Vec n, Vec a, Vec b) {
		auto half = [&](Vec u, Vec v) {
			Vec p = _mm256_add_epi64(_mm256_mul_epu32(u, a), _mm256_mul_epu32(v, b));
			Vec q = _mm256_mul_epu32(p, _mm256_set1_epi32(inverse));
			return _mm256_add_epi64(p, _mm256_mul_epu32(q, _mm256_set1_epi32(mod)));
		};
		Vec lo = half(x, n);
		Vec hi = half(_mm256_srli_epi64(x, 32), _mm256_shuffle_epi32(n, 0xf5));
		return _mm256_blend_epi32(_mm256_shuffle_epi32(lo, 0xf5), hi, 0xaa);
	}
	template<bool tail = false>
	static void transform(Cell *p, int n, Transform f) {
		if constexpr (modular) {
			auto m = Tree::factor(f.a);
			Vec b = translation_bias(f.b);
			int i = 0;
#pragma GCC unroll 4
			for (; i + (tail ? 1 : 8) <= n; i += 8) store(p + i, broadcast(load(p + i), m, b));
			if (!tail && i < n) {
				Vec v = load(p + i);
				store(p + i, _mm256_blendv_epi8(v, broadcast(v, m, b), mask(n - i)));
			}
		} else {
			for (int i = 0; i < n; ++i) p[i] = f.a * p[i] + f.b;
		}
	}
	template<bool subtract = false, class V>
	static void invert(V *p, int n, U offset = 0) {
		constexpr int lanes = 32 / sizeof(V);
		auto map = [&](Vec x) {
			if constexpr (sizeof(V) == 4) {
				Vec y = _mm256_permutevar8x32_epi32(x, _mm256_setr_epi32(7, 6, 5, 4, 3, 2, 1, 0));
				if constexpr (subtract) return _mm256_sub_epi32(_mm256_set1_epi32(offset), y);
				else return y;
			} else return _mm256_permute4x64_epi64(x, 27);
		};
		if (n < lanes) {
			for (int i = 0, j = n - 1; i <= j; ++i, --j) {
				V x = p[i], y = p[j];
				p[i] = subtract ? offset - y : y;
				p[j] = subtract ? offset - x : x;
			}
			return;
		}
		int end = (n - 1) / (2 * lanes) * lanes;
		int a = std::min(end, (n - lanes) / 2), b = n - lanes - a;
		Vec left = load(p + a), right = load(p + b);
		for (int i = 0; i < end; i += lanes) {
			int j = n - lanes - i;
			Vec x = load(p + i), y = load(p + j);
			store(p + i, map(y));
			store(p + j, map(x));
		}
		store(p + a, map(right));
		store(p + b, map(left));
	}
	static Vec reversed_lanes(Vec x) {
		if constexpr (sizeof(Cell) == 4) return _mm256_permutevar8x32_epi32(x, _mm256_setr_epi32(7, 6, 5, 4, 3, 2, 1, 0));
		else return _mm256_permute4x64_epi64(x, 27);
	}
	static void reverse_copy(const Cell *from, int n, Cell *to) {
		constexpr int lanes = 32 / sizeof(Cell);
		if (n < lanes) {
			for (int i = 0; i < n; ++i) to[i] = from[n - i - 1];
			return;
		}
		for (int i = 0; i < n - lanes; i += lanes) store(to + i, reversed_lanes(load(from + n - i - lanes)));
		store(to + n - lanes, reversed_lanes(load(from)));
	}
	void displace(int i, int delta) {
		for (int j = i + 1, end = count; j <= end; j += 8) {
			auto p = pos.data() + j;
			store(p, _mm256_add_epi32(load(p), _mm256_set1_epi32(delta)));
		}
	}
	int length(int i) const { return int(pos[i + 1] - pos[i]); }
	int finish_search(int x, U p) const {
		auto lanes = [&](int i) {
			return _mm256_movemask_ps(_mm256_castsi256_ps(_mm256_cmpgt_epi32(load(pos.data() + i), _mm256_set1_epi32(p))));
		};
		unsigned m = lanes(x + 1) | (lanes(x + 9) << 8);
		return x + std::countr_zero(m | 65536u);
	}
	int locate(U p) const {
		int x = 0;
		for (int h = count; h > 16; h = (h + 1) / 2) {
			int y = x + h / 2;
			if (pos[y] <= p) x = y;
		}
		return std::min(count - 1, finish_search(x, p));
	}
	std::pair<int, int> endpoints(U l, U r) const {
		int x = 0, y = 0;
		for (int h = count; h > 16; h = (h + 1) / 2) {
			if (pos[x + h / 2] <= l) x += h / 2;
			if (pos[y + h / 2] <= r) y += h / 2;
		}
		return {finish_search(x, l), finish_search(y, r)};
	}
	bool reversed(int i) const { return int(tag[i]) < 0; }
	U slot(int i) const { return reversed(i) ? ~tag[i] : tag[i]; }
	Cell *data(Pool &pool, int i) const { return pool.blocks[slot(i)].data(); }
	Word cached_sum(Pool &pool, int i) const {
		Word &x = pool.cached[slot(i)];
		if (x == missing) x = sum(data(pool, i), length(i));
		return x;
	}
	void invalidate(Pool &pool, int i) {
		if constexpr (compact) if (deferred) pool.cached[slot(i)] = missing;
	}
	void count_reverse(Pool &pool) {
		if constexpr (compact) {
			streak = std::min(streak + 1, 64);
			if (streak < 64 || deferred) return;
			for (int i = 0; i < count; ++i) pool.cached[slot(i)] = sums[i];
			deferred = true;
		}
	}
	void count_query(Pool &pool) {
		if constexpr (compact) {
			streak = std::max(0, streak - 16);
			if (streak || !deferred) return;
			for (int i = 0; i < count; ++i) sums[i] = cached_sum(pool, i);
			deferred = false;
		}
	}
	void flush(Pool &pool, int i) {
		invalidate(pool, i);
		if constexpr (!compact) if (applied && (scale[i] != one || shift[i])) {
			transform<true>(data(pool, i), length(i), {scale[i], shift[i]});
			scale[i] = one;
			shift[i] = 0;
		}
	}
	void expose(Pool &pool, int i) {
		flush(pool, i);
		if (reversed(i)) {
			tag[i] = ~tag[i];
			Cell *x = data(pool, i);
			invert(x, length(i));
		}
	}
	void start_index(Pool &pool) {
		if constexpr (modular) {
			std::vector<U> values(size());
			for (int i = 0; i < count; ++i) {
				expose(pool, i);
				std::copy_n(data(pool, i), length(i), values.data() + pos[i]);
			}
			cache.build(values);
			indexed = true;
		}
	}
	void stop_index(Pool &pool) {
		if constexpr (modular) {
			streak = 0;
			if (!indexed) return;
			std::vector<U> values(size());
			cache.copy_to(values.data(), size());
			for (int i = 0; i < count; ++i) {
				Cell *x = data(pool, i);
				std::copy_n(values.data() + pos[i], length(i), x);
				sums[i] = sum(x, length(i));
			}
			cache = {};
			indexed = false;
		}
	}
	void ensure(int n) {
		if (int(pos.size()) >= n + 16) return;
		std::size_t slots = std::bit_ceil(unsigned(n)) + 16;
		pos.reserve(slots);
		tag.reserve(slots);
		sums.reserve(slots);
		scale.reserve(slots);
		shift.reserve(slots);
		pos.resize(slots);
		tag.resize(slots);
		sums.resize(slots);
		scale.resize(slots, one);
		shift.resize(slots);
	}
	template<class V>
	static void slide(V &v, int dest, int from, int n) {
		std::memmove(v.data() + dest, v.data() + from, sizeof(v[0]) * n);
	}
	void slide(int dest, int from, int n) {
		slide(pos, dest, from, n + 1);
		slide(tag, dest, from, n);
		slide(sums, dest, from, n);
		if constexpr (!compact) if (applied) {
			slide(scale, dest, from, n);
			slide(shift, dest, from, n);
		}
	}
	void split_buffer(Pool &pool, int i, int h) {
		expose(pool, i);
		int n = length(i);
		ensure(count + 1);
		slide(i + 2, i + 1, count - i - 1);
		++count;
		pos[i + 1] = pos[i] + h;
		tag[i + 1] = pool.acquire();
		scale[i + 1] = one;
		shift[i + 1] = 0;
		std::copy_n(data(pool, i) + h, n - h, data(pool, i + 1));
		sums[i + 1] = sum(data(pool, i + 1), n - h);
		sums[i] = sub(sums[i], sums[i + 1]);
	}
	void fix(Pool &pool, int i) {
		int n = length(i);
		if (n > Width) split_buffer(pool, i, n / 2);
		else if (n < minimum && count > 1) {
			if (i == count - 1) --i;
			expose(pool, i);
			expose(pool, i + 1);
			int m = length(i), z = length(i + 1);
			Cell *x = data(pool, i), *y = data(pool, i + 1);
			Word merged = add(sums[i], sums[i + 1]);
			if (m + z > Width) {
				int h = (m + z) / 2;
				if (m < h) {
					std::copy_n(y, h - m, x + m);
					std::memmove(y, y + h - m, sizeof(Cell) * (z + m - h));
				} else {
					std::memmove(y + m - h, y, sizeof(Cell) * z);
					std::copy_n(x + h, m - h, y);
				}
				pos[i + 1] = pos[i] + h;
				sums[i] = sum(x, h);
				sums[i + 1] = sub(merged, sums[i]);
			} else {
				std::copy_n(y, z, x + m);
				sums[i] = merged;
				pool.free.push_back(tag[i + 1]);
				slide(i + 1, i + 2, count - i - 2);
				--count;
			}
		}
	}
	Word read(Pool &pool, int i, int l, int n) const {
		if (n == length(i)) return compact && deferred ? cached_sum(pool, i) : sums[i];
		if (reversed(i)) l = length(i) - l - n;
		Word s = sum(data(pool, i) + l, n);
		if constexpr (compact) return s;
		else return add(multiply(scale[i], s), reduce(Wide(shift[i]) * n));
	}
	void edit(Pool &pool, int i, int l, int n, Transform f) {
		if (reversed(i)) l = length(i) - l - n;
		Cell *x = data(pool, i);
		Transform g{scale[i], shift[i]};
		if (g.a != one || g.b) {
			transform(x, l, g);
			transform<true>(x + l + n, length(i) - l - n, g);
			f = compose(f, g);
			scale[i] = one;
			shift[i] = 0;
		}
		transform(x + l, n, f);
		Word h = sum(x, length(i));
		all = add(sub(all, sums[i]), h);
		sums[i] = h;
	}
	void apply_whole(int l, int r, Transform f) {
		if constexpr (modular) {
			auto m = Tree::factor(f.a);
			Vec offset = _mm256_set1_epi32(scaled(f.b));
			Vec b = translation_bias(f.b), previous = _mm256_setzero_si256();
			const U *lengths = pos.data();
			U *v = sums.data(), *a = scale.data(), *t = shift.data();
			auto step = [&](int i, bool full) {
				Vec n = _mm256_sub_epi32(load(lengths + i + 1), load(lengths + i));
				Vec x = load(v + i), y = load(a + i), z = load(t + i);
				Vec valid = mask(r - i);
				previous = accumulate(previous, full ? x : _mm256_and_si256(valid, x));
				auto update = [&](U *dst, Vec old, Vec next) {
					store(dst + i, full ? next : _mm256_blendv_epi8(old, next, valid));
				};
				update(v, x, mapped_sum(x, n, m.multiplier, offset));
				update(a, y, broadcast(y, m));
				update(t, z, broadcast(z, m, b));
			};
			int i = l;
#pragma GCC unroll 2
			for (; i + 8 <= r; i += 8) step(i, true);
			if (i < r) step(i, false);
			U old = reduce(horizontal(previous));
			all = add(sub(all, old), add(multiply(f.a, old), reduce(Wide(f.b) * (pos[r] - pos[l]))));
		} else {
			for (int i = l; i < r; ++i) {
				Word next = sums[i] * f.a + length(i) * f.b;
				all += next - sums[i];
				sums[i] = next;
				scale[i] *= f.a;
				shift[i] = shift[i] * f.a + f.b;
			}
		}
	}
	void copy_slots(int dest, const AffineBlock &other, int from, int n, U start) {
		ensure(dest + n);
		for (int i = 0; i <= n; ++i) pos[dest + i] = start + other.pos[from + i] - other.pos[from];
		std::copy_n(other.tag.data() + from, n, tag.data() + dest);
		std::copy_n(other.sums.data() + from, n, sums.data() + dest);
		std::copy_n(other.scale.data() + from, n, scale.data() + dest);
		std::copy_n(other.shift.data() + from, n, shift.data() + dest);
		count = dest + n;
		applied = applied || other.applied;
	}
public:
	int size() const { return count ? int(pos[count]) : 0; }
	T all_prod() const { return decode(all); }
	std::size_t bytes() const {
		return (pos.capacity() + tag.capacity()) * sizeof(U) + (sums.capacity() + scale.capacity() + shift.capacity()) * sizeof(Word)
			+ (indexed ? cache.bytes() : 0);
	}
	void build(Pool &pool, const T *values, int n) {
		count = (n - 1) / (Width * 3 / 4) + 1;
		ensure(count);
		for (int i = 0; i <= count; ++i) pos[i] = Wide(n) * i / count;
		all = 0;
		for (int i = 0; i < count; ++i) {
			tag[i] = pool.acquire();
			Cell *x = data(pool, i);
			for (int j = 0; j < length(i); ++j) x[j] = encode(values[pos[i] + j]);
			sums[i] = sum(x, length(i));
			all = add(all, sums[i]);
		}
	}
	void split(Pool &pool, int p, AffineBlock &other) {
		stop_index(pool);
		int i = locate(p);
		if (U(p) != pos[i]) {
			split_buffer(pool, i, p - pos[i]);
			++i;
		}
		other.copy_slots(0, *this, i, count - i, 0);
		count = i;
		other.all = sum(other.sums.data(), other.count);
		all = sub(all, other.all);
		fix(pool, count - 1);
		other.fix(pool, 0);
	}
	void append(Pool &pool, AffineBlock &other) {
		stop_index(pool);
		other.stop_index(pool);
		int i = count;
		copy_slots(i, other, 0, other.count, pos[i]);
		all = add(all, other.all);
		other.count = 0;
		other.all = 0;
		if (length(i - 1) < minimum) fix(pool, i - 1);
		else if (length(i) < minimum) fix(pool, i);
	}
	void insert(Pool &pool, int p, T value) {
		stop_index(pool);
		if (!count) { build(pool, &value, 1); return; }
		int i = locate(p), n = length(i);
		flush(pool, i);
		p -= pos[i];
		if (reversed(i)) p = n - p;
		Cell *x = data(pool, i);
		Word v = encode(value);
		std::memmove(x + p + 1, x + p, sizeof(Cell) * (n - p));
		x[p] = v;
		sums[i] = add(sums[i], v);
		all = add(all, v);
		displace(i, 1);
		if (n == Width) fix(pool, i);
	}
	T erase(Pool &pool, int p) {
		stop_index(pool);
		int i = locate(p), n = length(i);
		p -= pos[i];
		if (reversed(i)) p = n - 1 - p;
		Cell *x = data(pool, i);
		Word v = x[p];
		invalidate(pool, i);
		if (applied) v = add(multiply(scale[i], v), shift[i]);
		std::memmove(x + p, x + p + 1, sizeof(Cell) * (n - p - 1));
		sums[i] = sub(sums[i], v);
		all = sub(all, v);
		displace(i, -1);
		if (n <= minimum) fix(pool, i);
		return decode(v);
	}
	void reverse(Pool &pool, int l, int r) {
		stop_index(pool);
		count_reverse(pool);
		auto [i, j] = endpoints(l, r - 1);
		if (i == j) {
			Cell *p = data(pool, i) + (reversed(i) ? pos[i + 1] - r : l - pos[i]);
			invert(p, r - l);
			return;
		}
		__builtin_prefetch(data(pool, i), 1);
		__builtin_prefetch(data(pool, j), 1);
		int left = l - pos[i], right = pos[j + 1] - r;
		int u = pos[i + 1] - l, v = r - pos[j];
		flush(pool, i);
		flush(pool, j);
		bool swap_ends = reversed(i);
		bool outside = swap_ends && !reversed(j);
		int first = swap_ends ? j : i, last_slot = swap_ends ? i : j;
		if (outside) {
			std::swap(left, v);
			std::swap(right, u);
		} else if (swap_ends) {
			std::swap(left, right);
			std::swap(u, v);
		}
		Cell *x = data(pool, first) + left, *y = data(pool, last_slot);
		const bool paired = reversed(first) != reversed(last_slot);
		if (paired) {
			int k = 0;
			y += right;
			for (; k < std::min(u, v); k += 32 / sizeof(Cell)) {
				Vec a = load(x + k);
				Vec b = load(y + k);
				store(x + k, b);
				store(y + k, a);
			}
			if (v > k) std::copy(y + k, y + v, x + k);
			else if (u > k) std::copy(x + k, x + u, y + k);
		} else {
			alignas(32) Cell scratch[Width];
			std::copy_n(x, u, scratch);
			reverse_copy(y, v, x);
			std::memmove(y + u, y + v, right * sizeof(Cell));
			reverse_copy(scratch, u, y);
		}
		if (!compact || !deferred) {
			Word aggregate = add(sums[i], sums[j]);
			if (left + v < u + right) {
				sums[first] = sum(data(pool, first), left + v);
				sums[last_slot] = sub(aggregate, sums[first]);
			} else {
				sums[last_slot] = sum(data(pool, last_slot), u + right);
				sums[first] = sub(aggregate, sums[last_slot]);
			}
		}
		if (outside) {
			U temp = tag[i];
			tag[i] = ~tag[j];
			tag[j] = ~temp;
			if (!compact || !deferred) std::swap(sums[i], sums[j]);
		}
		invert<true>(pos.data() + i + 1, j - i, l + r);
		invert<true>(tag.data() + i + 1, j - i - 1, ~0u);
		if (!compact || !deferred) invert(sums.data() + i + 1, j - i - 1);
		if constexpr (!compact) if (applied) {
			invert(scale.data() + i + 1, j - i - 1);
			invert(shift.data() + i + 1, j - i - 1);
		}
		if (swap_ends && !outside) { std::swap(left, right); std::swap(u, v); }
		if (right + u > Width || right + u < minimum) fix(pool, j);
		if (left + v > Width || left + v < minimum) fix(pool, i);
	}
	T prod(Pool &pool, int l, int r) {
		if constexpr (modular) if (indexed) return decode(cache.prod(l, r));
		count_query(pool);
		auto [i, j] = endpoints(l, r - 1);
		if (i == j) return decode(read(pool, i, l - pos[i], r - l));
		__builtin_prefetch(data(pool, i));
		__builtin_prefetch(data(pool, j));
		Wide inner = 0;
		if (compact && deferred) {
			for (int k = i + 1; k < j; ++k) inner += cached_sum(pool, k);
		} else inner = total(sums.data() + i + 1, j - i - 1);
		return decode(reduce(inner + read(pool, i, l - pos[i], pos[i + 1] - l) + read(pool, j, 0, r - pos[j])));
	}
	void apply(Pool &pool, int l, int r, const Action &action) requires (!compact) {
		Transform f{encode(action.a), encode(action.b)};
		if constexpr (modular) {
			if (!indexed && ++streak >= 128 + size() / 32) start_index(pool);
			if (indexed) {
				cache.apply(l, r, f.a, f.b);
				all = cache.all_prod();
				return;
			}
		}
		applied = true;
		auto [i, j] = endpoints(l, r - 1);
		f.a = scaled(f.a);
		if (i == j) { edit(pool, i, l - pos[i], r - l, f); return; }
		__builtin_prefetch(data(pool, j), 1);
		edit(pool, i, l - pos[i], pos[i + 1] - l, f);
		edit(pool, j, 0, r - pos[j], f);
		apply_whole(i + 1, j, f);
	}
	void set(Pool &pool, int p, T value) { apply(pool, p, p + 1, {T(0), value}); }
	void collect(Pool &pool, std::vector<T> &out, bool release = false) {
		stop_index(pool);
		for (int i = 0; i < count; ++i) {
			expose(pool, i);
			auto *x = data(pool, i);
			for (int j = 0; j < length(i); ++j) out.push_back(decode(x[j]));
			if (release) pool.free.push_back(tag[i]);
		}
	}
};

template<int Width, int Limit>
class WideBlock : private AffineBlock<std::uint64_t, Width, Limit> {
	using T = std::uint64_t;
	using Base = AffineBlock<T, Width, Limit>;
	using Small = AffineBlock<T, Width, Limit, true>;
	std::optional<Small> small;
public:
	static constexpr int capacity = Limit;
	struct Pool : Base::Pool {
		typename Small::Pool compact;
		void reserve(std::size_t n) { compact.reserve(n); }
		void clear() { Base::Pool::clear(); compact.clear(); }
		std::size_t bytes() const { return Base::Pool::bytes() + compact.bytes(); }
	};
private:
	void expand(Pool &pool) {
		if (!small) return;
		std::vector<T> values;
		values.reserve(size());
		small->collect(pool.compact, values, true);
		small.reset();
		Base::build(pool, values.data(), int(values.size()));
	}
public:
	int size() const { return small ? small->size() : Base::size(); }
	T all_prod() const { return small ? small->all_prod() : Base::all_prod(); }
	std::size_t bytes() const { return small ? small->bytes() : Base::bytes(); }
	void build(Pool &pool, const T *values, int n) {
		if (*std::max_element(values, values + n) <= 0x7fffffff)
			small.emplace().build(pool.compact, values, n);
		else Base::build(pool, values, n);
	}
	void reverse(Pool &pool, int l, int r) {
		if (small) small->reverse(pool.compact, l, r);
		else Base::reverse(pool, l, r);
	}
	T prod(Pool &pool, int l, int r) {
		return small ? small->prod(pool.compact, l, r) : Base::prod(pool, l, r);
	}
	void collect(Pool &pool, std::vector<T> &out) {
		if (small) small->collect(pool.compact, out);
		else Base::collect(pool, out);
	}
	void insert(Pool &pool, int p, T v) {
		if (small && v <= 0x7fffffff) small->insert(pool.compact, p, v);
		else { expand(pool); Base::insert(pool, p, v); }
	}
	T erase(Pool &pool, int p) {
		if (small && size() > 1) return small->erase(pool.compact, p);
		expand(pool);
		return Base::erase(pool, p);
	}
	void split(Pool &pool, int p, WideBlock &b) {
		expand(pool);
		Base::split(pool, p, b);
	}
	void append(Pool &pool, WideBlock &b) {
		expand(pool);
		b.expand(pool);
		Base::append(pool, b);
	}
	void apply(Pool &pool, int l, int r, const range_affine_detail::Affine<T> &f) {
		expand(pool);
		Base::apply(pool, l, r, f);
	}
	void set(Pool &pool, int p, T x) { apply(pool, p, p + 1, {T(0), x}); }
};
}
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC pop_options
#endif
#endif
#endif
