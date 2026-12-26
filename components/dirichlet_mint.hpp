#ifndef DIRICHLET_MINT_HPP
#define DIRICHLET_MINT_HPP

#include "../math/mint.hpp"
#include "fps_output.hpp"
#include "floor_quotients.hpp"
#include <algorithm>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

#if defined(__AVX2__) && defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
#include <immintrin.h>
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC push_options
#pragma GCC optimize("O3")
#endif

namespace dirichlet_detail {
class Products {
	using U = std::uint32_t;
	using W = std::uint64_t;
	using V = __m256i;
	using Table = std::vector<mint>;
	static constexpr U mod = mint::mod();
	static constexpr W square = W(mod) * mod;
	static constexpr W multiple = (W(2) * mod) << 32;
	static_assert(8 * square < multiple && multiple < W(1) << 63);
	struct alignas(16) Entry { W prefix, change; };
	struct Row { W value; int begin, end; };

	static U norm(mint a) { return std::min(a.v, a.v - mod); }
	static W pair(U f, U g) { return W(f) + (W(g) << 32); }
	static W diagonal(W x) { return U(x) * (x >> 32); }
	static W dot(W x, W y) { return U(x) * (y >> 32) + U(y) * (x >> 32); }
	static U difference(U x, U y) { return std::min(x - y, x + mod - y); }
	static W fold(W x) { return std::min(x, x - multiple); }
	static mint convert(W x) {
		U y = mint::reduce(x);
		return mint::word(std::min(y, y - 2 * mod));
	}
	static int root(W n) {
		int x = int(std::sqrt(double(n)));
		return x + (W(x + 1) * (x + 1) <= n) - (W(x) * x > n);
	}
	static W quotient(W x, W r) {
#if defined(__BMI2__)
		W q;
		asm("mulx {%2, %0, %0|%0, %0, %2}" : "=r"(q) : "d"(x), "rm"(r));
		return q;
#else
		return W((__uint128_t(x) * r) >> 64);
#endif
	}
	static V fold(V a) {
		return _mm256_min_epu32(a, _mm256_sub_epi32(a, _mm256_set1_epi64x(multiple)));
	}
	static V gather(const Entry *x, const Entry *y) {
		auto read = [](const Entry *p) { return _mm_load_si128(reinterpret_cast<const __m128i *>(p)); };
		return _mm256_inserti128_si256(_mm256_castsi128_si256(read(x)), read(y), 1);
	}
	static void place(Entry *x, Entry *y, V v) {
		_mm_store_si128(reinterpret_cast<__m128i *>(x), _mm256_castsi256_si128(v));
		_mm_store_si128(reinterpret_cast<__m128i *>(y), _mm256_extracti128_si256(v, 1));
	}
	static V cross(V x, V y, V u, V v) {
		return _mm256_add_epi64(_mm256_mul_epu32(x, u), _mm256_mul_epu32(y, v));
	}
	template<bool small, bool reduce>
	[[gnu::always_inline]] static inline void accumulate(int a, int l, int r, W num, const W *__restrict w, const W *__restrict inverse,
		W *__restrict mid, std::uintptr_t origin) {
		W x = w[a];
		auto slot = [&](int i) {
			if constexpr (small) return reinterpret_cast<Entry *>(origin + quotient(num, inverse[i]) * sizeof(Entry));
			else return reinterpret_cast<Entry *>(origin + a * i * sizeof(Entry));
		};
		auto f = _mm256_set1_epi64x(x), g = _mm256_set1_epi64x(std::rotl(x, 32));
		V sum = _mm256_setzero_si256();
		auto batch = [&]<bool finish>(int i) __attribute__((always_inline)) {
			Entry *p0 = slot(i), *p1 = slot(i + 1), *p2 = slot(i + 2), *p3 = slot(i + 3);
			V v = gather(p0, p2), u = gather(p1, p3);
			V p = _mm256_unpacklo_epi64(v, u), q = _mm256_srli_epi64(p, 32);
			V d = _mm256_unpackhi_epi64(v, u);
			V y = _mm256_loadu_si256(reinterpret_cast<const V *>(w + i));
			V z = _mm256_srli_epi64(y, 32);
			V m = _mm256_loadu_si256(reinterpret_cast<const V *>(mid + i));
			d = fold(_mm256_add_epi64(d, cross(y, z, g, f)));
			m = _mm256_add_epi64(m, cross(p, q, f, g));
			if constexpr (reduce) m = fold(m);
			place(p0, p2, _mm256_unpacklo_epi64(p, d));
			place(p1, p3, _mm256_unpackhi_epi64(p, d));
			_mm256_storeu_si256(reinterpret_cast<V *>(mid + i), m);
			sum = _mm256_add_epi64(sum, cross(y, z, p, q));
			asm("" : "+x"(sum));
			if constexpr (finish) sum = fold(sum);
		};
		for (; l + 15 <= r; l += 16) {
			batch.template operator()<false>(l);
			batch.template operator()<false>(l + 4);
			batch.template operator()<false>(l + 8);
			batch.template operator()<true>(l + 12);
		}
		for (; l + 3 <= r; l += 4) batch.template operator()<true>(l);
		alignas(32) W s[4];
		_mm256_store_si256(reinterpret_cast<V *>(s), sum);
		W acc = fold(fold(s[0] + s[1]) + fold(s[2] + s[3]));
		for (; l <= r; ++l) {
			auto &c = *slot(l);
			W t = std::rotl(c.prefix, 32);
			c.change = fold(c.change + dot(x, w[l]));
			mid[l] = fold(mid[l] + dot(x, t));
			acc = fold(acc + dot(w[l], t));
		}
		mid[a] = fold(fold(mid[a]) + acc);
	}

