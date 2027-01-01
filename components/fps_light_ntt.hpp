#ifndef FPS_LIGHT_NTT_HPP
#define FPS_LIGHT_NTT_HPP

#include <algorithm>
#include <bit>
#include "assert.hpp"
#include <cstddef>
#include <type_traits>
#include <vector>
#include "../math/mint.hpp"

#if CP_GNU_X86
#include <immintrin.h>
#endif

#if CP_GCC_X86
#pragma GCC push_options
#pragma GCC optimize("O3")
#endif

namespace fps_light_detail {
using std::size_t;
using Series = std::vector<mint>;
static_assert(sizeof(mint) == sizeof(unsigned) && std::is_trivially_copyable_v<mint>);
inline bool simd_available() {
#if CP_GNU_X86
	return __builtin_cpu_supports("avx2");
#else
	return false;
#endif
}
template<bool Inverse>
void scalar_stage(mint *a, size_t n, size_t h, const mint *roots) {
	for (size_t start = 0; start < n; start += h * 2)
		for (size_t j = 0; j < h; ++j) {
			mint x = a[start + j], y = a[start + j + h];
			if constexpr (Inverse) y *= roots[j];
			a[start + j] = x + y;
			a[start + j + h] = x - y;
			if constexpr (!Inverse) a[start + j + h] *= roots[j];
		}
}

#if CP_GNU_X86
using Vec = __m256i;
[[gnu::target("avx2")]]
inline Vec load8(const mint *p) {
	return _mm256_loadu_si256(reinterpret_cast<const Vec *>(p));
}
[[gnu::target("avx2")]]
inline void store8(mint *p, Vec x) {
	_mm256_storeu_si256(reinterpret_cast<Vec *>(p), x);
}

[[gnu::target("avx2")]]
inline Vec product(Vec x, Vec y) {
	const auto p = _mm256_set1_epi32(mint::mod());
	auto even = _mm256_mul_epu32(x, y);
	auto odd = _mm256_mul_epu32(_mm256_srli_epi64(x, 32), _mm256_srli_epi64(y, 32));
	const auto inv = _mm256_set1_epi32(998244351);
	even = _mm256_srli_epi64(_mm256_add_epi64(even, _mm256_mul_epu32(_mm256_mul_epu32(even, inv), p)), 32);
	odd = _mm256_add_epi64(odd, _mm256_mul_epu32(_mm256_mul_epu32(odd, inv), p));
	return _mm256_blend_epi32(even, odd, 0xaa);
}

[[gnu::target("avx2")]]
inline Vec fixed_product(Vec x, Vec w, Vec q) {
	auto even = _mm256_mul_epu32(x, q);
	auto odd = _mm256_mul_epu32(_mm256_srli_epi64(x, 32), _mm256_srli_epi64(q, 32));
	q = _mm256_blend_epi32(_mm256_srli_epi64(even, 32), odd, 0xaa);
	return _mm256_sub_epi32(_mm256_mullo_epi32(x, w), _mm256_mullo_epi32(q, _mm256_set1_epi32(mint::mod())));
}

[[gnu::target("avx2")]]
inline void pointwise_avx2(mint *a, const mint *b, size_t n) {
	size_t i = 0;
	for (; i + 8 <= n; i += 8) {
		store8(a + i, product(load8(a + i), load8(b + i)));
	}
	for (; i < n; ++i) a[i] *= b[i];
}

[[gnu::target("avx2")]]
inline Vec sum_vec(Vec x, Vec y) {
	auto z = _mm256_add_epi32(x, y);
	return _mm256_min_epu32(z, _mm256_sub_epi32(z, _mm256_set1_epi32(2 * mint::mod())));
}

[[gnu::target("avx2")]]
inline Vec diff_vec(Vec x, Vec y) {
	auto z = _mm256_sub_epi32(x, y);
	return _mm256_min_epu32(z, _mm256_add_epi32(z, _mm256_set1_epi32(2 * mint::mod())));
}

template<int Half, bool Inverse>
__attribute__((target("avx2"), always_inline))
inline Vec leaf_stage(Vec x, Vec w, Vec q) {
	constexpr int mask = Half == 4 ? 0xf0 : Half == 2 ? 0xcc : 0xaa;
	if constexpr (Half == 2) {
		w = _mm256_permute2x128_si256(w, w, 0);
		q = _mm256_permute2x128_si256(q, q, 0);
	}
	if constexpr (Inverse && Half > 1) x = _mm256_blend_epi32(x, fixed_product(x, w, q), mask);
	Vec y;
	if constexpr (Half == 4) y = _mm256_permute2x128_si256(x, x, 1);
	if constexpr (Half == 2) y = _mm256_shuffle_epi32(x, 0x4e);
	if constexpr (Half == 1) y = _mm256_shuffle_epi32(x, 0xb1);
	auto high = diff_vec(y, x);
	if constexpr (!Inverse && Half > 1) high = fixed_product(high, w, q);
	return _mm256_blend_epi32(sum_vec(x, y), high, mask);
}

template<bool Inverse>
[[gnu::target("avx2")]]
void leaf8(mint *a, size_t n, const mint *roots) {
	alignas(32) unsigned values[8], quotients[8];
	for (int i = 0; i < 8; ++i) {
		values[i] = roots[i].val();
		quotients[i] = (1ULL * values[i] << 32) / mint::mod();
	}
	auto w = _mm256_load_si256(reinterpret_cast<const Vec *>(values));
	auto q = _mm256_load_si256(reinterpret_cast<const Vec *>(quotients));
	for (size_t i = 0; i < n; i += 8) {
		auto x = load8(a + i);
		x = leaf_stage<Inverse ? 1 : 4, Inverse>(x, w, q);
		x = leaf_stage<2, Inverse>(x, w, q);
		x = leaf_stage<Inverse ? 4 : 1, Inverse>(x, w, q);
		store8(a + i, x);
	}
}

template<bool Add = false>
[[gnu::target("avx2")]]
inline void scale_avx2(mint *a, size_t n, mint factor, const mint *src = nullptr) {
	if constexpr (!Add) src = a;
	unsigned v = factor.val();
	auto f = _mm256_set1_epi32(v), q = _mm256_set1_epi32((1ULL * v << 32) / mint::mod());
	size_t i = 0;
	for (; i + 8 <= n; i += 8) {
		auto x = fixed_product(load8(src + i), f, q);
		if constexpr (Add) x = sum_vec(load8(a + i), x);
		store8(a + i, x);
	}
	for (; i < n; ++i) {
		if constexpr (Add) a[i] += src[i] * factor;
		else a[i] *= factor;
	}
}

template<bool Inverse>
[[gnu::target("avx2")]]
void vector_stage(mint *a, size_t n, size_t h, const mint *roots) {
	for (size_t start = 0; start < n; start += h * 2)
		for (size_t j = 0; j < h; j += 8) {
			auto *first = a + start + j;
			auto x = load8(first), y = load8(first + h);
			auto w = load8(roots + j);
			if constexpr (Inverse) y = product(y, w);
			auto sum = sum_vec(x, y), difference = diff_vec(x, y);
			if constexpr (!Inverse) difference = product(difference, w);
			store8(first, sum);
			store8(first + h, difference);
		}
}
#endif

struct Roots {
	Series forward{0, 1}, inverse{0, 1};
	void prepare(size_t n) {
		size_t begin = forward.size();
		if (begin >= n) return;
		forward.resize(n), inverse.resize(n);
		for (size_t h = begin; h < n; h *= 2) {
			mint step = mint(3).pow((mint::mod() - 1) / (h * 2));
			for (size_t j = 0; j < h / 2; ++j) {
				forward[h + 2 * j] = forward[h / 2 + j];
				forward[h + 2 * j + 1] = forward[h / 2 + j] * step;
			}
			inverse[h] = 1;
			for (size_t j = 1; j < h; ++j) inverse[h + j] = -forward[2 * h - j];
		}
	}
};

inline void pointwise(Series &a, const Series &b, [[maybe_unused]] bool vectorized = simd_available()) {
	assert(a.size() <= b.size());
#if CP_GNU_X86
	if (vectorized) return pointwise_avx2(a.data(), b.data(), a.size());
#endif
	for (size_t i = 0; i < a.size(); ++i) a[i] *= b[i];
}

inline void scale(Series &a, mint factor, [[maybe_unused]] bool vectorized = simd_available()) {
#if CP_GNU_X86
	if (vectorized) return scale_avx2(a.data(), a.size(), factor);
#endif
	for (auto &x : a) x *= factor;
}

inline void transform(Series &a, bool inverse = false) {
	size_t n = a.size();
	assert(std::has_single_bit(n) && n <= (size_t(1) << 23));
	static Roots roots;
	roots.prepare(n);
	auto *w = (inverse ? roots.inverse : roots.forward).data();
	auto *x = a.data();
#if CP_GNU_X86
	if (simd_available() && n >= 8) {
		if (inverse) {
			leaf8<true>(x, n, w);
			for (size_t h = 8; h < n; h *= 2) vector_stage<true>(x, n, h, w + h);
		} else {
			for (size_t h = n / 2; h >= 8; h /= 2) vector_stage<false>(x, n, h, w + h);
			leaf8<false>(x, n, w);
		}
	} else
#endif
	if (inverse) {
		for (size_t h = 1; h < n; h *= 2) scalar_stage<true>(x, n, h, w + h);
	} else {
		for (size_t h = n / 2; h; h /= 2) scalar_stage<false>(x, n, h, w + h);
	}
	if (inverse) scale(a, mint::raw(mint::mod() - (mint::mod() - 1) / n));
}

inline Series multiply(const Series &a, const Series &b) {
	if (a.empty() || b.empty()) return {};
	size_t length = a.size() + b.size() - 1;
	assert(length <= (1u << 23));
	if (a.size() > b.size()) return multiply(b, a);
	const size_t m = a.size(), l = b.size();
	if (m <= 32) {
		Series result(length);
#if CP_GNU_X86
		if (l >= 64 && simd_available()) {
			for (size_t i = 0; i < m; ++i) scale_avx2<true>(result.data() + i, l, a[i], b.data());
			return result;
		}
#endif
		for (size_t i = 0; i < m; ++i)
			for (size_t j = 0; j < l; ++j) result[i + j] += a[i] * b[j];
		return result;
	}
	if (l >= 32768 && m <= l / 32) {
		const size_t n = 8 * std::bit_ceil(m), stride = n - m + 1;
		Series result(length), x(n), y(n);
		std::copy(a.begin(), a.end(), y.begin());
		transform(y);
		for (size_t i = 0; i < l; i += stride) {
			size_t count = std::min(stride, l - i);
			std::copy_n(b.data() + i, count, x.data());
			std::fill(x.begin() + count, x.end(), mint{});
			transform(x);
			pointwise(x, y);
			transform(x, true);
			for (size_t j = 0; j < m - 1; ++j) result[i + j] += x[j];
			std::copy_n(x.data() + m - 1, count, result.data() + i + m - 1);
		}
		return result;
	}
	size_t n = std::bit_floor(length);
	if (length - n > 32) n *= 2;
	auto prepare = [&](const Series &input) {
		Series x;
		x.reserve(std::max(length, n));
		x.insert(x.end(), input.begin(), input.end());
		x.resize(n);
		transform(x);
		return x;
	};
	Series x = prepare(a);
	if (&a == &b) pointwise(x, x);
	else pointwise(x, prepare(b));
	transform(x, true);
	x.resize(length);
	for (size_t i = n; i < length; ++i) {
		for (size_t j = i + 1 - l; j < m; ++j) x[i] += a[j] * b[i - j];
		x[i - n] -= x[i];
	}
	return x;
}
}

#if CP_GCC_X86
#pragma GCC pop_options
#endif

#endif
