#ifndef CP_BINOMIAL_BATCH_SIMD_HPP
#define CP_BINOMIAL_BATCH_SIMD_HPP

#include "compiler_features.hpp"
#include "montgomery32.hpp"
#if CP_GNU_X86 && defined(__AVX2__)
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <immintrin.h>
#include <memory>
#include <type_traits>
#include <utility>

namespace binomial_batch_detail {
using U = std::uint32_t;
using Query = std::pair<U, U>;
static_assert(std::is_standard_layout_v<Query> && sizeof(Query) == 2 * sizeof(U));
using V = __m256i;
struct Ring : Montgomery32 {
	using Montgomery32::Montgomery32;
	static V set(U n) { return _mm256_set1_epi32(n); }
	static V load(const U *s) { return _mm256_loadu_si256((const V *)s); }
	static void save(U *s, V v) { _mm256_storeu_si256((V *)s, v); }
	V norm(V a) const { return _mm256_min_epu32(a, _mm256_sub_epi32(a, set(mod))); }
	V addv(V a, V b) const {
		V c = _mm256_add_epi32(a, b);
		return _mm256_min_epu32(c, _mm256_sub_epi32(c, set(2 * mod)));
	}
	V red(V a) const { return _mm256_add_epi64(a, _mm256_mul_epu32(_mm256_mul_epu32(a, set(-inverse)), set(mod))); }
	V prod(V a, V b) const {
		V l = red(_mm256_mul_epu32(a, b));
		V r = red(_mm256_mul_epu32(_mm256_srli_epi64(a, 32), _mm256_srli_epi64(b, 32)));
		return _mm256_blend_epi32(_mm256_srli_epi64(l, 32), r, 0xaa);
	}
	V inverse_product(V x) const {
		V z = set(one);
		for (U n = mod - 2; n; n /= 2) {
			if (n & 1) z = prod(z, x);
			x = prod(x, x);
		}
		return z;
	}
	static void transpose(V *x, U *dst, U d) {
		V a[8], b[8];
		for (int i = 0; i < 8; i += 2) {
			a[i] = _mm256_unpacklo_epi32(x[i], x[i + 1]);
			a[i + 1] = _mm256_unpackhi_epi32(x[i], x[i + 1]);
		}
		for (int i = 0; i < 8; i += 4) {
			b[i] = _mm256_unpacklo_epi64(a[i], a[i + 2]);
			b[i + 1] = _mm256_unpackhi_epi64(a[i], a[i + 2]);
			b[i + 2] = _mm256_unpacklo_epi64(a[i + 1], a[i + 3]);
			b[i + 3] = _mm256_unpackhi_epi64(a[i + 1], a[i + 3]);
		}
		for (int i = 0; i < 4; ++i) {
			save(dst + i * d, _mm256_permute2x128_si256(b[i], b[i + 4], 0x20));
			save(dst + (i + 4) * d, _mm256_permute2x128_si256(b[i], b[i + 4], 0x31));
		}
	}
	static void deinterleave(const Query *src, V &x, V &y) {
		V a, b;
		std::memcpy(&a, src, 32);
		std::memcpy(&b, src + 4, 32);
		V c = _mm256_permute2x128_si256(a, b, 0x20), d = _mm256_permute2x128_si256(a, b, 0x31);
		x = (V)_mm256_shuffle_ps((__m256)c, (__m256)d, 0x88);
		y = (V)_mm256_shuffle_ps((__m256)c, (__m256)d, 0xdd);
	}
	template <class Eval> static bool compact(const Query *src, U *out, std::size_t n, Eval eval) {
		if (n < 128) return false;
		int zeros = 0;
		for (unsigned i = 0; i < 128; i++) zeros += src[i].second > src[i].first;
		if (zeros < 36) return false;
		static constexpr auto perm = [] {
			struct alignas(32) Layout {
				U pack[16][8]{}, scatter[256][8]{};
			};
			Layout a{};
			for (int mask = 0; mask < 16; mask++) {
				int j = 0;
				for (int i = 0; i < 4; i++)
					if (mask >> i & 1) {
						a.pack[mask][j++] = 2 * i;
						a.pack[mask][j++] = 2 * i + 1;
					}
			}
			for (int mask = 0; mask < 256; mask++) {
				int j = 0;
				for (int i = 0; i < 8; i++) a.scatter[mask][i] = mask >> i & 1 ? j++ : ~0u;
			}
			return a;
		}();
		auto buf = std::make_unique<Query[]>(n);
		auto masks = std::make_unique_for_overwrite<unsigned char[]>(n / 8);
		std::size_t m = 0, i = 0;
		for (; i + 8 <= n; i += 8) {
			V x, y;
			deinterleave(src + i, x, y);
			const unsigned mask = _mm256_movemask_ps((__m256)_mm256_cmpeq_epi32(y, _mm256_min_epu32(x, y)));
			masks[i / 8] = mask;
			for (unsigned j = 0; j < 2; j++) {
				V a;
				std::memcpy(&a, src + i + 4 * j, 32);
				unsigned k = (mask >> (4 * j)) & 15;
				V v = _mm256_permutevar8x32_epi32(a, load(perm.pack[k]));
				_mm256_storeu_si256((V *)(buf.get() + m), v);
				m += __builtin_popcount(k);
			}
		}
		std::copy_n(src + i, n - i, buf.get() + m);
		eval(buf.get(), out, m + n - i);
		for (std::size_t k = n; k > i; k--) out[k - 1] = out[m + k - i - 1];
		while (i) {
			i -= 8;
			U mask = masks[i / 8];
			m -= __builtin_popcount(mask);
			V index = load(perm.scatter[mask]);
			V v = _mm256_permutevar8x32_epi32(load(out + m), index);
			save(out + i, _mm256_andnot_si256(_mm256_srai_epi32(index, 31), v));
		}
		return true;
	}

	struct Frac {
		V a, b;
	};
	static V blend(V a, V b, V c) { return (V)_mm256_blendv_ps((__m256)a, (__m256)b, (__m256)c); }
	template <class Eval> void divide(const Query *src, U *out, std::size_t n, Eval eval) const {
		auto den = std::make_unique_for_overwrite<U[]>(n);
		V d = set(one);
		std::size_t i = 0;
		for (; i + 8 <= n; i += 8) {
			auto a = eval(src + i, n - i);
			save(out + i, prod(a.a, d));
			save(den.get() + i, a.b);
			d = prod(d, a.b);
		}
		if (i) {
			V w = prod(inverse_product(d), set(1));
#pragma GCC unroll 2
			for (std::size_t j = i; j;) {
				j -= 8;
				V x = prod(w, load(out + j));
				save(out + j, norm(x));
				w = prod(w, load(den.get() + j));
			}
		}
		if (i < n) {
			U dst[8];
			Query tail[8]{};
			std::copy_n(src + i, n - i, tail);
			auto a = eval(tail, 8);
			save(dst, norm(prod(prod(a.a, inverse_product(a.b)), set(1))));
			std::copy_n(dst, n - i, out + i);
		}
	}
};
}
#endif
#endif