	static void dense(int m, W *w, W *sums, Table &g, mint unit) {
		constexpr int block = 4096;
		w[1] = pair(U(w[1]), norm(unit));
		g[0] = unit;
		for (int l = 2; l <= m;) {
			int r = std::min({m + 1, l + l, l + block});
			std::fill_n(sums, r - l, W(0));
			for (int a = 2; a * a < r; ++a) {
				int b = std::max(a, (l + a - 1) / a);
				if (b == a) {
					auto &v = sums[a * a - l];
					v = fold(v + diagonal(w[a]));
					++b;
				}
				for (int i = a * b; i < r; i += a, ++b) {
					auto &v = sums[i - l];
					v = fold(v + dot(w[a], w[b]));
				}
			}
			for (int i = l; i < r; ++i) {
				mint x = -unit * convert(sums[i - l] + U(w[i]) * W(norm(unit)));
				w[i] = pair(U(w[i]), norm(x));
				g[i - 1] = g[i - 2] + x;
			}
			l = r;
		}
	}

public:
	template<bool invert>
	static Table run(FloorQuotientRange points, const Table &f, const Table &other) {
		W n = points.max_n();
		int m = points.root(), large = points.large_size(), count = m + large;
		int h = 1;
		while (W(h + 1) * (h + 1) * (h + 1) <= n) ++h;
		std::size_t stride = (m + 24) & ~std::size_t(7);
		auto space = std::make_unique_for_overwrite<W[]>(stride * 3);
#if CP_GCC_LINUX64 && defined(MADV_HUGEPAGE)
		auto page = reinterpret_cast<std::uintptr_t>(space.get());
		auto start = (page + 4095) & ~std::uintptr_t(4095);
		auto end = (page + stride * 3 * sizeof(W)) & ~std::uintptr_t(4095);
		if (end > start + 2097152) static_cast<void>(madvise(reinterpret_cast<void *>(start), end - start, MADV_HUGEPAGE));
#endif
		W *w = space.get(), *inv = w + stride, *mid = inv + stride;
		std::fill_n(mid, m + 1, W(0));
		auto rows = std::make_unique_for_overwrite<Row[]>(h + 1);
		auto storage = std::make_unique_for_overwrite<Entry[]>(std::min(m, 16384) + 1);
		Table result;
#if CP_GCC_LINUX64
		fps_detail::prepare_fps_output(result, count);
#endif
		result.resize(count);
		const Table &g = invert ? result : other;
		mint unit{};
		if constexpr (invert) unit = mint(1) / f[0];
		auto prefix = [&](int i) { return i ? pair(norm(f[i - 1]), norm(g[i - 1])) : W(0); };
		w[1] = prefix(1);
		for (int i = 2; i <= m; ++i) {
			U x = difference(norm(f[i - 1]), norm(f[i - 2]));
			if constexpr (invert) w[i] = x;
			else w[i] = pair(x, difference(norm(g[i - 1]), norm(g[i - 2])));
		}
		for (int a = 1; a <= h; ++a) {
			W value = n / a;
			rows[a] = {value, invert ? std::max(a, 1 + large / a) : a, root(value)};
		}
		auto process = [&]<bool small>(int lo, int hi) {
			std::uintptr_t origin = reinterpret_cast<std::uintptr_t>(storage.get()) - lo * sizeof(Entry);
			for (int j = lo; j <= hi; ++j) storage[j - lo] = {std::rotl(prefix(small ? j : count - j + 1), 32), 0};
			W bound = small ? n / lo : W(hi);
			int last = std::min({h, hi, root(bound)});
			int first = small ? int(std::min<W>(last, n / (W(hi) * (hi + 1)))) + 1 : 1;
			for (int a = first; a <= last; ++a) {
				Row &row = rows[a];
				int l = row.begin;
				if (l > row.end) continue;
				W range = small && a > 1 ? quotient(bound, inv[a]) : bound / a;
				int r = int(std::min<W>(row.end, range));
				if (l > r) continue;
				row.begin = r + 1;
				if (l == a) {
					Entry &c = storage[(small ? int(row.value / a) : a * a) - lo];
					c.change = fold(c.change + diagonal(w[a]));
					mid[a] = fold(fold(mid[a]) + dot(w[a], std::rotl(c.prefix, 32)));
					++l;
				}
				if (l <= r) {
					if (a % 4) accumulate<small, false>(a, l, r, row.value, w, inv, mid, origin);
					else accumulate<small, true>(a, l, r, row.value, w, inv, mid, origin);
				}
			}
		};
		W running = 0;
		if constexpr (invert) {
			dense(m, w, inv, result, unit);
			running = W(norm(mint(1))) * norm(mint(1));
		} else {
			for (int lo = 1; lo <= large; lo += 8192) {
				int hi = std::min(large, lo + 8191);
				process.template operator()<false>(lo, hi);
				for (int i = lo; i <= hi; ++i) {
					running = fold(running + storage[i - lo].change);
					result[i - 1] = convert(running);
				}
			}
		}
		for (int i = 2; i <= std::min(m, 4096); ++i) inv[i] = UINT64_MAX / i + 1;
		for (int i = 4097; i <= m; ++i)
			inv[i] = std::bit_cast<W>(0x1p52 + 0x1p64 / i) - std::bit_cast<W>(0x1p52) + 2;
		int upto = 0;
		for (int hi = m; hi > 0;) {
			int width = hi < 44000 ? 1280 : hi < 98000 ? 1792 : hi < 200000 ? 3584 : hi < 350000 ? 7168 : 14336;
			int lo = std::max(1, hi - width + 1);
			process.template operator()<true>(lo, hi);
			for (int i = hi; i >= lo; --i) {
				running = fold(running + storage[i - lo].change);
				while (upto < h && rows[upto + 1].end >= i) ++upto;
				int k = std::min(i - 1, upto);
				W prev = prefix(i - 1), u = prefix(k);
				running = fold(running + 3 * square - dot(w[i], u) - (i <= h ? diagonal(w[i]) : 0));
				W v = fold(running + fold(mid[i])) + 2 * square;
				v -= i <= h ? diagonal(prev) + diagonal(prefix(rows[i].end)) : dot(prev, u);
				if constexpr (invert) {
					if (i > large) continue;
					v = fold(v);
					int j = 2, t = 2 * i;
					for (; t + 3 * i <= large; j += 4, t += 4 * i) {
						W p = dot(w[j], inv[t]) + dot(w[j + 1], inv[t + i]);
						W q = dot(w[j + 2], inv[t + 2 * i]) + dot(w[j + 3], inv[t + 3 * i]);
						v = fold(v + p + q);
					}
					for (; t <= large; t += i, ++j) v = fold(v + dot(w[j], inv[t]));
					result[count - i] = (mint(1) - convert(v) - unit * f[count - i]) * unit;
					inv[i] = prefix(count - i + 1);
				} else result[count - i] = convert(v);
			}
			hi = lo - 1;
		}
		return result;
	}
};
}

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC pop_options
#endif
#endif
#endif
