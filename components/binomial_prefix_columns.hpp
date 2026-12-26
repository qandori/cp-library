#ifndef CP_BINOMIAL_PREFIX_COLUMNS_HPP
#define CP_BINOMIAL_PREFIX_COLUMNS_HPP
#include "mint_simd.hpp"
#if CP_GNU_X86 && defined(__AVX2__)
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <immintrin.h>
#include <vector>

namespace binomial_prefix_detail {
struct MintColumns {
	using U = unsigned;
	using W = std::uint64_t;
	using V = __m256i;
	static constexpr int p = 998244353, R = 301989884;
	static constexpr int G = 64;
	int B = 0;
	W inv_block = 0;
	static constexpr int T = 32;
	int limit = 0;
	std::vector<int> f, r, w;
	std::vector<mint> dp;
	struct Anchor {
		std::size_t offset;
		mint coefficient;
	};
	std::vector<Anchor> head;
	static int center(mint x) {
		int a = x.v;
		if (a >= p) a -= p;
		if (a > p / 2) a -= p;
		return a;
	}
	static V load(const int *x) { return _mm256_loadu_si256((const V *)x); }
	static V fold(V a) {
		V t = _mm256_mul_epi32(_mm256_srli_epi64(a, 32), _mm256_set1_epi32(R));
		return _mm256_add_epi64(t, _mm256_blend_epi32(a, _mm256_setzero_si256(), 0xaa));
	}
	static mint convert(V a) {
		__m128i l = _mm_add_epi64(_mm256_extracti128_si256(a, 1), _mm256_castsi256_si128(a));
		long long s = _mm_cvtsi128_si64(_mm_add_epi64(l, _mm_srli_si128(l, 8)));
		U v = mint::reduce(s + (s < 0 ? (W(2 * p) << 32) : 0));
		return mint::word(v >= 2 * p ? v - 2 * p : v);
	}
	static inline void acc(V &l, V &h, const int *a, const int *b) {
		l = _mm256_add_epi64(l, _mm256_mul_epi32(load(a), load(b)));
		h = _mm256_add_epi64(h, _mm256_mul_epi32(load(a + 1), load(b + 1)));
	}
	static inline void partial(V &l, V &h, const int *a, const int *b, int n) {
		static constexpr auto m = [] {
			std::array<int, 2 * T> x{};
			for (int i = 0; i < T; ++i) x[i] = -1;
			return x;
		}();
		const int *mask = m.data() + T - n;
#pragma GCC unroll 4
		for (int j = 0; j < T; j += 8) {
			V v = _mm256_and_si256(load(a + j), load(mask + j)), z = load(b + j);
			l = _mm256_add_epi64(l, _mm256_mul_epi32(v, z));
			h = _mm256_add_epi64(h, _mm256_mul_epi32(_mm256_srli_epi64(v, 32), _mm256_srli_epi64(z, 32)));
		}
	}
	static inline mint row(const int *a, const int *b, int n) {
		V l = _mm256_setzero_si256(), h = l;
		for (; n >= T; n -= T, a += T, b += T) {
#pragma GCC unroll 4
			for (int k = 0; k < T; k += 8) acc(l, h, a + k, b + k);
		}
		partial(l, h, a, b, n);
		return convert(_mm256_add_epi64(fold(l), fold(h)));
	}
	static inline mint column(const int *a, const int *b, int n) {
		V l = _mm256_setzero_si256(), h = l;
		partial(l, h, a, b, n);
		return convert(_mm256_add_epi64(l, h));
	}
	static inline mint colblock(const int *a, const int *b) {
		V l = _mm256_setzero_si256(), h = l;
#pragma GCC unroll 8
		for (int j = 0; j < G; j += 8) acc(l, h, a + j, b + j);
		return convert(fold(_mm256_add_epi64(l, h)));
	}
	template <class Table> void build(const Table &t, int n, int block) {
		B = block;
		inv_block = (W(1) << 63) / B + 1;
		limit = n;
		f.resize(n + T + 2);
		r.resize(n + T + 2);
		w.resize(n + B + G + T + 2);
		using Simd = mint_detail::SimdOps;
		U v[8];
		mint x = 1;
		for (int j = 0; j < 8; j++) {
			x *= t.half;
			v[j] = x.v;
		}
		V scale = Simd::load8(v);
		V step = _mm256_set1_epi32(x.v);
		V order = _mm256_setr_epi32(7, 6, 5, 4, 3, 2, 1, 0);
		auto center8 = [](V a) {
			V mod = _mm256_set1_epi32(p);
			a = _mm256_min_epu32(a, _mm256_sub_epi32(a, mod));
			return _mm256_sub_epi32(a, _mm256_and_si256(mod, _mm256_cmpgt_epi32(a, _mm256_set1_epi32(p / 2))));
		};
		int i = 0;
		for (; i + 7 <= n; i += 8) {
			V a, b;
			std::memcpy(&a, t.factorial.data() + i, sizeof a);
			std::memcpy(&b, t.inverse_factorial.data() + i, sizeof b);
			V y = center8(b);
			_mm256_storeu_si256((V *)(f.data() + i), y);
			_mm256_storeu_si256((V *)(r.data() + n - i - 7), _mm256_permutevar8x32_epi32(y, order));
			_mm256_storeu_si256((V *)(w.data() + i), center8(Simd::mul8(scale, a)));
			scale = Simd::mul8(scale, step);
		}
		Simd::store8(v, scale);
		for (int j = 0; i <= n; ++j, ++i) {
			w[i] = center(t.factorial[i] * mint::word(v[j]));
			f[i] = r[n - i] = center(t.inverse_factorial[i]);
		}
		auto last = mint::word(w[n] + p);
		for (int i = n + 1; i <= n + B + G; ++i) {
			last *= mint(i) * t.half;
			w[i] = center(last);
		}
		int C = (n + 1 + B) / (2 * B);
		head.resize(C + 1);
		head[0] = {0, mint(0)};
		std::size_t total = 1;
		for (int c = 1; c <= C; ++c) {
			int a = c * B, start = 2 * a - B - 1;
			head[c] = {total, t.inverse_factorial[a - 1]};
			total += 1 + (n - start + G / 2) / G;
		}
		dp.resize(total);
		dp[0] = mint(0);
		for (int c = 1; c <= C; ++c) {
			int a = c * B, start = 2 * a - B - 1;
			mint sum = t.factorial[a - 1] * t.half;
			int i = start;
			for (; i + G <= start + B; i += G) sum += colblock(w.data() + i, f.data() + (i + 1 - a));
			if (i < start + B) sum += row(w.data() + i, f.data() + (i + 1 - a), start + B - i);
			dp[head[c].offset] = sum;
		}
		constexpr int tile = 4096;
		for (int left = 0; left <= n; left += tile) {
			const int right = std::min(left + tile - 1, n - G / 2);
			if (left > right) break;
			for (int c = 1; c <= C; c++) {
				int a = c * B, start = 2 * a - B - 1;
				if (start > right) break;
				int idx = std::max(left - start + G - 1, 0) / G;
				mint *dest = dp.data() + head[c].offset + idx;
				mint sum = *dest;
				for (int i = start + idx * G; i <= right; i += G) {
					sum -= colblock(w.data() + i, f.data() + (i + 1 - a));
					*++dest = sum;
				}
			}
		}
	}
	static inline mint adjust(mint x, mint y, bool subtract) {
		U mask = -U(subtract);
		U v = x.v + (y.v ^ mask) + (mask & U(2 * p + 1));
		return mint::word(v >= 2 * p ? v - 2 * p : v);
	}
	template <class Table> __attribute__((always_inline)) inline mint query(const Table &tab, int n, int k) const {
		bool refl = 2 * k > n + 1;
		int s = std::min(k, n + 1 - k);
		if (s <= 1) {
			mint value = mint::word(s * R);
			return refl ? tab.power2[n] - value : value;
		}
		int c = B == 512 ? ((s + B / 2) >> 9) : int((__uint128_t(s + B / 2) * inv_block) >> 63);
		int a = c * B;
		int first = c ? 2 * a - B - 1 : n;
		int idx = (n - first + G / 2) / G;
		int d = first + idx * G, lo = std::min(d, n);
		mint val = dp[head[c].offset + idx];
		int start = std::min(s, a);
		mint col = column(w.data() + lo, f.data() + (lo + 1 - a), std::abs(n - d));
		mint rw = row(f.data() + start, r.data() + limit - n + start, std::abs(s - a)) * tab.factorial[n];
		val = adjust(val, col, n > d) * (head[c].coefficient * tab.power2[n]);
		val = adjust(val, rw, s < a);
		return adjust(mint::word(tab.power2[n].v & -U(refl)), val, refl);
	}
};
}
#endif
#endif
