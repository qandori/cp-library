#ifndef CP_PRIME_BINOMIAL_BATCH_HPP
#define CP_PRIME_BINOMIAL_BATCH_HPP

#include "../components/binomial_batch_simd.hpp"
#include "../components/prime_binomial_table.hpp"
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>
#if defined(__linux__) && defined(__AVX2__)
#include <sys/mman.h>
#endif

#if CP_GNU_X86 && defined(__AVX2__)
namespace binomial_batch_detail {
struct Factorials : Ring {
	static constexpr int bits = 3, step = 1 << bits;
	std::unique_ptr<U[]> table;
	U twice_div;
	bool full;
	Factorials(U p, U n) : Ring(p), twice_div(mul(1, 2)), full(p <= (1u << 20) && n >= (p - 1) / 2) {
		if (full) build<1>(p - 1);
		else build<8>(n);
	}
	template <U width> void build(U n) {
		U p = mod;
		U sz = (n + width / 2) / width;
		U len = ((sz + 63) / 64) * 8;
		table = std::make_unique_for_overwrite<U[]>(1 + len * 8);
		U *t = table.get();
#if defined(MADV_HUGEPAGE) && defined(__linux__)
		std::uintptr_t begin = (std::uintptr_t(t) + 4095) & ~4095ull;
		if (len >= 131072)
			madvise((void *)begin, (std::uintptr_t(t + 8 * len + 1) - begin) & ~4095ull, MADV_HUGEPAGE);
#endif
		t[0] = one;
		if (!sz) return;
		U coeff[width + 1][8];
		for (U i = 0; i < 8; i++) {
			U a[width + 1];
			for (U j = 0; j <= width; j++) {
				a[j] = one;
				for (U k = 1; k <= width; k++) a[j] = mul(a[j], ((i * len + j) * width + k) % p);
			}
			for (U j = 0; j <= width; j++) {
				coeff[j][i] = a[0];
				for (U k = 0; k + j < width; k++) a[k] = a[k + 1] >= a[k] ? a[k + 1] - a[k] : a[k + 1] + p - a[k];
			}
		}
		V diff[width + 1];
		for (U i = 0; i <= width; ++i) diff[i] = load(coeff[i]);
		V cur = set(one);
		for (U i = 0; i < len; i += 8) {
			V x[8];
			for (U j = 0; j < 8; ++j) {
				x[j] = cur = prod(cur, diff[0]);
#pragma GCC unroll 8
				for (U k = 0; k < width; ++k) diff[k] = addv(diff[k], diff[k + 1]);
			}
			transpose(x, t + i + 1, len);
		}
		U last[8];
		save(last, norm(cur));
		U base = last[0];
		for (U lane = 1; lane < 8; ++lane) {
			U *dest = t + 1 + lane * len;
			for (U j = 0; j < len; j += 8) save(dest + j, prod(load(dest + j), set(base)));
			base = mul(base, last[lane]);
		}
		if (sz * width >= p) t[sz] = p - one;
	}
	inline V gather(V index) const { return _mm256_i32gather_epi32((int *)table.get(), index, 4); }
	__attribute__((always_inline)) inline V dense(const Query *src) const {
		V n, k;
		deinterleave(src, n, k);
		V low = _mm256_min_epu32(n, k);
		V good = _mm256_cmpeq_epi32(k, low);
		V invk = _mm256_sub_epi32(set(mod - 1), low);
		V invr = _mm256_sub_epi32(set(mod - 1), _mm256_sub_epi32(n, low));
		V v = prod(gather(n), prod(gather(invk), gather(invr)));
		v = norm(prod(v, set(1)));
		v = blend(v, _mm256_sub_epi32(set(mod), v), _mm256_slli_epi32(n, 31));
		return _mm256_and_si256(good, v);
	}
	inline Frac lookup(V x) const {
		V idx = _mm256_srli_epi32(_mm256_add_epi32(x, set(step / 2)), bits);
		V mark = _mm256_min_epu32(set(mod - 1), _mm256_slli_epi32(idx, bits));
		V before = _mm256_min_epu32(x, mark);
		V dist = _mm256_abs_epi32(_mm256_sub_epi32(mark, x));
		V start = gather(idx);
		V backward = _mm256_cmpgt_epi32(mark, x);

		V u = _mm256_add_epi32(before, set(1)), v = _mm256_add_epi32(before, dist);
		V pair = prod(u, v);
		V mid = blend(set(one), _mm256_add_epi32(before, set(2)), _mm256_cmpeq_epi32(dist, set(3)));
		V second = blend(mid, addv(pair, set(twice_div)), _mm256_cmpeq_epi32(dist, set(4)));
		V left = blend(set(one), u, _mm256_cmpeq_epi32(dist, set(1)));
		left = blend(left, pair, _mm256_cmpgt_epi32(dist, set(1)));
		V z = prod(prod(left, second), blend(start, set(one), backward));
		return {blend(z, start, backward), blend(set(one), z, backward)};
	}
	__attribute__((always_inline)) inline Frac ratio(const Query *src) const {
		V n, k;
		deinterleave(src, n, k);
		V good = _mm256_cmpeq_epi32(_mm256_min_epu32(n, k), k);
		k = _mm256_and_si256(good, k);
		V r = _mm256_sub_epi32(n, k);
		auto a = lookup(n), b = lookup(k), c = lookup(r);
		return {_mm256_and_si256(good, prod(a.a, prod(b.b, c.b))), prod(a.b, prod(b.a, c.a))};
	}
	void solve(const Query *src, U *out, std::size_t n) const {
		if (full) {
			std::size_t i = 0;
			for (; i + 8 <= n; i += 8) {
				if (i + 32 <= n)
					for (std::size_t j = i + 24; j < i + 32; j++) {
						auto [x, k] = src[j];
						U y = std::min(x, k);
						__builtin_prefetch(table.get() + x);
						__builtin_prefetch(table.get() + (mod - 1 - y));
						__builtin_prefetch(table.get() + (mod - 1 - x + y));
					}
				save(out + i, dense(src + i));
			}
			if (i < n) {
				U dst[8];
				Query tail[8]{};
				std::copy_n(src + i, n - i, tail);
				save(dst, dense(tail));
				std::copy_n(dst, n - i, out + i);
			}
			return;
		}

		divide(src, out, n, [&](const Query *cur, std::size_t size) {
			if (size >= 40) {
				const auto *v = cur + 32;
				const auto *t = table.get();
#pragma GCC unroll 8
				for (int j = 0; j < 8; ++j) {
					U x = v[j].first, k = std::min(x, v[j].second);
					__builtin_prefetch(t + ((x + step / 2) >> bits));
					__builtin_prefetch(t + ((k + step / 2) >> bits));
					__builtin_prefetch(t + ((x - k + step / 2) >> bits));
				}
			}
			return ratio(cur);
		});
	}
};
}
#endif

