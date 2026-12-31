#ifndef CP_COMPONENTS_POLYNOMIAL_PRODUCT_998244353_HPP
#define CP_COMPONENTS_POLYNOMIAL_PRODUCT_998244353_HPP
#include "ntt_mod_998244353.hpp"
#include "../math/mint.hpp"
#include <algorithm>
#include <bit>
#include <cstddef>
#include <cstring>
#include <new>
#include <vector>
#if CP_GCC_LINUX64
namespace polynomial_detail::small_product {
struct Buckets {
	using Word = unsigned;
	static constexpr int leaf_bits = 5, leaf_size = 1 << leaf_bits;
	fps_detail::FpsWords arena;
	Word *pool;
	Word capacity, cursor[leaf_size], block_end[leaf_size]{}, used_words = 0;
	Word degree = 0;
	struct Pack {
		Word pos;
		int d;
	};
	Pack *packs;
	void new_block(Word d) {
		Word prev = block_end[d];
		cursor[d] = used_words + 16;
		pool[used_words + 15] = prev;
		used_words = block_end[d] = cursor[d] + capacity * (d + 1);
	}
	explicit Buckets(Word count) {
		constexpr Word limit = (1u << 23) - 1;
		count = std::min(count, limit);
		capacity = count >= 4096 ? 512 : 16;
		std::size_t n = leaf_size + count / 8;
		std::size_t cap = count + std::min<std::size_t>(limit, std::size_t(count) * 31) +
						  (leaf_size * (leaf_size + 1) / 2) * capacity + 16 * (leaf_size + count / capacity) + 16;
		const std::size_t bytes = cap * sizeof(Word) + n * sizeof(Pack);
		arena = fps_detail::allocate_fps_words(bytes / sizeof(Word));
		auto storage = ::new (static_cast<void *>(arena.get())) std::byte[bytes];
		packs = ::new (static_cast<void *>(storage)) Pack[n];
		pool = ::new (static_cast<void *>(storage + n * sizeof(Pack))) Word[cap];
		for (int d = 0; d < leaf_size; d++) new_block(d);
	}
	void append(const Word *p, int d) {
		assert(d > 0 && d < leaf_size);
		Word pos = cursor[d];
		std::memcpy(pool + pos, p, (d + 1) * sizeof(Word));
		degree += d;
		cursor[d] = pos + d + 1;
		if (cursor[d] == block_end[d]) [[unlikely]]
			new_block(d);
	}
	void skip_empty_block(Word d) {
		if (block_end[d] - cursor[d] == capacity * (d + 1)) cursor[d] = block_end[d] = pool[cursor[d] - 1];
	}
};
}
#pragma GCC push_options
_Pragma("GCC target(\"avx2\")")
#pragma GCC optimize("O3,no-unroll-loops,schedule-insns,sched-pressure,no-expensive-optimizations")
namespace polynomial_detail::small_product {
using namespace ntt_mod_detail::large998;

struct Product : Buckets {
	using I = __m256i;
	inline V canonical(V x) { return V(_mm256_min_epu32(I(x), I(x + P))); }
	inline V montgomery(V x, V y) {
		auto e = reduce(mul32(x, y)), o = reduce(mul32(V(L(x) >> 32), V(L(y) >> 32)));
		return V(_mm256_blend_epi32(I(e >> 32), I(o), 170));
	}
	static constexpr U R = mult(radix, radix);

	Factor leaf_scale[leaf_size];
	Factor *table = nullptr;
	Engine<> engine{};

