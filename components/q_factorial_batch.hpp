#ifndef CP_Q_FACTORIAL_BATCH_HPP
#define CP_Q_FACTORIAL_BATCH_HPP

#include "binomial_batch_simd.hpp"
#if CP_GNU_X86 && defined(__AVX2__)
#include <cstdlib>
#if defined(__linux__)
#include <sys/mman.h>
#endif

namespace binomial_batch_detail {
struct QTable : Ring {
	static U period(U p, U q, U n) {
		Montgomery32 m(p);
		U a = m.in(q), v = m.one;
		U i = 1;
		for (; i <= n && W(i) * i <= p; i++) {
			v = m.mul(v, a);
			if (v == m.one) return i;
		}
		if (i > n) return n + 1;
		U e = p - 1, t = e;
		auto factor = [&](U r) {
			do t /= r;
			while (t % r == 0);
			while (e % r == 0 && m.pow(a, e / r) == m.one) e /= r;
		};
		if (!(t & 1)) factor(2);
		for (U j = 3; W(j) * j <= t; j += 2)
			if (t % j == 0) factor(j);
		if (t > 1) factor(t);
		return std::min(e, n + 1);
	}

	U max_index;
	std::unique_ptr<U[]> mem;
	U *table = nullptr;
	bool dense = false;
	V poly[5]{};
	static U offset(U i) { return 2 * i; }
	U term(U x) const { return x + mod - one; }
	QTable(U p, U q, U n) : Ring(p), max_index(n) {
		U a = in(q);
		if (n <= (1u << 20)) {
			dense = true;
			mem = std::make_unique_for_overwrite<U[]>(n + 1);
			table = mem.get();
			table[0] = one;
			U x = one;
			for (U i = 1; i <= n; i++) {
				x = mul(x, a);
				table[i] = mul(table[i - 1], term(x));
			}
			return;
		}
		U iq = pow(a, p - 2);
		U coeff[5][8]{};
		for (int j = -4; j < 4; j++) {
			U c[5] = {one};
			U h = j < 0 ? one : a;
			for (int i = 0; i < std::abs(j); ++i) {
				for (int k = i + 1; k > 0; k--) c[k] = add(mul(c[k - 1], h), p - c[k]);
				c[0] = p - c[0];
				h = mul(h, j < 0 ? iq : a);
			}
			for (int k = 0; k <= 4; k++) coeff[k][j & 7] = c[k];
		}
		for (int i = 0; i <= 4; i++) poly[i] = load(coeff[i]);
		U count = (n + 4) / 8;
		U len = ((count + 64) / 64) * 8;
		mem = std::make_unique_for_overwrite<U[]>(16 * len + 16);
		table = mem.get() + ((-std::uintptr_t(mem.get())) & 63) / sizeof(U);
#if defined(__linux__) && defined(MADV_HUGEPAGE)
		if (len >= 65536) {
			auto begin = (std::uintptr_t(table) + 4095) & ~std::uintptr_t(4095);
			madvise((void *)begin, (std::uintptr_t(table + 16 * len) - begin) & ~std::uintptr_t(4095),
			        MADV_HUGEPAGE);
		}
#endif
		U step = pow(a, 8), jump = pow(step, len);
		U start[8] = {one};
		for (U i = 1; i < 8; i++) start[i] = mul(start[i - 1], jump);
		V x = load(start), acc = set(one);
		V s[4];
		for (U k = 0; k < 4; k++) s[k] = set(p - add(pow(a, k + 1), pow(a, 8 - k)));
		V b = set(mul(step, a));
		for (U i = 0; i < len; i += 8) {
			V prods[8], vars[8];
			for (int j = 0; j < 8; j++) {
				prods[j] = acc;
				vars[j] = x;
				V z = addv(set(one), prod(b, prod(x, x)));
				V l = prod(addv(z, prod(s[0], x)), addv(z, prod(s[1], x)));
				V h = prod(addv(z, prod(s[2], x)), addv(z, prod(s[3], x)));
				acc = prod(acc, prod(l, h));
				x = prod(x, set(step));
			}
			transpose(prods, table + 2 * i, 2 * len);
			transpose(vars, table + 2 * i + 8, 2 * len);
		}
		U last[8];
		save(last, norm(acc));
		U base = one;
		for (U lane = 0; lane < 8; lane++) {
			U *t = table + lane * len * 2;
			for (U i = 0; i < len; i += 8) {
				V cur = prod(load(t + 2 * i), set(base)), seed = load(t + 2 * i + 8);
				V lo = _mm256_unpacklo_epi32(cur, seed), hi = _mm256_unpackhi_epi32(cur, seed);
				save(t + 2 * i, _mm256_permute2x128_si256(lo, hi, 0x20));
				save(t + 2 * i + 8, _mm256_permute2x128_si256(lo, hi, 0x31));
			}
			base = mul(base, last[lane]);
		}
		if (8 * count > n) {
			U prev = offset(count - 1), dest = offset(count);
			U y = table[prev + 1], v = table[prev];
			for (U i = 0; i < (n & 7); i++) y = mul(y, a), v = mul(v, term(y));
			table[dest] = v;
			table[dest + 1] = y;
		}
	}
	inline V gather(V i) const { return _mm256_i32gather_epi32((const int *)table, i, 4); }
	__attribute__((always_inline)) inline Frac lookup(V x) const {
		V j = _mm256_srli_epi32(_mm256_add_epi32(x, set(4)), 3);

		V mark = _mm256_min_epu32(set(max_index), _mm256_slli_epi32(j, 3));
		V delta = _mm256_sub_epi32(x, mark);
		V a = _mm256_i32gather_epi64((const long long *)table, _mm256_castsi256_si128(j), 8);
		V b = _mm256_i32gather_epi64((const long long *)table, _mm256_extracti128_si256(j, 1), 8);
		V u = _mm256_permute2x128_si256(a, b, 0x20), v = _mm256_permute2x128_si256(a, b, 0x31);
		V start = (V)_mm256_shuffle_ps((__m256)u, (__m256)v, 0x88);
		V seed = (V)_mm256_shuffle_ps((__m256)u, (__m256)v, 0xdd);
		V a1 = addv(prod(seed, _mm256_permutevar8x32_epi32(poly[2], delta)),
		            _mm256_permutevar8x32_epi32(poly[1], delta));
		V a3 = addv(prod(seed, _mm256_permutevar8x32_epi32(poly[4], delta)),
		            _mm256_permutevar8x32_epi32(poly[3], delta));
		V high = prod(a3, prod(seed, seed));
		V z = addv(_mm256_permutevar8x32_epi32(poly[0], delta), prod(seed, addv(a1, high)));
		z = prod(z, blend(start, set(one), delta));
		return {blend(z, start, delta), blend(set(one), z, delta)};
	}
	__attribute__((always_inline)) inline Frac ratio(const Query *src) const {
		V n, k;
		deinterleave(src, n, k);
		V good = _mm256_cmpeq_epi32(k, _mm256_min_epu32(n, k));
		k = _mm256_min_epu32(n, k);
		V r = _mm256_sub_epi32(n, k);
		if (dense) return {_mm256_and_si256(good, gather(n)), prod(gather(k), gather(r))};
		auto a = lookup(n), b = lookup(k), c = lookup(r);
		return {_mm256_and_si256(good, prod(a.a, prod(b.b, c.b))), prod(a.b, prod(b.a, c.a))};
	}
	void solve(const Query *src, U *out, std::size_t n) const {
		divide(src, out, n, [&](const Query *s, std::size_t size) {
			if (size >= 40) {
				const Query *t = s + 32;
				if (dense) {
					if (max_index >= 16384)
						for (int j = 0; j < 8; j++) {
							U x = t[j].first, y = std::min(t[j].second, x);
							__builtin_prefetch(table + x);
							__builtin_prefetch(table + y);
							__builtin_prefetch(table + (x - y));
						}
				} else {
#pragma GCC unroll 8
					for (int j = 0; j < 8; j++) {
						U x = t[j].first, y = std::min(t[j].second, x);
						__builtin_prefetch(table + offset((x + 4) >> 3));
						__builtin_prefetch(table + offset((y + 4) >> 3));
						__builtin_prefetch(table + offset((x - y + 4) >> 3));
					}
				}
			}
			return ratio(s);
		});
	}
};
}
#endif
#endif