class PrimeBinomialBatch {
	using U = std::uint32_t;
	U limit;
	bool parity;
	std::optional<prime_binomial_detail::Table> scalar;
#if CP_GNU_X86 && defined(__AVX2__)
	std::optional<binomial_batch_detail::Factorials> fast;
#endif

  public:
	PrimeBinomialBatch(U prime, U max_n) : limit(max_n), parity(prime == 2) {
		if (prime < 2 || max_n >= prime) throw std::invalid_argument("PrimeBinomialBatch parameters");
#if CP_GNU_X86 && defined(__AVX2__)
		if (prime > 2 && prime < (1u << 30)) {
			fast.emplace(prime, max_n);
			return;
		}
#endif
		scalar.emplace(prime, max_n);
	}
	[[nodiscard]] std::vector<U> comb(std::span<const std::pair<U, U>> queries) const {
		U maximum = 0;
		for (const auto &q : queries) maximum = std::max(maximum, q.first);
		if (maximum > limit) throw std::out_of_range("PrimeBinomialBatch n");
		std::vector<U> result(queries.size());
		if (parity) {
			for (std::size_t i = 0; i < queries.size(); i++) result[i] = queries[i].first >= queries[i].second;
			return result;
		}
#if CP_GNU_X86 && defined(__AVX2__)
		if (fast) {
			if (!binomial_batch_detail::Ring::compact(
			        queries.data(), result.data(), queries.size(),
			        [&](const auto *s, auto *d, std::size_t n) { fast->solve(s, d, n); }))
				fast->solve(queries.data(), result.data(), queries.size());
			return result;
		}
#endif
		for (std::size_t i = 0; i < queries.size(); ++i)
			result[i] = scalar->comb(queries[i].first, queries[i].second);
		return result;
	}
};

#endif