	void init(U n) {
		engine.r = table;
		for (int j = 0; j < leaf_size; j++) {
			U shift = power(R, j);
			leaf_scale[j] = Factor::make(mult(shift, power(radix, leaf_bits + 1)));
		}
		engine.init(n);
		V a[2 * leaf_size]{};
		transform_leaf(a);
		for (int i = 0; i < 2 * leaf_size; i++) leaf_offset[i] = balanced(fold(a[i] - midpoint))[0];
	}
	U leaf_offset[2 * leaf_size];
	void transform_leaf(V *a) {
		std::copy_n(a, leaf_size, a + leaf_size);
		int s = leaf_size;
		while (s >= 4) {
			s /= 4;
			stage<false>(a, 2 * leaf_size, s, 0);
		}
		if (s == 2)
			for (int i = 0; i < 2 * leaf_size; i += 2) {
				V x = shrink(a[i]), y = table[i / 2](a[i + 1]);
				a[i] = x + y;
				a[i + 1] = x - y;
			}
	}
	U *inverse_offset, *forward_offset;
	Factor *negative_inverse_root;
	Factor even_scale[24], odd_scale[24];
	void prepare_offsets(U n) {

		negative_inverse_root[0] = Factor::make(P - 1);
		for (U i = 1; i < n; i *= 2)
			for (U j = 0; j < i; j++) negative_inverse_root[i + j] = table[2 * i - 1 - j];

		inverse_offset[2] = midpoint;
		inverse_offset[3] = 0;
		forward_offset[2] = 0u - 1;
		forward_offset[3] = 0;
		for (U k = 2; k < n; k *= 2) {
			if (k < 8) {
				for (U i = 0; i < k; i++) {
					U c = inverse_offset[k + i];
					if (c >= P) c += P;
					U s = unshift(c), v = sub(mult(s, value(table[i])), midpoint);
					inverse_offset[2 * (k + i)] = center(half(add(s, v)));
					inverse_offset[2 * (k + i) + 1] = center(half(sub(s, v)));
					U x = forward_offset[k + i];
					if (x >= P) x += P;
					U p = shift_value(x), q = scale_value(x, mult(value(table[k + i]), inverse_radix));
					forward_offset[2 * (k + i)] = center(add(p, q));
					forward_offset[2 * (k + i) + 1] = center(sub(p, q));
				}
			} else
				for (U i = 0; i < k; i += 8) {
					auto multiply_roots = [&](V x, U off) {
						V l, h;
						std::memcpy(&l, table + off, sizeof(V));
						std::memcpy(&h, table + off + 4, sizeof(V));
						V lo = __builtin_shufflevector(l, h, 0, 2, 4, 6, 8, 10, 12, 14);
						V hi = __builtin_shufflevector(l, h, 1, 3, 5, 7, 9, 11, 13, 15);
						return multiply_factor(x, lo, hi);
					};
					auto interleave = [&](U *ptr, V a, V b) {
						a = balanced(a);
						b = balanced(b);
						store(ptr, __builtin_shufflevector(a, b, 0, 8, 1, 9, 2, 10, 3, 11));
						store(ptr + 8, __builtin_shufflevector(a, b, 4, 12, 5, 13, 6, 14, 7, 15));
					};
					V u = load(inverse_offset + k + i);
					V t = Factor::make(mult(R, radix / 2)).unshifted(u + (midpoint - bias)) + midpoint;
					V x = shrink(t), y = multiply_roots(t, i);
					V a = fold(x + y - (bias + midpoint / 2)), b = fold(x - y + (bias + midpoint / 2));
					interleave(inverse_offset + 2 * (k + i), a, b);
					V r = load(forward_offset + k + i);
					V p = shrink(r), q = multiply_roots(r, k + i);
					interleave(forward_offset + 2 * (k + i), p + q, p - q);
				}
		}
		for (int k = 1; k <= std::countr_zero(n); ++k) {
			U v = mult(power(radix, 2 * k - 1), power(1u << k, P - 2));
			even_scale[k] = Factor::make(v);
			odd_scale[k] = Factor::make(mult(v, root4));
		}
	}
	template <bool backward, int stride = 0>
	[[gnu::noinline]] void radix_four(V *__restrict__ a, int n, int s, int base) {
		if constexpr (stride) s = stride;
		for (int i = 0; i < n; i += 4 * s, ++base) {
			auto node = backward ? Node{negative_inverse_root[base], negative_inverse_root[base * 2],
										negative_inverse_root[base * 2 + 1]}
								 : engine.f(base);
			for (int j = 0; j < s; j++) {
				V *p = a + i + j;
				V a0 = p[0], a1 = p[s], a2 = p[2 * s], a3 = p[3 * s];
				if constexpr (backward) {
					V x = shrink(a0 + a1), y = node.w(a1 - a0), z = shrink(a2 + a3), t = node.t(a3 - a2);
					p[0] = shrink(x + z);
					p[s] = shrink(y + t);
					p[2 * s] = node.v(z - x);
					p[3 * s] = node.v(t - y);
				} else {
					V x = shrink(a0), y = shrink(a1), z = node.v(a2), t = node.v(a3);
					V h = shrink(x + z), k = shrink(x - z), u = node.w(y + t), v = node.t(y - t);
					p[0] = h + u;
					p[s] = h - u;
					p[2 * s] = k + v;
					p[3 * s] = k - v;
				}
			}
		}
	}
	template <bool back> void stage(V *a, int n, int s, int base) {
		if (s == 1) radix_four<back, 1>(a, n, s, base);
		else if (s == 2)
			radix_four<back, 2>(a, n, s, base);
		else
			radix_four<back>(a, n, s, base);
	}
	template <bool offset> void pointwise(V *__restrict__ out, V *__restrict__ rhs, int n, int start, int stop) {
		for (int i = start; i < stop; i++) {
			V b = offset ? broadcast(forward_offset[i]) : V{};
			V u = montgomery(out[i] - b, rhs[i] - b);
			out[i] = u;
			rhs[i] = fold(u + inverse_offset[n + i]);
		}
	}
	void combine(V *__restrict__ out, V *__restrict__ rhs, int n) {
		if (n == 2 * leaf_size) pointwise<false>(out, rhs, n, 0, n);
		else {
			pointwise<false>(out, rhs, n, 0, n / 2);
			pointwise<true>(out, rhs, n, n / 2, n);
		}
	}
	void inverse_half(V *rhs, int n) {
		const int k = std::countr_zero((U)n);
		int s = 1;
		if (k % 2 == 0) {
			for (int i = 0; i < n; i += 2) {
				V x = rhs[i], y = rhs[i + 1];
				rhs[i] = shrink(x + y);
				rhs[i + 1] = negative_inverse_root[i / 2](y - x);
			}
			s = 2;
		}
		for (; s < n / 2; s *= 4) stage<true>(rhs, n, s, 0);
	}
	void odd_part(V *rhs, int n) {
		int k = std::countr_zero(U(n));
		Factor f = even_scale[k], g = odd_scale[k];
		inverse_half(rhs, n);
		int s = n / 2;

		for (int i = 0; i < n / 2; i++) {
			V a = rhs[i], b = rhs[i + n / 2];
			V x = f(a + b), y = g(a - b);
			rhs[i] = x + y;
			rhs[i + n / 2] = x - y;
		}
		int base = 2;
		while (s >= 4) {
			s /= 4;
			stage<false>(rhs, n, s, base);
			base *= 4;
		}
		if (s == 2)
			for (int i = 0; i < n; i += 2) {
				V x = shrink(rhs[i]), y = table[base++](rhs[i + 1]);
				rhs[i] = x + y;
				rhs[i + 1] = x - y;
			}
	}
	V balanced(V x) {
		x = canonical(x + bias);
		return V(_mm256_min_epu32(I(x), I(x - P))) - bias;
	}
	struct Bin {
		int head = 0, stop = 0;
	};
	std::vector<Bin> bins;
	using Buckets::Buckets;
	void arrange() {
		U mask = 0;
		for (int d = 1; d < leaf_size; ++d) {
			skip_empty_block(d);
			if (!cursor[d]) continue;
			mask |= 1u << d;
			int r = (block_end[d] - cursor[d]) / (d + 1) % 8;
			for (int i = 0; i < r; i++) {
				pool[cursor[d]] = 1;
				std::fill_n(pool + cursor[d] + 1, d, 0);
				cursor[d] += d + 1;
			}
		}
		int used = 0;
		while (mask) {
			int start = used, left = leaf_size - 1;
			while (U active = mask & (~0u >> (leaf_size - 1 - left))) {
				int d = std::bit_width(active) - 1;
				U tail = cursor[d], head = block_end[d] - capacity * (d + 1);
				do {
					tail -= 8 * (d + 1);
					packs[used++] = {tail, d};
					left -= d;
				} while (tail != head && left >= d);
				cursor[d] = tail;
				if (tail == head) {
					cursor[d] = block_end[d] = pool[tail - 1];
					if (!cursor[d]) mask ^= 1u << d;
				}
			}
			bins.push_back({start, used});
		}
	}
	template <int A = 0> [[gnu::noinline]] void schoolbook(V *a, V *b, V *out, int n, int m) {
		if constexpr (A) n = m = A;
		L x[A ? A * 2 + 1 : leaf_size]{}, y[A ? A * 2 + 1 : leaf_size]{};
		for (int i = 0; i <= n; i++) {
			V p = a[i], h = V(L(p) >> 32);
			for (int j = 0; j <= m; j++) {
				V q = b[j];
				x[i + j] += mul32(p, q);
				y[i + j] += mul32(h, V(L(q) >> 32));
			}
		}
		for (int i = 0; i <= n + m; i++)
			out[i] = balanced(V(_mm256_blend_epi32(I(reduce(x[i]) >> 32), I(reduce(y[i])), 170)));
	}
	inline V combine_product(L x, L y) { return V(_mm256_blend_epi32(I(reduce(x) >> 32), I(reduce(y)), 170)); }
	[[gnu::noinline]] void diagonal(V *a, V *b, V *out, int n, int m) {
		for (int j = 0; j <= n + m; ++j) {
			L x{}, y{};
			for (int i = std::max(0, j - m); i <= std::min(n, j); ++i) {
				V u = a[i], v = b[j - i];
				x += mul32(u, v);
				y += mul32(V(L(u) >> 32), V(L(v) >> 32));
			}
			out[j] = balanced(combine_product(x, y));
		}
	}
	void multiply_small(V *a, V *b, V *c, int x, int y) {
		if (x == y) {
			if (x == 1) return schoolbook<1>(a, b, c, x, y);
			if (x == 2) return schoolbook<2>(a, b, c, x, y);
			if (x == 4) return schoolbook<4>(a, b, c, x, y);
			if (x == 8) return schoolbook<8>(a, b, c, x, y);
		}
		diagonal(a, b, c, x, y);
	}
	template <int D, bool center_inputs = false> [[gnu::always_inline]] void gather(const Pack &g, V *dst) {
		for (int i = 0; i <= D; i++) {
			V x;
			for (int j = 0; j < 8; j++) x[j] = pool[g.pos + j * (D + 1) + i];
			if constexpr (center_inputs) x = x - (x > bias ? P : 0u);
			dst[i] = x;
		}
	}
	template <int D, int E, bool keep> [[gnu::always_inline]] void fixed_product(const V *a, const V *b, V *out) {
		if constexpr (D <= 4) {
			L x[D + E + 1]{}, y[D + E + 1]{};
#pragma GCC unroll 5
			for (int i = 0; i <= D; i++) {
				V p = a[i], h = V(L(p) >> 32);
#pragma GCC unroll 5
				for (int j = 0; j <= E; j++) {
					V q = b[j];
					x[i + j] += mul32(p, q);
					y[i + j] += mul32(h, V(L(q) >> 32));
				}
			}
#pragma GCC unroll 9
			for (int i = 0; i <= D + E; i++) {
				V u = combine_product(x[i], y[i]);
				out[i] = keep ? u : balanced(u);
			}
		} else {
			for (int i = 0; i <= D + E; i++) {
				L x{}, y{};
				for (int j = std::max(0, i - E); j <= std::min(i, D); ++j) {
					V p = a[j], q = b[i - j];
					x += mul32(p, q);
					y += mul32(V(L(p) >> 32), V(L(q) >> 32));
				}
				V u = combine_product(x, y);
				out[i] = keep ? u : balanced(u);
			}
		}
	}
	template <int D, int N, int E> [[gnu::always_inline]] void reduce_pairs(V *a, V *b, V *out) {
		if constexpr (N == 2) fixed_product<D, E, true>(a, a + D + 1, out);
		else {
			for (int j = 0; j < (N - 1) / 2; j++)
				fixed_product<D, D, false>(a + 2 * j * (D + 1), a + (2 * j + 1) * (D + 1), b + j * (2 * D + 1));
			V *dst = b + (N - 1) / 2 * (2 * D + 1);
			auto src = a + ((N - 1) / 2) * 2 * (D + 1);
			if constexpr (N % 2) std::copy_n(src, E + 1, dst);
			else
				fixed_product<D, E, false>(src, src + D + 1, dst);
			reduce_pairs<2 * D, (N + 1) / 2, N % 2 ? E : D + E>(b, a, out);
		}
	}
	template <int D, int N, int E> [[gnu::noinline]] void uniform_leaf(V *out, const Pack *g) {
		V a[2 * leaf_size], b[2 * leaf_size];
		for (int j = 0; j < (N - 1) / 2; j++) {
			V x[D + 1], y[D + 1];
			gather<D, (D > 3)>(g[2 * j], x);
			gather<D, (D > 3)>(g[2 * j + 1], y);
			fixed_product<D, D, D == 1>(x, y, a + j * (2 * D + 1));
		}
		V *dst = a + (N - 1) / 2 * (2 * D + 1);
		if constexpr (N % 2) gather<E>(g[N - 1], dst);
		else {
			V x[D + 1], y[E + 1];
			gather<D, (D > 3)>(g[N - 2], x);
			gather<E, (D > 3)>(g[N - 1], y);
			fixed_product<D, E, false>(x, y, dst);
		}
		reduce_pairs<2 * D, (N + 1) / 2, N % 2 ? E : D + E>(a, b, out);
	}
	void leaf(V *o, Bin bin) {
		int n = bin.stop - bin.head;
		if (n > 1) {
			auto p = packs + bin.head;
			int d = p[0].d, m = p[n - 2].d, e = p[n - 1].d;
			if (n == 31 && d == 1 && m == 1 && e == 1) return uniform_leaf<1, 31, 1>(o, p);
			if (n == 16 && d == 2 && m == 2 && e == 1) return uniform_leaf<2, 16, 1>(o, p);
			if (n == 11 && d == 3 && m == 3 && e == 1) return uniform_leaf<3, 11, 1>(o, p);
			if (n == 8 && d == 4 && m == 4 && e == 3) return uniform_leaf<4, 8, 3>(o, p);
		}

		V a[2][2 * leaf_size];
		int d[2 * leaf_size], r = 0, t = 0;
		for (int p = bin.head; p < bin.stop; ++p) {
			auto &g = packs[p];
			d[r++] = g.d;
			for (int j = 0; j <= g.d; j++) {
				V v;
				for (int k = 0; k < 8; k++) v[k] = pool[g.pos + k * (g.d + 1) + j];
				a[0][t++] = v - (v > bias ? P : 0u);
			}
		}
		if (!r) {
			o[0] = broadcast(R);
			return;
		}
		int k = 0;
		while (r > 1) {
			int count = 0;
			V *u = a[k], *v = a[k ^ 1];
			for (int i = 0; i < r; i += 2) {
				int x = d[i], y = i + 1 < r ? d[i + 1] : 0;
				if (y) multiply_small(u, u + x + 1, v, x, y);
				else
					std::copy_n(u, x + 1, v);
				d[count++] = x + y;
				u += x + y + 1 + bool(y);
				v += x + y + 1;
			}
			k ^= 1;
			r = count;
		}
		std::copy_n(a[k], d[0] + 1, o);
	}
	template <int T> static inline void split(V &a, V &b) {
		constexpr auto ix = [](int i) { return i % 8 / T * (2 * T) + i % T + i / 8 * T; };
		V x = a, y = b;
		a = __builtin_shufflevector(x, y, ix(0), ix(1), ix(2), ix(3), ix(4), ix(5), ix(6), ix(7));
		b = __builtin_shufflevector(x, y, ix(8), ix(9), ix(10), ix(11), ix(12), ix(13), ix(14), ix(15));
	}
	template <int T> [[gnu::always_inline]] V multiply_residues(V x, V y, int k) {
		if constexpr (T == 4) return fold(montgomery(x, y));
		else {
			V u = shrink(x + midpoint);
			V v = table[k].unshifted(x + midpoint);
			v = V(_mm256_blend_epi32(I(v), I(-v), 240));
			V t = shrink(y + midpoint);
			L lo{}, hi{};
			auto add = [&](V p, V q) {
				lo += mul32(p, q);
				hi += mul32(V(L(p) >> 32), V(L(q) >> 32));
			};
			if constexpr (T == 2) {
				add(u, V(_mm256_shuffle_epi32(I(t), 0x44)));
				add(V(_mm256_alignr_epi8(I(u), I(v), 8)), V(_mm256_shuffle_epi32(I(t), 0xee)));
			} else {
				auto add1 = [&](V p, V q) {
					lo += mul32(p, q);
					hi += mul32(V(L(p) >> 32), q);
				};
				add1(u, V(_mm256_shuffle_epi32(I(t), 0)));
				add1(V(_mm256_alignr_epi8(I(u), I(v), 12)), V(_mm256_shuffle_epi32(I(t), 0x55)));
				add1(V(_mm256_alignr_epi8(I(u), I(v), 8)), V(_mm256_shuffle_epi32(I(t), 0xaa)));
				add1(V(_mm256_alignr_epi8(I(u), I(v), 4)), V(_mm256_shuffle_epi32(I(t), 0xff)));
			}
			return V(_mm256_blend_epi32(I(reduce(lo) >> 32), I(reduce(hi)), 170));
		}
	}
	template <int T, bool upper> [[gnu::noinline]] void lift(const V *src, V *dest, V *scratch, int n) {
		int start = upper ? n / 2 : 0;
		for (int i = start; i < start + n / 2; ++i) {
			V x = src[2 * (i - start)], y = src[2 * (i - start) + 1];
			if constexpr (upper)
				if (n != leaf_size || T != 4) {
					x -= forward_offset[i * 2];
					y -= forward_offset[i * 2 + 1];
				}
			split<T>(x, y);
			V z = multiply_residues<T>(x, y, i);
			V w = V(_mm256_permute2x128_si256(I(z), I(z), 1));
			V p = shrink(z + w + midpoint);
			V q = negative_inverse_root[i].unshifted(z - w + midpoint);
			V v = V(_mm256_blend_epi32(I(p), I(q), 240));
			if constexpr (T > 1) dest[i] = v;
			scratch[i] = fold(v + inverse_offset[n + i]);
		}
	}
	template <int T> void merge_lanes(V *a, V *high, V *scratch, int n) {
		lift<T, false>(a, a, scratch, n);
		lift<T, true>(high, a, scratch, n);
		if constexpr (T == 1) inverse_half(scratch, n);
		else
			odd_part(scratch, n);
	}
	void tree(V *a, int n, int idx) {
		if (n == leaf_size) {
			std::fill_n(a, n, V{});
			leaf(a, bins[idx]);
			int number = bins[idx].stop - bins[idx].head;
			transform_leaf(a);
			auto c = leaf_scale[number];
			for (int j = 0; j < n * 2; j++) a[j] = c.unshifted(a[j] - leaf_offset[j]);
			return;
		}
		tree(a, n / 2, idx);
		int middle = idx + n / (2 * leaf_size);
		if (middle < int(bins.size())) {
			tree(a + n, n / 2, middle);
			combine(a, a + n, n);
		} else {
			if (n > 2 * leaf_size)
				for (int j = n / 2; j < n; j++) a[j] = fold(a[j] - forward_offset[j]);
			for (int j = 0; j < n; j++) a[n + j] = fold(a[j] + inverse_offset[n + j]);
		}
		odd_part(a + n, n);
	}
	template <class Emit> void finish_to(U scale, Emit emit) {
		assert(degree < (1u << 23) && scale < P);
		if (!degree) {
			emit(&scale, 1);
			return;
		}
		arrange();
		const U len = leaf_size * std::bit_ceil(U(bins.size()));

		auto storage = fps_detail::allocate_fps_words(32 * len);
		auto data = ::new (static_cast<void *>(storage.get())) std::byte[32 * len * sizeof(U)];
		auto a = ::new (static_cast<void *>(data)) V[2 * len];
		auto scratch = ::new (static_cast<void *>(data + 16 * len * sizeof(U))) V[len];
		table = ::new (static_cast<void *>(data + 24 * len * sizeof(U))) Factor[len];
		inverse_offset = ::new (static_cast<void *>(data + 26 * len * sizeof(U))) U[4 * len];
		forward_offset = inverse_offset + 2 * len;
		negative_inverse_root = ::new (static_cast<void *>(data + 30 * len * sizeof(U))) Factor[len];
		init(len);
		prepare_offsets(len);
		tree(a, len, 0);
		merge_lanes<4>(a, a + len, scratch, len);
		merge_lanes<2>(a, scratch, a + len, len);
		merge_lanes<1>(a, a + len, scratch, len);
		static constexpr U rescale = []() {
			U s = mult(2 * inverse_radix % P, R);
			for (int j = 0; j < 2; j++) s = mult(mult(s, s), mult(2 * inverse_radix % P, power(inverse_radix, 4)));
			return power(s, P - 2);
		}();
		U factor = mult(mult(rescale, scale), mult(power(radix, std::countr_zero(len)), power(len, P - 2)));
		auto c = Factor::make(factor);
		U *out = ::new (static_cast<void *>(data)) U[(degree + 8) / 8 * 8];
		U split = len / 2, first = std::min((degree + 8) / 8, split);
		for (U j = 0; j < first; j++) {
			V l = scratch[j], r = scratch[j + split];
			store(out + 8 * j, canonical(fold(c.unshifted(l + r))));
		}
		for (U j = split; 8 * j <= degree; j++) {
			V l = scratch[j - split], r = scratch[j];
			store(out + 8 * j, canonical(fold(c.unshifted(l - r))));
		}
		emit(out, degree + 1);
	}
	std::vector<mint> finish(U scale = 1) {
		std::vector<mint> result(degree + 1);
		finish_to(scale, [&](const U *values, U len) {
			for (U j = 0; j < len; j++) result[j] = mint::raw(values[j]);
		});
		return result;
	}
};
}
#pragma GCC pop_options
#endif
#endif
