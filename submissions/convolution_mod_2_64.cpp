#line 1 "test/convolution_mod_2_64.test.cpp"
#define PROBLEM "https://judge.yosupo.jp/problem/convolution_mod_2_64"
#line 1 "convolution/convolution_mod_2_64.hpp"



#line 1 "convolution/convolution_ntt.hpp"



#line 1 "components/convolution_mod_backend.hpp"



namespace convolution_mod_detail { struct FullBackend; }
#ifndef CP_CONVOLUTION_MOD_BACKEND
#define CP_CONVOLUTION_MOD_BACKEND 1
namespace convolution_mod_detail { using DefaultBackend = FullBackend; }
#endif

#line 1 "components/convolution_mod_core.hpp"



#line 1 "components/ntt_mod_core.hpp"



#include <algorithm>
#include <bit>
#line 1 "components/assert.hpp"



#include <cassert>
#ifndef assert
// oj-bundle may omit a repeated <cassert>.
#include <assert.h>
#endif


#line 7 "components/ntt_mod_core.hpp"
#include <cstddef>
#include <cstdint>
#include <limits>
#include <vector>
#if defined(__x86_64__) || defined(__i386__)
#include <immintrin.h>
#endif

namespace ntt_mod_detail {
inline constexpr std::size_t naive_limit = 32;

struct ConvolutionShape {
	std::size_t length, n, block;
	bool blocked;
	ConvolutionShape(std::size_t small, std::size_t large) : length(small + large - 1) {
		blocked = small > naive_limit && large / small >= 8;
		n = std::bit_ceil(blocked ? 2 * small - 1 : length);
		if (blocked && large >= 32768 && 64 < small && small <= 1024 && large / small >= 32) n = 8 * std::bit_ceil(small);
		block = n - small + 1;
	}
};

template <class T>
constexpr std::uint32_t residue(T value, std::uint32_t mod) {
	if constexpr (std::numeric_limits<T>::is_signed) {
		auto r = std::int64_t(value) % mod;
		return r < 0 ? r + mod : r;
	} else return value % mod;
}

#if defined(__x86_64__) || defined(__i386__)
__attribute__((target("avx2"), always_inline))
inline __m256i load256(const void *p) { return _mm256_loadu_si256(static_cast<const __m256i *>(p)); }
__attribute__((target("avx2"), always_inline))
inline void store256(void *p, __m256i x) { _mm256_storeu_si256(static_cast<__m256i *>(p), x); }

#endif

template <std::uint32_t mod> struct Vector;

template <std::uint32_t mod>
constexpr std::uint32_t power(std::uint32_t a, std::uint32_t k) {
	std::uint32_t result = 1;
	for (; k; k >>= 1, a = std::uint64_t(a) * a % mod)
		if (k & 1) result = std::uint64_t(result) * a % mod;
	return result;
}

template <std::uint32_t mod>
std::uint32_t shoup(std::uint32_t value, std::uint32_t factor, std::uint32_t quotient) {
	std::uint32_t q = std::uint64_t(value) * quotient >> 32;
	std::uint32_t result = value * factor - q * mod;
	return result < mod ? result : result - mod;
}

template <std::uint32_t mod, bool inverse = true>
void butterfly(std::uint32_t *a, std::size_t n, std::size_t half,
		const std::uint32_t *roots, const std::uint32_t *quotients) {
	for (std::size_t start = 0; start < n; start += 2 * half)
		for (std::size_t j = 0; j < half; ++j) {
			std::uint32_t x = a[start + j], y = a[start + j + half];
			if constexpr (inverse) y = shoup<mod>(y, roots[j], quotients[j]);
			a[start + j] = x + y < mod ? x + y : x + y - mod;
			std::uint32_t difference = x >= y ? x - y : x + mod - y;
			if constexpr (!inverse) difference = shoup<mod>(difference, roots[j], quotients[j]);
			a[start + j + half] = difference;
		}
}

#if defined(__x86_64__) || defined(__i386__)
template <std::uint32_t mod, bool inverse = true>
[[gnu::target("avx2")]]
void butterfly_avx2(std::uint32_t *a, std::size_t n, std::size_t half,
		const std::uint32_t *roots, const std::uint32_t *quotients) {
	using V = Vector<mod>;
	for (std::size_t start = 0; start < n; start += 2 * half)
		for (std::size_t j = 0; j < half; j += 8) {
			auto x = load256(a + start + j);
			auto y = load256(a + start + j + half);
			auto r = load256(roots + j);
			auto q = load256(quotients + j);
			if constexpr (inverse) y = V::multiply(y, r, q);
			store256(a + start + j, V::add(x, y));
			auto difference = V::subtract(x, y);
			if constexpr (!inverse) difference = V::multiply(difference, r, q);
			store256(a + start + j + half, difference);
		}
}

template <std::uint32_t mod>
struct Vector {
	static constexpr std::uint32_t range = mod < (std::uint32_t(1) << 30) ? 2 * mod : mod;
	__attribute__((target("avx2"), always_inline))
	static inline __m256i add(__m256i x, __m256i y) {
		auto sum = _mm256_add_epi32(x, y);
		return _mm256_min_epu32(sum, _mm256_sub_epi32(sum, _mm256_set1_epi32(range)));
	}
	__attribute__((target("avx2"), always_inline))
	static inline __m256i subtract(__m256i x, __m256i y) {
		auto difference = _mm256_sub_epi32(x, y);
		return _mm256_min_epu32(difference, _mm256_add_epi32(difference, _mm256_set1_epi32(range)));
	}
	__attribute__((target("avx2"), always_inline))
	static inline __m256i multiply(__m256i x, __m256i factor, __m256i quotient) {
		auto even = _mm256_mul_epu32(x, quotient);
		auto odd = _mm256_mul_epu32(_mm256_srli_epi64(x, 32), _mm256_srli_epi64(quotient, 32));
		auto q = _mm256_blend_epi32(_mm256_srli_epi64(even, 32), odd, 0xaa);
		auto result = _mm256_sub_epi32(_mm256_mullo_epi32(x, factor), _mm256_mullo_epi32(q, _mm256_set1_epi32(mod)));
		if constexpr (range == 2 * mod) return result;
		return _mm256_min_epu32(result, _mm256_sub_epi32(result, _mm256_set1_epi32(mod)));
	}
};

template <std::uint32_t mod, bool inverse>
[[gnu::target("avx2")]]
void leaf_avx2(std::uint32_t *a, std::size_t n, const std::uint32_t *roots, const std::uint32_t *quotients) {
	using V = Vector<mod>;
	auto r4 = _mm256_broadcastsi128_si256(_mm_loadu_si128(reinterpret_cast<const __m128i *>(roots + 4)));
	auto q4 = _mm256_broadcastsi128_si256(_mm_loadu_si128(reinterpret_cast<const __m128i *>(quotients + 4)));
	auto r2 = _mm256_setr_epi32(roots[2], roots[3], roots[2], roots[3], roots[2], roots[3], roots[2], roots[3]);
	auto q2 = _mm256_setr_epi32(quotients[2], quotients[3], quotients[2], quotients[3], quotients[2], quotients[3], quotients[2], quotients[3]);
	for (std::size_t i = 0; i < n; i += 8) {
		auto x = load256(a + i);
		if constexpr (!inverse) {
			auto y = _mm256_permute2x128_si256(x, x, 1);
			x = _mm256_blend_epi32(V::add(x, y), V::multiply(V::subtract(y, x), r4, q4), 0xf0);
			y = _mm256_shuffle_epi32(x, 0x4e);
			x = _mm256_blend_epi32(V::add(x, y), V::multiply(V::subtract(y, x), r2, q2), 0xcc);
			y = _mm256_shuffle_epi32(x, 0xb1);
			x = _mm256_blend_epi32(V::add(x, y), V::subtract(y, x), 0xaa);
		} else {
			auto y = _mm256_shuffle_epi32(x, 0xb1);
			x = _mm256_blend_epi32(V::add(x, y), V::subtract(y, x), 0xaa);
			x = _mm256_blend_epi32(x, V::multiply(x, r2, q2), 0xcc);
			y = _mm256_shuffle_epi32(x, 0x4e);
			x = _mm256_blend_epi32(V::add(x, y), V::subtract(y, x), 0xcc);
			x = _mm256_blend_epi32(x, V::multiply(x, r4, q4), 0xf0);
			y = _mm256_permute2x128_si256(x, x, 1);
			x = _mm256_blend_epi32(V::add(x, y), V::subtract(y, x), 0xf0);
		}
		store256(a + i, x);
	}
}

template <std::uint32_t mod, bool inverse>
[[gnu::target("avx2")]]
void pair_avx2(std::uint32_t *a, std::size_t n, std::size_t h, const std::uint32_t *roots, const std::uint32_t *quotients) {
	using V = Vector<mod>;
	for (std::size_t start = 0; start < n; start += 4 * h)
		for (std::size_t j = 0; j < h; j += 8) {
			auto x0 = load256(a + start + j);
			auto x1 = load256(a + start + j + h);
			auto x2 = load256(a + start + j + 2 * h);
			auto x3 = load256(a + start + j + 3 * h);
			auto r0 = load256(roots + 2 * h + j);
			auto q0 = load256(quotients + 2 * h + j);
			auto r1 = load256(roots + 3 * h + j);
			auto q1 = load256(quotients + 3 * h + j);
			auto r2 = load256(roots + h + j);
			auto q2 = load256(quotients + h + j);
			if constexpr (!inverse) {
				auto y0 = V::add(x0, x2), y1 = V::add(x1, x3);
				auto y2 = V::multiply(V::subtract(x0, x2), r0, q0);
				auto y3 = V::multiply(V::subtract(x1, x3), r1, q1);
				x0 = V::add(y0, y1); x1 = V::multiply(V::subtract(y0, y1), r2, q2);
				x2 = V::add(y2, y3); x3 = V::multiply(V::subtract(y2, y3), r2, q2);
			} else {
				x1 = V::multiply(x1, r2, q2); x3 = V::multiply(x3, r2, q2);
				auto y0 = V::add(x0, x1), y1 = V::subtract(x0, x1);
				auto y2 = V::multiply(V::add(x2, x3), r0, q0);
				auto y3 = V::multiply(V::subtract(x2, x3), r1, q1);
				x0 = V::add(y0, y2); x2 = V::subtract(y0, y2);
				x1 = V::add(y1, y3); x3 = V::subtract(y1, y3);
			}
			store256(a + start + j, x0);
			store256(a + start + j + h, x1);
			store256(a + start + j + 2 * h, x2);
			store256(a + start + j + 3 * h, x3);
		}
}

template <std::uint32_t mod>
[[gnu::target("avx2")]]
void build_roots_avx2(std::uint32_t *roots, std::uint32_t *quotients, std::size_t half, std::uint32_t step) {
	std::uint32_t initial[8], w = 1;
	for (int i = 0; i < 8; ++i) {
		initial[i] = w;
		w = std::uint64_t(w) * step % mod;
	}
	auto x = load256(initial);
	auto factor = _mm256_set1_epi32(w), quotient = _mm256_set1_epi32((std::uint64_t(w) << 32) / mod);
	for (std::size_t j = 0; j < half; j += 8) {
		x = _mm256_min_epu32(x, _mm256_sub_epi32(x, _mm256_set1_epi32(mod)));
		store256(roots + j, x);
		for (int k = 0; k < 8; ++k) quotients[j + k] = (std::uint64_t(roots[j + k]) << 32) / mod;
		x = Vector<mod>::multiply(x, factor, quotient);
	}
}
#endif

template <std::uint32_t mod, std::uint32_t root>
struct Plan {
	std::vector<std::uint32_t> roots, quotients;
	explicit Plan(std::size_t n, [[maybe_unused]] bool vectorized = false) : roots(n), quotients(n) {
		static_assert(mod > 2 && mod < (std::uint32_t(1) << 31));
		assert(std::has_single_bit(n) && (mod - 1) % n == 0);
		if (n == 1) return;
		std::size_t half = n / 2;
		std::uint32_t step = power<mod>(root, (mod - 1) / n), w = 1;
#if defined(__x86_64__) || defined(__i386__)
		if (vectorized && half >= 8) build_roots_avx2<mod>(roots.data() + half, quotients.data() + half, half, step);
		else
#endif
		for (std::size_t j = 0; j < half; ++j) {
			roots[half + j] = w;
			quotients[half + j] = (std::uint64_t(w) << 32) / mod;
			w = std::uint64_t(w) * step % mod;
		}
		for (half /= 2; half; half /= 2)
			for (std::size_t j = 0; j < half; ++j) {
				roots[half + j] = roots[2 * half + 2 * j];
				quotients[half + j] = quotients[2 * half + 2 * j];
			}
	}
};

template <std::uint32_t mod, std::uint32_t root>
void forward(std::vector<std::uint32_t> &a, const Plan<mod, root> &plan, [[maybe_unused]] bool vectorized) {
	std::size_t half = a.size() / 2;
#if defined(__x86_64__) || defined(__i386__)
	if (vectorized && a.size() >= 8) {
		for (; half >= 16; half /= 4) pair_avx2<mod, false>(a.data(), a.size(), half / 2, plan.roots.data(), plan.quotients.data());
		if (half == 8) butterfly_avx2<mod, false>(a.data(), a.size(), half, plan.roots.data() + half, plan.quotients.data() + half);
		leaf_avx2<mod, false>(a.data(), a.size(), plan.roots.data(), plan.quotients.data());
		return;
	}
#endif
	for (; half; half /= 2) butterfly<mod, false>(a.data(), a.size(), half, plan.roots.data() + half, plan.quotients.data() + half);
}

template <std::uint32_t mod, std::uint32_t root>
void backward(std::vector<std::uint32_t> &a, const Plan<mod, root> &plan, [[maybe_unused]] bool vectorized) {
	std::size_t half = 1;
#if defined(__x86_64__) || defined(__i386__)
	if (vectorized && a.size() >= 8) {
		leaf_avx2<mod, true>(a.data(), a.size(), plan.roots.data(), plan.quotients.data());
		half = 8;

		for (; 2 * half < a.size(); half *= 4) pair_avx2<mod, true>(a.data(), a.size(), half, plan.roots.data(), plan.quotients.data());
		if (half < a.size()) butterfly_avx2<mod>(a.data(), a.size(), half, plan.roots.data() + half, plan.quotients.data() + half);
		return;
	}
#endif
	for (; half < a.size(); half *= 2) butterfly<mod>(a.data(), a.size(), half, plan.roots.data() + half, plan.quotients.data() + half);
}

#if defined(__x86_64__) || defined(__i386__)
template <std::uint32_t mod>
[[gnu::target("avx2")]]
void scale_avx2(std::uint32_t *a, std::size_t n, std::uint32_t factor, std::uint32_t quotient) {
	auto r = _mm256_set1_epi32(factor), q = _mm256_set1_epi32(quotient);
	for (std::size_t i = 0; i < n; i += 8) {
		auto x = load256(a + i);
		auto y = Vector<mod>::multiply(x, r, q);
		store256(a + i, _mm256_min_epu32(y, _mm256_sub_epi32(y, _mm256_set1_epi32(mod))));
	}
}
#endif

template <std::uint32_t mod>
void scale(std::vector<std::uint32_t> &a, std::uint32_t factor, [[maybe_unused]] bool vectorized) {
	std::uint32_t quotient = (std::uint64_t(factor) << 32) / mod;
#if defined(__x86_64__) || defined(__i386__)
	if (vectorized && a.size() >= 8) {
		scale_avx2<mod>(a.data(), a.size(), factor, quotient);
		return;
	}
#endif
	for (auto &x : a) x = shoup<mod>(x, factor, quotient);
}

template <std::uint32_t mod>
constexpr std::uint32_t negative_inverse = [] {
	std::uint32_t value = mod;
	for (int i = 0; i < 5; ++i) value *= 2 - mod * value;
	return 0 - value;
}();

#if defined(__x86_64__) || defined(__i386__)
template <std::uint32_t mod>
[[gnu::target("avx2")]]
void pointwise_avx2(std::uint32_t *a, const std::uint32_t *b, std::size_t n) {
	auto p = _mm256_set1_epi32(mod), inverse = _mm256_set1_epi32(negative_inverse<mod>);
	for (std::size_t i = 0; i < n; i += 8) {
		auto x = load256(a + i);
		auto y = load256(b + i);
		auto even = _mm256_mul_epu32(x, y);
		auto odd = _mm256_mul_epu32(_mm256_srli_epi64(x, 32), _mm256_srli_epi64(y, 32));
		auto qe = _mm256_mul_epu32(even, inverse), qo = _mm256_mul_epu32(odd, inverse);
		even = _mm256_srli_epi64(_mm256_add_epi64(even, _mm256_mul_epu32(qe, p)), 32);
		odd = _mm256_add_epi64(odd, _mm256_mul_epu32(qo, p));
		x = _mm256_blend_epi32(even, odd, 0xaa);
		x = _mm256_min_epu32(x, _mm256_sub_epi32(x, p));
		store256(a + i, x);
	}
}
#endif

template <std::uint32_t mod>
void pointwise(std::vector<std::uint32_t> &a, const std::vector<std::uint32_t> &b, [[maybe_unused]] bool vectorized) {
#if defined(__x86_64__) || defined(__i386__)
	if (vectorized && a.size() >= 8) {
		pointwise_avx2<mod>(a.data(), b.data(), a.size());
		return;
	}
#endif
	for (std::size_t i = 0; i < a.size(); ++i) {
		std::uint64_t product = std::uint64_t(a[i]) * b[i];
		std::uint32_t q = std::uint32_t(product) * negative_inverse<mod>;
		std::uint32_t value = (product + std::uint64_t(q) * mod) >> 32;
		a[i] = value < mod ? value : value - mod;
	}
}

}


#line 6 "components/convolution_mod_core.hpp"
#include <array>
#line 11 "components/convolution_mod_core.hpp"
#include <type_traits>
#include <utility>
#line 14 "components/convolution_mod_core.hpp"

namespace convolution_mod_detail {
using Word = std::uint32_t;
struct PortableBackend {
	static constexpr bool accelerated = false, specialized = false;
	struct Storage { Word *get() const { return nullptr; } };
	template <Word... Mods> static Storage workspace(std::size_t, std::size_t) { return {}; }
};
#ifndef CP_CONVOLUTION_MOD_BACKEND
#define CP_CONVOLUTION_MOD_BACKEND 1
using DefaultBackend = PortableBackend;
#endif
template <Word Mod = 0, class T>
std::vector<Word> normalize(const std::vector<T> &a, Word mod = Mod) {
	if constexpr (Mod != 0) mod = Mod;
	std::vector<Word> result(a.size());
	for (std::size_t i = 0; i < a.size(); ++i) result[i] = ntt_mod_detail::residue<T>(a[i], mod);
	return result;
}

template <Word Mod = 0>
std::vector<Word> naive(const std::vector<Word> &small, const std::vector<Word> &large, Word mod = Mod) {
	if constexpr (Mod != 0) mod = Mod;
	std::vector<Word> result(small.size() + large.size() - 1);
	for (std::size_t i = 0; i < small.size(); ++i)
		for (std::size_t j = 0; j < large.size(); ++j)
			result[i + j] = (result[i + j] + std::uint64_t(small[i]) * large[j]) % mod;
	return result;
}

template <Word Mod>
inline constexpr std::size_t ntt_limit = std::size_t(1) << std::countr_zero(Mod - 1);

template <class Backend, Word mod, Word root, class T>
std::vector<Word> multiply_as(const std::vector<T> &a, const std::vector<T> &b, Word factor = 1, Word *workspace = nullptr) {
	const auto &small = a.size() <= b.size() ? a : b;
	const auto &large = a.size() <= b.size() ? b : a;
	const bool square = &a == &b;
	if (small.size() <= ntt_mod_detail::naive_limit) {
		auto x = normalize<mod>(small), y = square ? std::vector<Word>{} : normalize<mod>(large);
		auto result = naive<mod>(x, square ? x : y);
		if (factor != 1) for (auto &v : result) v = std::uint64_t(v) * factor % mod;
		return result;
	}
	const auto [length, n, block, blocked] = ntt_mod_detail::ConvolutionShape(small.size(), large.size());
	(void)workspace;
	if constexpr (Backend::accelerated && mod < (Word(1) << 30))
		if (Backend::enabled(n)) return Backend::template multiply<mod, root>(a, b, factor, workspace);
	std::vector<Word> x(n), y(square ? 0 : n);
	for (std::size_t i = 0; i < small.size(); ++i) x[i] = ntt_mod_detail::residue<T>(small[i], mod);
	bool vectorized = false;
#if defined(__x86_64__) || defined(__i386__)
	vectorized = __builtin_cpu_supports("avx2");
#endif
	ntt_mod_detail::Plan<mod, root> plan(n, vectorized);
	ntt_mod_detail::forward(x, plan, vectorized);
	Word scale = (std::uint64_t(1) << 32) % mod * (mod - (mod - 1) / n) % mod * factor % mod;
	std::vector<Word> result(blocked ? length : 0);
	auto &work = square ? x : y;
	for (std::size_t start = 0; start < large.size(); start += block) {
		std::size_t size = std::min(block, large.size() - start);
		if (!square) {
			for (std::size_t i = 0; i < size; ++i) y[i] = ntt_mod_detail::residue<T>(large[start + i], mod);
			std::fill(y.begin() + size, y.end(), 0);
			ntt_mod_detail::forward(y, plan, vectorized);
		}
		ntt_mod_detail::pointwise<mod>(work, x, vectorized);
		ntt_mod_detail::backward(work, plan, vectorized);
		std::reverse(work.begin() + 1, work.end());
		ntt_mod_detail::scale<mod>(work, scale, vectorized);
		if (!blocked) {
			work.resize(length);
			return std::move(work);
		}
		for (std::size_t i = 0; i < size + small.size() - 1; ++i) {
			Word sum = result[start + i] + work[i];
			result[start + i] = sum < mod ? sum : sum - mod;
		}
	}
	return result;
}
inline constexpr Word p = 754974721, q = 1224736769, r = 2013265921;
inline constexpr __uint128_t modulus = __uint128_t(p) * q * r;
template <class Backend, Word P = p, Word PR = 11, Word Q = q, Word QR = 3, Word R = r, Word RR = 31, class T>
auto multiply_three(const std::vector<T> &a, const std::vector<T> &b, std::array<Word, 3> factor = {1, 1, 1}) {
	auto storage = Backend::template workspace<P, Q, R>(a.size(), b.size());
	return std::array{multiply_as<Backend, P, PR>(a, b, factor[0], storage.get()),
		multiply_as<Backend, Q, QR>(a, b, factor[1], storage.get()),
		multiply_as<Backend, R, RR>(a, b, factor[2], storage.get())};
}

template <Word P, Word Q>
inline std::uint64_t reconstruct_pair(Word a, Word b) {
	static_assert(P < Q && Q < (Word(1) << 31));
	constexpr Word inverse = ntt_mod_detail::power<Q>(P, Q - 2);
	std::uint64_t digit = std::uint64_t(b + Q - a) * inverse % Q;
	return a + std::uint64_t(P) * digit;
}

struct Reconstruction { std::uint64_t low; Word high; };
template <Word P = p, Word Q = q, Word R = r>
inline Reconstruction reconstruct(Word a, Word b, Word c) {
	constexpr Word inverse_pq = ntt_mod_detail::power<R>(std::uint64_t(P) * Q % R, R - 2);
	std::uint64_t low = reconstruct_pair<P, Q>(a, b);
	std::uint64_t y = std::uint64_t(c + R - low % R) * inverse_pq % R;
	return {low, Word(y)};
}
inline __uint128_t restore(Word a, Word b, Word c) {
	auto [low, high] = reconstruct(a, b, c);
	return low + __uint128_t(p) * q * high;
}
#if defined(__x86_64__) || defined(__i386__)
template <Word P, Word Q, Word R>
__attribute__((target("avx2")))
void combine(Word *a, const Word *b, const Word *c, std::size_t n) {
	static_assert(P > 256 && Q > 256 && R > 256 && P + std::uint64_t(Q) + R < (std::uint64_t(1) << 32));
	constexpr Word mod = 1000000007;
	constexpr auto form = [](std::uint64_t x) { return Word(x % mod * ((std::uint64_t(1) << 32) % mod) % mod); };
	constexpr Word px = form(std::uint64_t(Q) * R), py = form(std::uint64_t(P) * R), pz = form(std::uint64_t(P) * Q);
	constexpr Word wrap = form(mod - std::uint64_t(P) * Q % mod * R % mod);
	const auto p = _mm256_set1_epi32(mod), inverse = _mm256_set1_epi32(ntt_mod_detail::negative_inverse<mod>);
	auto restore = [&](__m256i x, __m256i y, __m256i z) __attribute__((target("avx2"), always_inline)) {
		auto reduce = [&](__m256i a, __m256i b, __m256i c) __attribute__((target("avx2"), always_inline)) {
			auto dot = [=](Word x, Word y, Word z) __attribute__((target("avx2"), always_inline)) {
				auto ab = _mm256_add_epi64(_mm256_mul_epu32(a, _mm256_set1_epi32(x)), _mm256_mul_epu32(b, _mm256_set1_epi32(y)));
				return _mm256_add_epi64(ab, _mm256_mul_epu32(c, _mm256_set1_epi32(z)));
			};
			constexpr auto m = std::uint64_t(1) << 40;
			auto t = _mm256_srli_epi64(_mm256_add_epi64(dot(m / P + 1, m / Q + 1, m / R + 1), _mm256_set1_epi64x(m / 2)), 40);
			auto s = dot(px, py, pz);
			s = _mm256_add_epi64(s, _mm256_mul_epu32(t, _mm256_set1_epi32(wrap)));
			return _mm256_add_epi64(s, _mm256_mul_epu32(_mm256_mul_epu32(s, inverse), p));
		};
		auto even = reduce(x, y, z);
		auto odd = reduce(_mm256_srli_epi64(x, 32), _mm256_srli_epi64(y, 32), _mm256_srli_epi64(z, 32));
		x = _mm256_blend_epi32(_mm256_srli_epi64(even, 32), odd, 0xaa);
		return _mm256_min_epu32(x, _mm256_sub_epi32(x, p));
	};
	std::size_t i = 0;
	for (; n - i >= 8; i += 8)
		ntt_mod_detail::store256(a + i, restore(ntt_mod_detail::load256(a + i), ntt_mod_detail::load256(b + i), ntt_mod_detail::load256(c + i)));
	if (i < n) {
		const auto mask = _mm256_cmpgt_epi32(_mm256_set1_epi32(n - i), _mm256_setr_epi32(0, 1, 2, 3, 4, 5, 6, 7));
		auto load = [=](const Word *p) __attribute__((target("avx2"), always_inline)) {
			return _mm256_maskload_epi32(reinterpret_cast<const int *>(p + i), mask);
		};
		_mm256_maskstore_epi32(reinterpret_cast<int *>(a + i), mask, restore(load(a), load(b), load(c)));
	}
}
#endif
template <class Backend, Word P, Word PR, Word Q, Word QR, Word R, Word RR>
std::vector<Word> modular_as(const std::vector<Word> &a, const std::vector<Word> &b, Word mod) {
#if defined(__x86_64__) || defined(__i386__)
	if constexpr (P + std::uint64_t(Q) + R < (std::uint64_t(1) << 32)) {
		if (mod == 1000000007 && __uint128_t(std::min(a.size(), b.size())) * (mod - 1) * (mod - 1) * 4 < __uint128_t(P) * Q * R && __builtin_cpu_supports("avx2")) {
			constexpr std::array factor{ntt_mod_detail::power<P>(std::uint64_t(Q) * R % P, P - 2),
				ntt_mod_detail::power<Q>(std::uint64_t(P) * R % Q, Q - 2), ntt_mod_detail::power<R>(std::uint64_t(P) * Q % R, R - 2)};
			auto [x, y, z] = multiply_three<Backend, P, PR, Q, QR, R, RR>(a, b, factor);
			combine<P, Q, R>(x.data(), y.data(), z.data(), x.size());
			return std::move(x);
		}
	}
#endif
	auto [x, y, z] = multiply_three<Backend, P, PR, Q, QR, R, RR>(a, b);
	std::uint64_t pq_mod = std::uint64_t(P) * Q % mod;
	for (std::size_t i = 0; i < x.size(); ++i) {
		auto [low, high] = reconstruct<P, Q, R>(x[i], y[i], z[i]);
		x[i] = (low % mod + pq_mod * high) % mod;
	}
	return std::move(x);
}

template <class T, class Backend = DefaultBackend>
std::vector<T> convolution_integer(const std::vector<T> &a, const std::vector<T> &b) {
	static_assert(std::numeric_limits<T>::is_integer && sizeof(T) <= 8);
	if (a.empty() || b.empty()) return {};
	assert(a.size() + b.size() - 1 <= std::size_t(1) << 24);
	auto [x, y, z] = multiply_three<Backend>(a, b);
	std::vector<T> result(x.size());
	for (std::size_t i = 0; i < x.size(); ++i) {
		auto value = restore(x[i], y[i], z[i]);
		if constexpr (std::numeric_limits<T>::is_signed) {
			__int128_t v = value > modulus / 2 ? __int128_t(value) - __int128_t(modulus) : __int128_t(value);
			assert(std::numeric_limits<T>::lowest() <= v && v <= std::numeric_limits<T>::max());
			result[i] = T(v);
		} else {
			assert(value <= std::numeric_limits<T>::max());
			result[i] = T(value);
		}
	}
	return result;
}

template <class T, class Backend = DefaultBackend>
std::vector<std::uint32_t> convolution_mod(const std::vector<T> &a, const std::vector<T> &b, std::uint32_t mod) {
	static_assert(std::numeric_limits<T>::is_integer && sizeof(T) <= 8);
	assert(mod > 0);
	if (a.empty() || b.empty()) return {};
	const auto length = a.size() + b.size() - 1;
	assert(length <= std::size_t(1) << 24);
	if (mod == 1) return std::vector<Word>(length);
	constexpr Word P = 167772161, Q = 469762049, R = 754974721;
	if (mod == P) return multiply_as<Backend, P, 3>(a, b);
	if (mod == Q) return multiply_as<Backend, Q, 3>(a, b);
	if (mod == R) return multiply_as<Backend, R, 11>(a, b);
	if (mod == 998244353 && length <= ntt_limit<998244353>) return multiply_as<Backend, 998244353, 3>(a, b);
	if (mod == 924844033 && length <= ntt_limit<924844033>) return multiply_as<Backend, 924844033, 5>(a, b);

	const auto &small = a.size() <= b.size() ? a : b;
	const auto &large = a.size() <= b.size() ? b : a;
	if constexpr (Backend::accelerated)
		if (mod == 1000000007 && &a != &b && Backend::Dense::fits(a.size(), b.size())) return Backend::Dense::run(large, small);
	auto x = normalize(small, mod), y = &a == &b ? std::vector<Word>{} : normalize(large, mod);
	const auto &other = &a == &b ? x : y;
	if (x.size() <= ntt_mod_detail::naive_limit) return naive(x, other, mod);
	if constexpr (std::is_same_v<Backend, PortableBackend>) {
		const Word u = *std::max_element(x.begin(), x.end());
		if (!u) return std::vector<Word>(length);
		const Word v = &a == &b ? u : *std::max_element(other.begin(), other.end());
		if (!v) return std::vector<Word>(length);
		const __uint128_t limit = __uint128_t(x.size()) * u * v;
		if (limit < std::uint64_t(Q) * R) {
			auto result = multiply_as<Backend, R, 11>(x, other);
			if (limit < R) {
				if (limit >= mod) for (auto &w : result) w %= mod;
			} else {
				auto low = multiply_as<Backend, Q, 3>(x, other);
				for (std::size_t i = 0; i < length; ++i)
					result[i] = reconstruct_pair<Q, R>(low[i], result[i]) % mod;
			}
			return result;
		}
	}
	const __uint128_t bound = __uint128_t(x.size()) * (mod - 1) * (mod - 1);
	if constexpr (Backend::specialized)
		if (Backend::fits(bound)) return Backend::convolution(x, other, mod, bound);
	if (bound < __uint128_t(P) * Q * R)
		return modular_as<Backend, P, 3, Q, 3, R, 11>(x, other, mod);
	return modular_as<Backend, p, 11, q, 3, r, 31>(x, other, mod);
}

}

using convolution_mod_detail::convolution_integer;
using convolution_mod_detail::convolution_mod;


#line 1 "components/ntt_mod.hpp"



#line 5 "components/ntt_mod.hpp"

namespace ntt_mod_detail {
inline void bit_reverse(std::vector<std::uint32_t> &a) {
	for (std::size_t i = 1, j = 0; i < a.size(); ++i) {
		std::size_t bit = a.size() >> 1;
		for (; j & bit; bit >>= 1) j ^= bit;
		j ^= bit;
		if (i < j) std::swap(a[i], a[j]);
	}
}

template <std::uint32_t mod, std::uint32_t root>
void transform(std::vector<std::uint32_t> &a, bool inverse, bool vectorized) {
	Plan<mod, root> plan(a.size(), vectorized);
	if (inverse) {
		bit_reverse(a);
		backward(a, plan, vectorized);
		std::reverse(a.begin() + 1, a.end());
		scale<mod>(a, mod - (mod - 1) / a.size(), vectorized);
	} else {
		forward(a, plan, vectorized);
		if constexpr (mod < (std::uint32_t(1) << 30)) for (auto &x : a) if (x >= mod) x -= mod;
		bit_reverse(a);
	}
}

}

template <std::uint32_t mod, std::uint32_t root>
void ntt_mod(std::vector<std::uint32_t> &a, bool inverse = false) {
	bool vectorized = false;
#if defined(__x86_64__) || defined(__i386__)
	vectorized = __builtin_cpu_supports("avx2");
#endif
	ntt_mod_detail::transform<mod, root>(a, inverse, vectorized);
}


#line 1 "components/convolution_mod_crt.hpp"



#line 1 "components/ntt_mod_lazy.hpp"



#line 1 "components/ntt_mod_blocked.hpp"


#line 1 "components/fps_workspace.hpp"



#line 7 "components/fps_workspace.hpp"
#include <memory>
#include <new>
#if defined(__linux__)
#include <sys/mman.h>
#endif

namespace fps_detail {

struct FpsWordsDelete {
	void *region = nullptr;
	std::size_t bytes = 0;
	void operator()(unsigned int *p) const {
#if defined(__linux__)
		if (region) {
			munmap(region, bytes);
			return;
		}
#endif
		::operator delete[](p, std::align_val_t(64));
	}
};

using FpsWords = std::unique_ptr<unsigned int[], FpsWordsDelete>;

inline FpsWords allocate_fps_words(std::size_t count) {
#if defined(__linux__) && defined(MADV_HUGEPAGE)
	constexpr std::size_t page = 1 << 21;
	if (count >= page / sizeof(unsigned int) &&
		count <= (std::numeric_limits<std::size_t>::max() - 2 * page) / sizeof(unsigned int)) {
		const std::size_t bytes = (count * sizeof(unsigned int) + page - 1) / page * page;
		void *region = mmap(nullptr, bytes + page, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
		if (region != MAP_FAILED) {
			const auto address = (reinterpret_cast<std::uintptr_t>(region) + page - 1) & ~(page - 1);
			auto *p = ::new (reinterpret_cast<void *>(address)) unsigned int[count];
			madvise(p, bytes, MADV_HUGEPAGE);
			return FpsWords(p, FpsWordsDelete{region, bytes + page});
		}
	}
#endif
	return FpsWords(new (std::align_val_t(64)) unsigned int[count]);
}

}


#line 5 "components/ntt_mod_blocked.hpp"
#if defined(__linux__) && defined(__x86_64__) && defined(__GNUC__) && !defined(__clang__)
#pragma GCC push_options
#pragma GCC optimize("O3")
_Pragma("GCC target(\"avx2\")")
namespace ntt_mod_detail {
template <std::uint32_t P, std::uint32_t Root>
class Blocked {
	using Word = std::uint32_t;
	using Vec = __m256i;
	static_assert(P < (Word(1) << 30));
	static constexpr Word neg_inverse = negative_inverse<P>;
	static constexpr Word radix = (std::uint64_t(1) << 32) % P;
	static constexpr Word quotient(Word x) { return (std::uint64_t(x) << 32) / P; }
	static constexpr Word product(Word x, Word y) { return std::uint64_t(x) * y % P; }
	static Vec broadcast(Word x) { return _mm256_set1_epi32(x); }
	static Vec add(Vec x, Vec y) { return _mm256_add_epi32(x, y); }
	static Vec diff(Vec x, Vec y) { return _mm256_sub_epi32(add(x, broadcast(2 * P)), y); }
	static Vec reduce(Vec x, Word bound) { return _mm256_min_epu32(x, _mm256_sub_epi32(x, broadcast(bound))); }
	static Vec low(Vec x) { return reduce(x, 2 * P); }
	static Vec canonical(Vec x) { return reduce(low(x), P); }
	static Vec load(const Word *p) { return _mm256_load_si256(reinterpret_cast<const Vec*>(p)); }
	static void store(Word *p, Vec x) { _mm256_store_si256(reinterpret_cast<Vec*>(p), x); }
	struct Factor {
		Vec w, q;
		explicit Factor(Word x) : w(broadcast(x)), q(broadcast(quotient(x))) {}
		Factor(Word x, Word y) : w(broadcast(x)), q(broadcast(y)) {}
	};
	static Vec times(Vec x, const Factor &f) {
		auto even = _mm256_mul_epu32(x, f.q);
		auto odd = _mm256_mul_epu32(_mm256_srli_epi64(x, 32), f.q);
		auto q = _mm256_blend_epi32(_mm256_srli_epi64(even, 32), odd, 0xaa);
		return _mm256_sub_epi32(_mm256_mullo_epi32(x, f.w), _mm256_mullo_epi32(q, broadcast(P)));
	}
	static Vec montgomery(Vec even, Vec odd) {
		const Vec ni = broadcast(neg_inverse), p = broadcast(P);
		even = _mm256_add_epi64(even, _mm256_mul_epu32(_mm256_mul_epu32(even, ni), p));
		odd = _mm256_add_epi64(odd, _mm256_mul_epu32(_mm256_mul_epu32(odd, ni), p));
		return _mm256_blend_epi32(_mm256_srli_epi64(even, 32), odd, 0xaa);
	}
	static std::size_t slot(std::size_t k) { return (k >> 3 << 4) | (k & 7); }
	static Factor entry(const Word *r, std::size_t k) { return Factor(r[slot(k)], r[slot(k) + 8]); }
	static void build_table(Word *r, std::size_t count, bool inverse) {
		r[0] = 1; r[8] = quotient(1);
		for (std::size_t h = 1; h < count; h *= 2) {
			Word root = power<P>(Root, (P - 1) / (4 * h));
			if (inverse) root = power<P>(root, P - 2);
			if (h < 8) for (std::size_t j = 0; j < h; ++j) {
				Word x = product(r[slot(j)], root);
				r[slot(h + j)] = x; r[slot(h + j) + 8] = quotient(x);
			} else {
				const Factor by(root), to_radix(radix);
				for (std::size_t j = 0; j < h; j += 8) {
					const Vec x = reduce(times(load(r + slot(j)), by), P);
					const Vec xr = reduce(times(x, to_radix), P);
					store(r + slot(h + j), x);
					store(r + slot(h + j) + 8, _mm256_mullo_epi32(xr, broadcast(neg_inverse)));
				}
			}
		}
	}
	template <bool inverse, bool identity, class Ops>
	static void stage(typename Ops::Vec *a, std::size_t h, const Word *r, std::size_t k) {
		const auto x = Ops::entry(r, k), y = Ops::entry(r, 2 * k), z = Ops::entry(r, 2 * k + 1);
		for (std::size_t j = 0; j < h; ++j) {
			const auto f0 = a[j], f1 = a[j + h], f2 = a[j + 2 * h], f3 = a[j + 3 * h];
			if constexpr (inverse) {
				const auto ab = Ops::low(Ops::add(f0, f1)), cd = Ops::low(Ops::add(f2, f3));
				const auto amb = identity ? Ops::low(Ops::diff(f0, f1)) : Ops::times(Ops::diff(f0, f1), y);
				const auto cmd = Ops::times(Ops::diff(f2, f3), z);
				a[j] = Ops::low(Ops::add(ab, cd));
				a[j + h] = Ops::low(Ops::add(amb, cmd));
				a[j + 2 * h] = identity ? Ops::low(Ops::diff(ab, cd)) : Ops::times(Ops::diff(ab, cd), x);
				a[j + 3 * h] = identity ? Ops::low(Ops::diff(amb, cmd)) : Ops::times(Ops::diff(amb, cmd), x);
			} else {
				const auto f0l = Ops::low(f0), f1l = Ops::low(f1);
				const auto xc = identity ? Ops::low(f2) : Ops::times(f2, x), xd = identity ? Ops::low(f3) : Ops::times(f3, x);
				const auto ac = Ops::low(Ops::add(f0l, xc)), amc = Ops::low(Ops::diff(f0l, xc));
				const auto bd = identity ? Ops::low(Ops::add(f1l, xd)) : Ops::times(Ops::add(f1l, xd), y);
				const auto bmd = Ops::times(Ops::diff(f1l, xd), z);
				a[j] = Ops::add(ac, bd);
				a[j + h] = Ops::diff(ac, bd);
				a[j + 2 * h] = Ops::add(amc, bmd);
				a[j + 3 * h] = Ops::diff(amc, bmd);
			}
		}
	}
	template <bool inverse, class Ops = Blocked>
	static void stage(typename Ops::Vec *a, std::size_t h, const Word *r, std::size_t k) {
		if (k) stage<inverse, false, Ops>(a, h, r, k);
		else stage<inverse, true, Ops>(a, h, r, k);
	}
	static void forward_h1(Vec (&f)[4], const Word *r, std::size_t g) {
		const Factor x = entry(r, g), y = entry(r, 2 * g), z = entry(r, 2 * g + 1);
		const Vec a = low(f[0]), b = low(f[1]), c = times(f[2], x), d = times(f[3], x);
		const Vec ac = low(add(a, c)), amc = low(diff(a, c));
		const Vec bd = times(add(b, d), y), bmd = times(diff(b, d), z);
		f[0] = add(ac, bd); f[1] = diff(ac, bd); f[2] = add(amc, bmd); f[3] = diff(amc, bmd);
	}
	static void inverse_h1(Vec (&f)[4], const Word *r, std::size_t g) {
		const Factor x = entry(r, g), y = entry(r, 2 * g), z = entry(r, 2 * g + 1);
		const Vec ab = low(add(f[0], f[1])), cd = low(add(f[2], f[3]));
		const Vec amb = times(diff(f[0], f[1]), y), cmd = times(diff(f[2], f[3]), z);
		f[0] = low(add(ab, cd)); f[1] = low(add(amb, cmd));
		f[2] = times(diff(ab, cd), x); f[3] = times(diff(amb, cmd), x);
	}
	struct alignas(32) Window { Word word[24]; };
	static void prepare(Word *a, std::size_t g, const Word *r, Window (&w)[4], bool transformed) {
		Vec f[4] = {load(a), load(a + 8), load(a + 16), load(a + 24)};
		if (!transformed) forward_h1(f, r, g);
		const Factor y = entry(r, 2 * g), z = entry(r, 2 * g + 1);
		for (int t = 0; t < 4; ++t) {
			f[t] = canonical(f[t]);
			w[t].word[16] = 0;
			store(w[t].word + 8, f[t]);
			const Vec wa = times(f[t], t < 2 ? y : z);
			store(w[t].word, reduce(t % 2 ? _mm256_sub_epi32(broadcast(2 * P), wa) : wa, P));
		}
	}
	template <bool lazy = false>
	static Vec leaf_product(const Window &w, const Word *b) {
		Vec even = _mm256_setzero_si256(), odd = even;
#pragma GCC unroll 8
		for (int i = 0; i < 8; ++i) {
			const Vec bi = broadcast(b[i]);
			const Vec lo = _mm256_loadu_si256(reinterpret_cast<const Vec*>(w.word + 8 - i));
			const Vec hi = _mm256_loadu_si256(reinterpret_cast<const Vec*>(w.word + 9 - i));
			even = _mm256_add_epi64(even, _mm256_mul_epu32(lo, bi));
			odd = _mm256_add_epi64(odd, _mm256_mul_epu32(hi, bi));
		}
		const Vec result = montgomery(even, odd);
		return lazy ? result : low(result);
	}
	template <bool multiplying, bool transformed = false>
	void bottom(Word *a, const Word *b, std::size_t count, std::size_t first) const {
		if constexpr (multiplying) {
			Window w[2][4];
			prepare(a, first, roots_, w[0], transformed);
			for (std::size_t j = 0; j < count; ++j, a += 32, b += 32) {
				if (j + 1 < count) prepare(a + 32, first + j + 1, roots_, w[(j + 1) & 1], transformed);
				Vec f[4];
				for (int t = 0; t < 4; ++t) f[t] = leaf_product(w[j & 1][t], b + 8 * t);
				inverse_h1(f, inverse_, first + j);
				for (int t = 0; t < 4; ++t) store(a + 8 * t, f[t]);
			}
		} else for (std::size_t j = 0; j < count; ++j, a += 32) {
			Vec f[4] = {load(a), load(a + 8), load(a + 16), load(a + 24)};
			forward_h1(f, roots_, first + j);
			for (int t = 0; t < 4; ++t) store(a + 8 * t, canonical(f[t]));
		}
	}
	template <bool multiplying, bool transformed = false, class Ops = Blocked>
	void visit(Word *a, const Word *b, std::size_t nv, std::size_t k) const {
		using Lane = typename Ops::Vec;
		constexpr auto width = sizeof(Lane) / sizeof(Vec);
		if (nv > 256) {
			const std::size_t h = nv / 4;
			if constexpr (!transformed) stage<false, Ops>(reinterpret_cast<Lane *>(a), h / width, roots_, k);
			for (std::size_t t = 0; t < 4; ++t)
				visit<multiplying, transformed, Ops>(a + 8 * t * h, multiplying ? b + 8 * t * h : b, h, 4 * k + t);
			if constexpr (multiplying) stage<true, Ops>(reinterpret_cast<Lane *>(a), h / width, inverse_, k);
			return;
		}
		if constexpr (!transformed)
			for (std::size_t h = nv / 4; h >= 4; h /= 4)
				for (std::size_t j = 0, g = k * (nv / (4 * h)); j < nv; j += 4 * h, ++g)
					stage<false, Ops>(reinterpret_cast<Lane *>(a + 8 * j), h / width, roots_, g);
		bottom<multiplying, transformed>(a, b, nv / 4, k * (nv / 4));
		if constexpr (multiplying)
			for (std::size_t h = 4; h < nv; h *= 4)
				for (std::size_t j = 0, g = k * (nv / (4 * h)); j < nv; j += 4 * h, ++g)
					stage<true, Ops>(reinterpret_cast<Lane *>(a + 8 * j), h / width, inverse_, g);
	}
	template <bool multiplying, bool transformed = false>
	void run(Word *a, const Word *b, Word factor) const {
		const std::size_t nv = n_ / 8;
		auto *v = reinterpret_cast<Vec*>(a);
		if (std::countr_zero(nv) % 2 == 0) {
			const std::size_t h = nv / 4;
			if constexpr (!transformed) stage<false>(v, h, roots_, 0);
			for (std::size_t t = 0; t < 4; ++t) visit<multiplying, transformed>(a + 8 * t * h, multiplying ? b + 8 * t * h : b, h, t);
			if constexpr (multiplying) {
				const Factor z = entry(inverse_, 1), s(factor);
				for (std::size_t j = 0; j < h; ++j) {
					const Vec p0 = v[j], p1 = v[j + h], p2 = v[j + 2 * h], p3 = v[j + 3 * h];
					const Vec ab = low(add(p0, p1)), cd = low(add(p2, p3));
					const Vec amb = low(diff(p0, p1)), cmd = times(diff(p2, p3), z);
					v[j] = reduce(times(add(ab, cd), s), P); v[j + h] = reduce(times(add(amb, cmd), s), P);
					v[j + 2 * h] = reduce(times(diff(ab, cd), s), P); v[j + 3 * h] = reduce(times(diff(amb, cmd), s), P);
				}
			}
		} else {
			const std::size_t h = nv / 2;
			if constexpr (!transformed) for (std::size_t j = 0; j < h; ++j) {
				const Vec x = v[j], y = v[j + h];
				v[j] = add(x, y); v[j + h] = diff(x, y);
			}
			visit<multiplying, transformed>(a, b, h, 0); visit<multiplying, transformed>(a + 8 * h, multiplying ? b + 8 * h : b, h, 1);
			if constexpr (multiplying) {
				const Factor s(factor);
				for (std::size_t j = 0; j < h; ++j) {
					const Vec x = v[j], y = v[j + h];
					v[j] = reduce(times(add(x, y), s), P); v[j + h] = reduce(times(diff(x, y), s), P);
				}
			}
		}
	}
	std::size_t n_;
	fps_detail::FpsWords table_;
	Word *roots_, *inverse_;
	struct Lazy;
public:
	void multiply_lazy(const Word *left, const Word *right, Word *out, Word *work, Word factor, bool full) const {
		Lazy{roots_, inverse_}.run(left, right, out, work, n_, factor, full);
	}
	static constexpr std::size_t table_words(std::size_t n) { return n / 4 + 64; }
	explicit Blocked(std::size_t n, Word *workspace = nullptr) : n_(n), table_(workspace ? fps_detail::FpsWords{} : fps_detail::allocate_fps_words(table_words(n))), roots_(workspace ? workspace : table_.get()), inverse_(roots_ + n / 8 + 32) {
		assert(std::has_single_bit(n) && n >= 64 && (P - 1) % (n / 8) == 0);
		build_table(roots_, n / 16, false); build_table(inverse_, n / 16, true);
	}
	void forward(Word *a) const { run<false>(a, nullptr, 0); }
	void square(Word *a, Word factor = 1) const {
		Word scale = product(product(power<P>(n_ / 8, P - 2), radix), factor);
		run<true, true>(a, a, scale);
	}
	void multiply(Word *a, const Word *b, Word factor = 1) const {
		Word scale = product(product(power<P>(n_ / 8, P - 2), radix), factor);
		run<true>(a, b, scale);
	}
};
inline constexpr std::size_t blocked_workspace_words(std::size_t n) { return 2 * n + n / 4 + 96; }
template <std::uint32_t P, std::uint32_t Root, class T>
std::vector<std::uint32_t> multiply_blocked(const std::vector<T> &a, const std::vector<T> &b, std::uint32_t factor, std::uint32_t *workspace = nullptr) {
	using Word = std::uint32_t;
	const auto &small = a.size() <= b.size() ? a : b;
	const auto &large = a.size() <= b.size() ? b : a;
	const bool square = &a == &b;
	const auto [length, n, block, blocked] = ConvolutionShape(small.size(), large.size());
	auto own = workspace ? fps_detail::FpsWords{} : fps_detail::allocate_fps_words(blocked_workspace_words(n));
	Word *x = workspace ? workspace : own.get(), *y = x + n + 16;
	Blocked<P, Root> plan(n, y + n + 16);
	for (std::size_t i = 0; i < small.size(); ++i) y[i] = residue<T>(small[i], P);
	std::fill(y + small.size(), y + n, 0);
	plan.forward(y);
	if (square) {
		plan.square(y, factor);
		return std::vector<Word>(y, y + length);
	}
	std::vector<Word> result(blocked ? length : 0);
	for (std::size_t start = 0; start < large.size(); start += block) {
		const std::size_t size = std::min(block, large.size() - start);
		for (std::size_t i = 0; i < size; ++i) x[i] = residue<T>(large[start + i], P);
		std::fill(x + size, x + n, 0);
		plan.multiply(x, y, factor);
		if (!blocked) return std::vector<Word>(x, x + length);
		for (std::size_t i = 0; i < size + small.size() - 1; ++i) {
			Word sum = result[start + i] + x[i];
			result[start + i] = sum < P ? sum : sum - P;
		}
	}
	return result;
}

}
#pragma GCC pop_options
#endif

#line 5 "components/ntt_mod_lazy.hpp"

#if defined(__linux__) && defined(__x86_64__) && defined(__GNUC__) && !defined(__clang__)
#pragma GCC push_options
#pragma GCC optimize("O3")
_Pragma("GCC target(\"avx2\")")
namespace ntt_mod_detail {

template <std::uint32_t P, std::uint32_t Root>
struct Blocked<P, Root>::Lazy {
	static_assert(127000000 <= P && P < (1u << 27));
	static_assert((P - 1) % (1u << 17) == 0);
	static_assert((1ull << 27) + 31 * ((1ull << 27) - P) <= 3ull * P);
	static_assert(8ull * 9 * P < 3ull << 32);

	const Word *roots, *inverse;

	static Vec squeeze(Vec x) {
		return _mm256_sub_epi32(x, _mm256_mullo_epi32(_mm256_srli_epi32(x, 27), broadcast(P)));
	}
	static Vec sub4(Vec x, Vec y) { return _mm256_sub_epi32(add(x, broadcast(4 * P)), y); }
	static Vec sub8(Vec x, Vec y) { return _mm256_sub_epi32(add(x, broadcast(8 * P)), y); }

	template <bool shrink>
	static void forward(Vec *a, std::size_t h, const Factor &x, const Factor &y, const Factor &z) {
		for (std::size_t i = 0; i < h; ++i) {
			const Vec u = shrink ? reduce(a[i], 16 * P) : a[i], v = a[i + h];
			const Vec c = times(a[i + 2 * h], x), d = times(a[i + 3 * h], x);
			const Vec s = add(u, c), t = diff(u, c), r = times(add(v, d), y), q = times(diff(v, d), z);
			a[i] = add(s, r); a[i + h] = diff(s, r);
			a[i + 2 * h] = add(t, q); a[i + 3 * h] = diff(t, q);
		}
	}
	template <std::size_t H>
	void pair(Vec *a, Vec *b, std::size_t k, std::size_t h = H) const {
		const Factor x = entry(roots, k), y = entry(roots, 2 * k), z = entry(roots, 2 * k + 1);
		forward<H == 64>(a, h, x, y, z);
		forward<H == 64>(b, h, x, y, z);
	}
	void backward(Vec *a, std::size_t h, std::size_t k) const {
		const Factor x = entry(inverse, k), y = entry(inverse, 2 * k), z = entry(inverse, 2 * k + 1);
		for (std::size_t i = 0; i < h; ++i) {
			const Vec s = add(a[i], a[i + h]), t = add(a[i + 2 * h], a[i + 3 * h]);
			const Vec r = times(sub4(a[i], a[i + h]), y), q = times(sub4(a[i + 2 * h], a[i + 3 * h]), z);
			a[i] = reduce(reduce(add(s, t), 8 * P), 4 * P); a[i + h] = add(r, q);
			a[i + 2 * h] = times(sub8(s, t), x); a[i + 3 * h] = times(diff(r, q), x);
		}
	}
	struct Batch {
		Window w[4];
		alignas(32) Word b[32];
	};
	[[gnu::always_inline]] void prepare(Batch &buf, const Vec *a, const Vec *b, std::size_t k) const {
		Vec f[4] = {a[0], a[1], a[2], a[3]}, g[4] = {b[0], b[1], b[2], b[3]};
		pair<1>(f, g, k);
#pragma GCC unroll 4
		for (int t = 0; t < 4; ++t) {
			const Vec l = squeeze(f[t]), r = squeeze(g[t]);
			const Vec w = times(l, entry(roots, 2 * k + t / 2));
			buf.w[t].word[16] = 0;
			store(buf.w[t].word, t % 2 ? _mm256_sub_epi32(broadcast(2 * P), w) : w);
			store(buf.w[t].word + 8, l);
			store(buf.b + 8 * t, r);
		}
	}
	[[gnu::noinline]] void bottom(Vec *a, Vec *b, std::size_t n, std::size_t k) const {
		Batch buf[2];
		prepare(buf[0], a, b, k);
		for (std::size_t i = 0; i < n; i += 4, ++k) {
			const auto j = i / 4 % 2;
			if (i + 4 < n) prepare(buf[j ^ 1], a + i + 4, b + i + 4, k + 1);
			Vec v[4];
#pragma GCC unroll 4
			for (int t = 0; t < 4; ++t) v[t] = leaf_product<true>(buf[j].w[t], buf[j].b + 8 * t);
			backward(v, 1, k);
			for (int t = 0; t < 4; ++t) a[i + t] = v[t];
		}
	}
	template <std::size_t H>
	void tile(Vec *a, Vec *b, std::size_t k) const {
		for (std::size_t j = 0, g = k * (64 / H); j < 256; j += 4 * H, ++g) pair<H>(a + j, b + j, g);
		if constexpr (H > 4) tile<H / 4>(a, b, k);
		else bottom(a, b, 256, k * 64);
		for (std::size_t j = 0, g = k * (64 / H); j < 256; j += 4 * H, ++g) backward(a + j, H, g);
	}
	void visit(Vec *a, Vec *b, std::size_t n, std::size_t k) const {
		if (n == 256) return tile<64>(a, b, k);
		const std::size_t h = n / 4;
		pair<0>(a, b, k, h);
		for (std::size_t i = 0; i < 4; ++i) visit(a + i * h, b + i * h, h, 4 * k + i);
		backward(a, h, k);
	}
	template <bool negative>
	void top(const Word *src, Vec *a, std::size_t h) const {
		const Factor x = entry(roots, negative), y = entry(roots, 2 * negative), z = entry(roots, 2 * negative + 1);
		for (std::size_t j = 0; j < h; ++j) {
			const Vec f0 = reduce(load(src + 8 * j), 4 * P), f1 = reduce(load(src + 8 * (j + h)), 4 * P);
			const Vec f2 = reduce(load(src + 8 * (j + 2 * h)), 4 * P), f3 = reduce(load(src + 8 * (j + 3 * h)), 4 * P);
			const Vec c = negative ? times(f2, x) : f2, d = negative ? times(f3, x) : f3;
			const Vec s = add(f0, c), t = sub4(f0, c);
			const Vec r = negative ? times(add(f1, d), y) : add(f1, d), q = times(sub4(f1, d), z);
			a[j] = add(s, r); a[j + h] = negative ? diff(s, r) : sub8(s, r);
			a[j + 2 * h] = add(t, q); a[j + 3 * h] = diff(t, q);
		}
	}
	void split(const Word *src, Vec *a, std::size_t h) const {
		top<true>(src, a + 4 * h, h);
		top<false>(src, a, h);
	}
	void split_full(const Word *src, Vec *a, std::size_t h) const {
		for (std::size_t j = 0; j < 4 * h; ++j) {
			const Vec x = load(src + 8 * j), y = load(src + 8 * (j + 4 * h));
			a[j] = reduce(add(x, y), 8 * P);
			a[j + 4 * h] = reduce(sub8(x, y), 8 * P);
		}
		for (int k = 0; k < 2; ++k)
			forward<false>(a + k * 4 * h, h, entry(roots, k), entry(roots, 2 * k), entry(roots, 2 * k + 1));
	}
	void merge(Vec *a, std::size_t h, const Factor &scale) const {
		const Factor z = entry(inverse, 1);
		for (std::size_t j = 0; j < h; ++j) {
			Vec v[8];
			for (int i = 0; i < 8; ++i) v[i] = a[j + h * i];
			const Vec r = add(v[0], v[1]), q = add(v[2], v[3]), s = sub4(v[0], v[1]), t = times(sub4(v[2], v[3]), z);
			v[0] = add(r, q); v[1] = add(s, t); v[2] = sub8(r, q); v[3] = diff(s, t);
			backward(v + 4, 1, 1);
			for (int i = 0; i < 4; ++i) {
				a[j + h * i] = reduce(times(add(v[i], v[i + 4]), scale), P);
				a[j + h * (i + 4)] = reduce(times(sub4(v[i], v[i + 4]), scale), P);
			}
		}
	}
	void run(const Word *left, const Word *right, Word *out, Word *work, std::size_t n, Word factor, bool full) const {
		assert(std::has_single_bit(n) && n >= (1 << 14) && n <= (1 << 20));
		const Factor scale(product(product(power<P>(n / 8, P - 2), radix), factor));
		auto *a = reinterpret_cast<Vec *>(out), *b = reinterpret_cast<Vec *>(work);
		if (std::countr_zero(n) % 2 == 0) {
			const std::size_t h = n / 64;
			split(right, b, h);
			if (full) split_full(left, a, h); else split(left, a, h);
			for (std::size_t i = 0; i < 8; ++i) visit(a + i * h, b + i * h, h, i);
			merge(a, h, scale);
		} else {
			std::copy_n(right, n / 2, work);
			std::fill_n(work + n / 2, n / 2, 0);
			if (out != left) std::copy_n(left, full ? n : n / 2, out);
			if (!full) std::fill_n(out + n / 2, n / 2, 0);
			visit(a, b, n / 8, 0);
			for (std::size_t i = 0; i < n / 8; ++i) a[i] = reduce(times(a[i], scale), P);
		}
	}
};

}
#pragma GCC pop_options
#endif

#line 6 "components/convolution_mod_crt.hpp"

#if defined(__linux__) && defined(__x86_64__) && defined(__GNUC__) && !defined(__clang__)
namespace convolution_mod_detail {

template <class Hybrid> class DenseProduct {
	static constexpr Word P = 132120577, Q = 130809857, R = 127795201;
	static constexpr std::size_t limit = 1 << 20;
	static constexpr Word mod = 1000000007;
	static_assert(__uint128_t(limit / 2) * (mod - 1) * (mod - 1) * 4 < __uint128_t(P) * Q * R);
	static_assert(mod <= 8 * std::min({P, Q, R}));

	std::size_t n, m, length;
	bool blocked;
	std::size_t stride, extra;
	fps_detail::FpsWords storage;

	static bool constant(const Word *a, std::size_t size) {
		return std::all_of(a + 1, a + size, [x = a[0]](Word y) { return x == y; });
	}
	void constant_product(Word *out, Word x) const {
		const auto size = n + m - 1;
		for (std::size_t i = 0; i < m; ++i) out[i] = out[size - i - 1] = std::uint64_t(i + 1) * x % mod;
		std::fill(out + m, out + n, out[m - 1]);
	}
	template <Word A, Word Root, Word B, Word C>
	[[gnu::target("avx2")]] void product(Word *out, Word *work, Word *table) {
		constexpr Word factor = ntt_mod_detail::power<A>(std::uint64_t(B) * C % A, A - 2);
		ntt_mod_detail::Blocked<A, Root>(length, table)
			.multiply_lazy(large(), small(), out, work, factor, extra != 0);
	}
	static bool mixed(std::size_t n, std::size_t len) {
		if constexpr (!std::is_void_v<Hybrid>) return n <= len / 2 && Hybrid::enabled(len / 2);
		return false;
	}
	static bool use_blocks(std::size_t n, std::size_t m) {
		if constexpr (!std::is_void_v<Hybrid>) return Hybrid::blocked(n, m);
		return false;
	}

	std::size_t small_offset() const { return blocked ? (n + m + 15) / 16 * 16 : length / 2 + extra; }
	std::size_t words() const {
		if (blocked) return small_offset() + m;
		if (mixed(n, length)) return 5 * stride;
		return 4 * stride + extra + ntt_mod_detail::Blocked<P, 5>::table_words(length);
	}

	void pad() {
		std::fill(large() + n, small(), 0);
		std::fill(small() + m, small() + length / 2, 0);
	}

	template <class Read> [[gnu::target("avx2")]] const Word *multiply_impl(Read &&refill) {
		auto *x = storage.get();
		if (constant(large(), n) && constant(small(), m)) {
			constant_product(x, std::uint64_t(large()[0]) * small()[0] % mod);
			return x;
		}
		if constexpr (!std::is_void_v<Hybrid>) {
			if (blocked) {
				Hybrid::multiply_blocks(large(), small(), n, m);
				return x;
			}
		}
		pad();
		auto *y = x + stride, *z = large(), *work = z + stride + extra, *table = work + stride;
		if constexpr (!std::is_void_v<Hybrid>)
			if (mixed(n, length)) {
				constexpr bool compact = !std::is_null_pointer_v<std::remove_reference_t<Read>>;
				if constexpr (compact) {
					if (length == limit) {
						constexpr std::size_t page = (1u << 21) / sizeof(Word);
						for (std::size_t i = 0; i < 4 * length; i += page)
							if (i < 2 * stride || i >= 3 * stride) static_cast<volatile Word *>(x)[i] = 0;
					}
				}
				if (Hybrid::template multiply<compact>(large(), small(), x, work, length / 2)) return x;
				if constexpr (compact) {
					if (!refill(large(), small())) return nullptr;
					pad();
				}
			}
		product<P, 5, Q, R>(x, work, table);
		product<Q, 3, P, R>(y, work, table);
		product<R, 11, P, Q>(z, work, table);
		combine<P, Q, R>(x, y, z, (n + m + 6) / 8 * 8);
		return x;
	}

public:
	static bool fits(std::size_t n, std::size_t m) {
		const auto size = n + m - 1;
		return size > (1 << 13) && size <= limit && __builtin_cpu_supports("avx2") &&
			   (std::max(n, m) / 8 < std::min(n, m) || use_blocks(std::max(n, m), std::min(n, m)));
	}
	DenseProduct(std::size_t a, std::size_t b)
		: n(std::max(a, b)), m(std::min(a, b)), length(std::bit_ceil(n + m - 1)), blocked(use_blocks(n, m)),
		  stride(length + (mixed(n, length) ? 0 : 16)), extra(n > length / 2 ? length / 2 : 0),
		  storage(fps_detail::allocate_fps_words(words())) {
		assert(fits(n, m));
	}
	Word *large() { return blocked ? storage.get() : storage.get() + 2 * stride; }
	Word *small() { return large() + small_offset(); }
	const Word *multiply() { return multiply_impl(nullptr); }
	template <class Read> const Word *read_product(Read &&read) {
		if (!read(large(), small())) return nullptr;
		return multiply_impl(read);
	}
	template <class T> static std::vector<Word> run(const std::vector<T> &a, const std::vector<T> &b) {
		assert(a.size() >= b.size());
		DenseProduct plan(a.size(), b.size());
		const auto *values = plan.read_product([&](Word *l, Word *r) {
			for (std::size_t i = 0; i < a.size(); ++i) l[i] = ntt_mod_detail::residue<T>(a[i], mod);
			for (std::size_t i = 0; i < b.size(); ++i) r[i] = ntt_mod_detail::residue<T>(b[i], mod);
			return true;
		});
		return {values, values + (a.size() + b.size() - 1)};
	}
};

using CrtProduct = DenseProduct<void>;

}
#endif

#line 13 "components/convolution_mod_backend.hpp"

namespace convolution_mod_detail {
struct FullBackend {
	static constexpr bool specialized = true;
#if defined(__linux__) && defined(__x86_64__) && defined(__GNUC__) && !defined(__clang__)
	static constexpr bool accelerated = true;
	using Dense = CrtProduct;
	static bool enabled(std::size_t n) { return n >= 1024 && __builtin_cpu_supports("avx2"); }
	template <Word P, Word Root, class T>
	static std::vector<Word> multiply(const std::vector<T> &a, const std::vector<T> &b, Word factor, Word *workspace) {
		return ntt_mod_detail::multiply_blocked<P, Root>(a, b, factor, workspace);
	}
#else
	static constexpr bool accelerated = false;
#endif
	template <Word... Mods>
	static fps_detail::FpsWords workspace(std::size_t a, std::size_t b) {
#if defined(__linux__) && defined(__x86_64__) && defined(__GNUC__) && !defined(__clang__)
		if constexpr (((Mods < (Word(1) << 30)) && ...)) {
			const auto smaller = std::min(a, b), larger = std::max(a, b);
			if (smaller > ntt_mod_detail::naive_limit) {
				const auto n = ntt_mod_detail::ConvolutionShape(smaller, larger).n;
				if (enabled(n)) return fps_detail::allocate_fps_words(ntt_mod_detail::blocked_workspace_words(n));
			}
		}
#else
		(void)a; (void)b;
#endif
		return {};
	}
	template <Word P, Word PR, Word Q, Word QR>
	static std::vector<Word> pair(const std::vector<Word> &a, const std::vector<Word> &b, Word mod) {
		auto storage = workspace<P, Q>(a.size(), b.size());
		auto x = multiply_as<FullBackend, P, PR>(a, b, 1, storage.get());
		auto y = multiply_as<FullBackend, Q, QR>(a, b, 1, storage.get());
		for (std::size_t i = 0; i < x.size(); ++i) x[i] = reconstruct_pair<P, Q>(x[i], y[i]) % mod;
		return x;
	}
	static bool fits(__uint128_t bound) { return bound < 469762049ULL * 754974721; }
	static std::vector<Word> convolution(const std::vector<Word> &a, const std::vector<Word> &b, Word mod, __uint128_t bound) {
		if (bound < 754974721) {
			auto result = multiply_as<FullBackend, 754974721, 11>(a, b);
			for (auto &value : result) value %= mod;
			return result;
		}
		return pair<469762049, 3, 754974721, 11>(a, b, mod);
	}
};
}


#line 5 "convolution/convolution_ntt.hpp"
#include <concepts>
#line 7 "convolution/convolution_ntt.hpp"

namespace convolution_mod_detail {
template<Word Mod> constexpr Word ntt_root() {
	if constexpr (Mod > 2 && Mod < (Word(1) << 31) && (Mod & 1)) {
		for (Word p = 3; p <= Mod / p; p += 2) if (Mod % p == 0) return 0;
		for (Word g = 2; g < Mod; ++g) {
			if (ntt_mod_detail::power<Mod>(g, (Mod - 1) / 2) == Mod - 1) return g;
		}
	}
	return 0;
}
}

template<std::uint32_t Mod, std::integral T> requires (sizeof(T) <= 8 && !std::is_same_v<T, bool>)
std::vector<std::uint32_t> convolution_ntt(const std::vector<T> &a, const std::vector<T> &b) {
	constexpr auto root = convolution_mod_detail::ntt_root<Mod>();
	static_assert(root != 0, "convolution_ntt requires an odd prime below 2^31");
	if constexpr (root != 0) {
		if (a.empty() || b.empty()) return {};
		assert(a.size() + b.size() - 1 <= convolution_mod_detail::ntt_limit<Mod>);
		return convolution_mod_detail::multiply_as<convolution_mod_detail::FullBackend, Mod, root>(a, b);
	} else return {};
}

template<class T> requires requires(T x) {
	std::integral_constant<std::uint32_t, T::mod()>{};
	{ T::raw(0) } -> std::same_as<T>;
	x.val();
}
std::vector<T> convolution_ntt(const std::vector<T> &a, const std::vector<T> &b) {
	auto words = [](const auto &v) {
		std::vector<std::uint32_t> result;
		result.reserve(v.size());
		for (auto x : v) result.push_back(x.val());
		return result;
	};
	if (a.empty() || b.empty()) return {};
	auto x = words(a), y = &a == &b ? std::vector<std::uint32_t>{} : words(b);
	auto values = convolution_ntt<T::mod()>(x, &a == &b ? x : y);
	std::vector<T> result;
	result.reserve(values.size());
	for (auto v : values) result.push_back(T::raw(v));
	return result;
}


#line 1 "components/convolution_mod_2_64_crt.hpp"


#line 1 "components/ntt_mod_2_64.hpp"



#line 1 "components/compiler_features.hpp"



#if defined(__x86_64__) || defined(__i386__)
#define CP_X86 1
#else
#define CP_X86 0
#endif
#if CP_X86 && defined(__GNUC__) && !defined(__clang__)
#define CP_GCC_X86 1
#else
#define CP_GCC_X86 0
#endif
#if CP_X86 && (defined(__GNUC__) || defined(__clang__))
#define CP_GNU_X86 1
#else
#define CP_GNU_X86 0
#endif
#if CP_GCC_X86 && defined(__linux__) && defined(__x86_64__)
#define CP_GCC_LINUX64 1
#else
#define CP_GCC_LINUX64 0
#endif


#line 5 "components/ntt_mod_2_64.hpp"
#if CP_GCC_LINUX64
#line 10 "components/ntt_mod_2_64.hpp"
#include <immintrin.h>

#pragma GCC push_options
#pragma GCC optimize("O3")
_Pragma("GCC target(\"avx2\")")
namespace ntt_u64_detail {
using W = std::uint32_t;
using U = std::uint64_t;
using V = __m256i;
using std::size_t;
constexpr W power(W x, W k, W p) {
	W y = 1;
	while (k) {
		if (k & 1) y = U(y) * x % p;
		x = U(x) * x % p;
		k >>= 1;
	}
	return y;
}
struct Prime {
	W p, root, scale;
	constexpr W times(W a, W b) const { return U(a) * b % p; }
	constexpr W bar(W x) const { return (U(x) << 32) / p; }
};
inline constexpr auto primes = [] {
	std::array<Prime, 5> a{{{536608769, 3, 0}, {536215553, 3, 0}, {533463041, 3, 0}, {532283393, 3, 0}, {531628033, 5, 0}}};
	for (auto &m : a) {
		const auto r = W((U(1) << 32) % m.p);
		m.scale = m.times(r, m.times(r, r));
		for (auto t : a)
			if (t.p != m.p) m.scale = m.times(m.scale, power(t.p, m.p - 2, m.p));
	}
	return a;
}();
inline V imm(W x) { return _mm256_set1_epi32(x); }
inline V add(V a, V b) { return _mm256_add_epi32(a, b); }
inline V sub(V a, V b) { return _mm256_sub_epi32(a, b); }
inline V addq(V a, V b) { return _mm256_add_epi64(a, b); }
inline V mul(V a, V b) { return _mm256_mul_epu32(a, b); }
inline V prod(V a, V b) { return _mm256_mullo_epi32(a, b); }
inline V high(V x) { return _mm256_srli_epi64(x, 32); }
inline V blend(V even, V odd) { return _mm256_blend_epi32(high(even), odd, 0xaa); }
inline V limit(V a, V m) { return _mm256_min_epu32(a, sub(a, m)); }
inline V load(const void *a) { return _mm256_load_si256(static_cast<const V *>(a)); }
inline void store(void *a, V v) { _mm256_store_si256(static_cast<V *>(a), v); }
struct alignas(32) Factor {
	V w, q;
	Factor(W x, W y) : w(imm(x)), q(imm(y)) {}
	Factor(const Prime &m, W x) : Factor(x, m.bar(x)) {}
};
enum class Mode { Both, Keep, Reuse, Square };
struct Kernel {
	Prime mod;
	W *root, *inv, *cube, *icube;
	static constexpr size_t table_size(size_t n) { return 5 * n / 16; }
	Kernel(Prime m, W *table, size_t n) : mod(m), root(table), inv(root + n / 8), cube(inv + n / 8), icube(cube + n / 32) {
		build(root, n / 16, mod.root);
		build(cube, n / 64, mod.times(mod.root, mod.times(mod.root, mod.root)));
		invert(inv, n / 16, root);
		invert(icube, n / 64, cube);
	}
	alignas(32) V px = imm(mod.p), px2 = imm(2 * mod.p), px4 = imm(4 * mod.p);
	static size_t index(size_t k) { return k + (k & ~size_t(7)); }
	static Factor get(const W *a, size_t k) { return Factor(a[index(k)], a[index(k) + 8]); }
	V p() const { return px; }
	V p2() const { return px2; }
	V p4() const { return px4; }
	V diff(V x, V y) const { return sub(add(x, p2()), y); }
	V times(V x, const Factor &r) const {
		auto q = blend(mul(x, r.q), mul(high(x), r.q));
		V t = sub(prod(x, r.w), prod(q, p()));
		asm("" : "+x"(t));
		return t;
	}
	V signed_times(V x, const Factor &r) const {
		V q = blend(_mm256_mul_epi32(x, r.q), _mm256_mul_epi32(high(x), r.q));
		V t = sub(prod(x, r.w), prod(q, p()));
		asm("" : "+x"(t));
		return t;
	}
	V signed_squeeze(V x) const { return sub(x, prod(_mm256_srai_epi32(x, 29), p())); }
	V read_times(const V *a, const Factor &r) const {
		const auto x = *a;
		const auto next = _mm256_loadu_si256(reinterpret_cast<const V *>(reinterpret_cast<const char *>(a) + sizeof(W)));
		auto q = blend(mul(x, r.q), mul(next, r.q));
		V t = sub(prod(x, r.w), prod(q, p()));
		asm("" : "+x"(t));
		return t;
	}
	[[gnu::noinline]] void invert(W *__restrict__ r, size_t count, const W *forward_roots) const {
		for (size_t k = 0; k < 8; k++) {
			W v = k ? mod.p - forward_roots[3 * std::bit_floor(k) - 1 - k] : 1;
			r[k] = v <= mod.p / 2 ? v : v - mod.p;
			r[k + 8] = ((U(v) << 32) + mod.p / 2) / mod.p;
		}
		const auto rev = _mm256_setr_epi32(7, 6, 5, 4, 3, 2, 1, 0);
		const auto half = imm(mod.p / 2);
		for (size_t h = 8; h < count; h *= 2) {
			for (size_t j = 0; j < 2 * h; j += 16) {
				auto i = 4 * h - 16 - j;
				const auto z = _mm256_permutevar8x32_epi32(load(forward_roots + i), rev);
				const auto q = _mm256_permutevar8x32_epi32(load(forward_roots + i + 8), rev);
				const auto rmod = prod(q, p());
				auto y = sub(_mm256_and_si256(_mm256_cmpgt_epi32(z, half), p()), z);
				auto u = sub(_mm256_sub_epi32(_mm256_setzero_si256(), q), _mm256_cmpgt_epi32(rmod, half));
				store(r + 2 * h + j, y);
				store(r + 2 * h + j + 8, u);
			}
		}
	}
	[[gnu::noinline]] void build(W *__restrict__ r, size_t count, W primitive) const {
		r[0] = 1;
		r[8] = mod.bar(1) + 1;
		for (size_t h = 1; h < count; h *= 2) {
			const W e = (mod.p - 1) / (4 * h);
			const W w = power(primitive, e, mod.p);
			if (h < 8) {
				for (size_t j = 0; j < h; ++j) {
					const W z = mod.times(r[j], w);
					r[h + j] = z;
					r[h + j + 8] = mod.bar(z) + 1;
				}
			} else {
				const Factor by(mod, w), radix(mod, (U(1) << 32) % mod.p);
				for (size_t i = 0; i < 2 * h; i += 16) {
					const auto z = limit(times(load(r + i), by), p());
					const auto t = limit(times(z, radix), p());
					store(r + 2 * h + i, z);
					store(r + 2 * h + i + 8, add(prod(t, imm(mod.p - 2)), imm(1)));
				}
			}
		}
	}
	template <bool small = false>
	[[gnu::always_inline]] void forward(V (&a)[4], const Factor &x, const Factor &y, const Factor &z) const {
		const V u = add(small ? a[0] : limit(a[0], p4()), p2());
		const V v = add(small ? a[1] : limit(a[1], p4()), p());
		const V c = times(a[2], x), d = times(a[3], x);
		const V s = add(u, c), t = sub(u, c), r = times(add(v, d), y), q = times(sub(v, d), z);
		a[0] = add(s, r);
		a[1] = sub(s, r);
		a[2] = add(t, q);
		a[3] = sub(t, q);
	}
	[[gnu::noinline]] void unit(V *a, size_t h) const {
		const auto z = get(root, 1);
		for (size_t i = 0; i < h; ++i) {
			const V u = limit(a[i], p4()), v = limit(a[i + h], p4()), c = limit(a[i + 2 * h], p4()),
					d = limit(a[i + 3 * h], p4());
			const V s = limit(add(u, c), p4()), t = limit(sub(add(u, p4()), c), p4());
			const V r = limit(add(v, d), p4()), q = add(times(sub(add(v, p4()), d), z), p());
			a[i] = add(s, r);
			a[i + h] = sub(add(s, p4()), r);
			a[i + 2 * h] = add(t, q);
			a[i + 3 * h] = diff(t, q);
		}
	}
	[[gnu::always_inline]] void triple(V *__restrict__ a, size_t h, const Factor &x, const Factor &y, const Factor &z,
									   const Factor &im) const {
		for (size_t i = 0; i < h; ++i) {
			const V u = add(squeeze(a[i]), imm(3 * mod.p));
			const V d = read_times(a + i + 3 * h, z), v = read_times(a + i + h, y), c = read_times(a + i + 2 * h, x);
			const V s = add(u, c), t = sub(u, c), r = add(v, d), q = signed_times(sub(d, v), im);
			a[i] = add(s, r);
			a[i + h] = sub(s, r);
			a[i + 2 * h] = add(t, q);
			a[i + 3 * h] = sub(t, q);
		}
	}
	template <Mode mode = Mode::Both>
	[[gnu::noinline]] void pair(V *__restrict__ a, V *__restrict__ b, size_t h, size_t k) const {
		const auto x = get(root, k), y = get(root, 2 * k), z = get(cube, 2 * k), im = get(inv, 1);
		triple(a, h, x, y, z, im);
		if constexpr (mode == Mode::Both || mode == Mode::Keep) triple(b, h, x, y, z, im);
	}
	[[gnu::always_inline]] void bottom_inverse(V (&a)[4], size_t k) const {
		const auto x = get(inv, k), y = get(inv, 2 * k), z = Factor(inv[index(2 * k) + 1], inv[index(2 * k) + 9]);
		const V s = add(a[0], a[1]), t = add(a[2], a[3]);
		const V r = signed_times(sub(a[0], a[1]), y), q = signed_times(sub(a[2], a[3]), z);
		a[0] = squeeze(add(limit(s, p4()), limit(t, p4())));
		a[1] = signed_squeeze(add(r, q));
		a[2] = signed_times(sub(limit(s, p4()), limit(t, p4())), x);
		a[3] = signed_times(sub(r, q), x);
	}
	[[gnu::noinline]] void backward(V *__restrict__ a, size_t h, size_t k) const {
		const auto x = get(inv, k), y = get(inv, 2 * k), z = get(icube, 2 * k), im = get(inv, 1);
		for (size_t i = 0; i < h; ++i) {
			const V s = add(a[i], a[i + h]), t = add(a[i + 2 * h], a[i + 3 * h]);
			const V r = sub(a[i], a[i + h]), q = signed_times(sub(a[i + 2 * h], a[i + 3 * h]), im);
			a[i] = squeeze(add(add(s, t), p()));
			a[i + h] = signed_times(add(r, q), y);
			a[i + 2 * h] = signed_times(sub(s, t), x);
			a[i + 3 * h] = signed_times(sub(r, q), z);
		}
	}
	V squeeze(V x) const { return sub(x, prod(_mm256_srli_epi32(x, 29), p())); }
	struct alignas(64) Batch {
		W word[96];
	};
	template <Mode mode = Mode::Both>
	[[gnu::always_inline]] void prepare(Batch &dst, const V *__restrict__ a, V *__restrict__ b, size_t k) const {
		V f[4] = {a[0], a[1], a[2], a[3]}, g[4];
		if constexpr (mode != Mode::Square)
			for (int t = 0; t < 4; ++t) g[t] = b[t];
		const auto x = get(root, k), y = get(root, 2 * k), z = Factor(root[index(2 * k) + 1], root[index(2 * k) + 9]);
		forward(f, x, y, z);
		if constexpr (mode == Mode::Both || mode == Mode::Keep) forward(g, x, y, z);
#pragma GCC unroll 4
		for (int t = 0; t < 4; ++t) {
			const auto l = squeeze(f[t]);
			const auto r = mode == Mode::Square ? l : mode == Mode::Reuse ? g[t] : squeeze(g[t]);
			if constexpr (mode == Mode::Keep) b[t] = r;
			const auto w = times(f[t], t < 2 ? y : z);
			store(dst.word + 16 * t, (t & 1) ? sub(p(), w) : add(p(), w));
			store(dst.word + 16 * t + 8, l);
			store(dst.word + 64 + 8 * t, r);
		}
	}
	[[gnu::always_inline]] V leaf(const W *x, const W *y) const {
		V e, o, u0, v0, u1, v1, b0, b1, x0, x1;
		asm(R"(
vpbroadcastd 0(%[y]), %[b0]
vmovdqu 32(%[x]), %[x0]
vpmuludq 36(%[x]), %[b0], %[o]
vpmuludq %[x0], %[b0], %[e]
vpbroadcastd 4(%[y]), %[b1]
vmovdqu 28(%[x]), %[x1]
vpmuludq %[x0], %[b1], %[u1]
vpmuludq %[x1], %[b1], %[v1]
vpbroadcastd 8(%[y]), %[b0]
vmovdqu 24(%[x]), %[x0]
vpmuludq %[x1], %[b0], %[u0]
vpmuludq %[x0], %[b0], %[v0]
vpaddq %[u1], %[o], %[o]
vpaddq %[v1], %[e], %[e]
vpbroadcastd 12(%[y]), %[b1]
vmovdqu 20(%[x]), %[x1]
vpmuludq %[x0], %[b1], %[u1]
vpmuludq %[x1], %[b1], %[v1]
vpaddq %[u0], %[o], %[o]
vpaddq %[v0], %[e], %[e]
vpbroadcastd 16(%[y]), %[b0]
vmovdqu 16(%[x]), %[x0]
vpmuludq %[x1], %[b0], %[u0]
vpmuludq %[x0], %[b0], %[v0]
vpaddq %[u1], %[o], %[o]
vpaddq %[v1], %[e], %[e]
vpbroadcastd 20(%[y]), %[b1]
vmovdqu 12(%[x]), %[x1]
vpmuludq %[x0], %[b1], %[u1]
vpmuludq %[x1], %[b1], %[v1]
vpaddq %[u0], %[o], %[o]
vpaddq %[v0], %[e], %[e]
vpbroadcastd 24(%[y]), %[b0]
vmovdqu 8(%[x]), %[x0]
vpmuludq %[x1], %[b0], %[u0]
vpmuludq %[x0], %[b0], %[v0]
vpaddq %[u1], %[o], %[o]
vpaddq %[v1], %[e], %[e]
vpbroadcastd 28(%[y]), %[b1]
vpmuludq %[x0], %[b1], %[u1]
vpmuludq 4(%[x]), %[b1], %[v1]
vpaddq %[u0], %[o], %[o]
vpaddq %[v0], %[e], %[e]
vpaddq %[u1], %[o], %[o]
vpaddq %[v1], %[e], %[e]
vpmuludq %[ni], %[e], %[u0]
vpmuludq %[ni], %[o], %[u1]
vpmuludq %[p], %[u0], %[u0]
vpmuludq %[p], %[u1], %[u1]
vpaddq %[u0], %[e], %[e]
vpaddq %[u1], %[o], %[o]
vpsrlq $32, %[e], %[e]
vpblendd $0xaa, %[o], %[e], %[e]
)"
			: [e] "=&x"(e), [o] "=&x"(o), [u0] "=&x"(u0), [v0] "=&x"(v0), [u1] "=&x"(u1), [v1] "=&x"(v1), [b0] "=&x"(b0),
			  [b1] "=&x"(b1), [x0] "=&x"(x0), [x1] "=&x"(x1)
			: [x] "r"(x), [y] "r"(y), "m"(*reinterpret_cast<const W(*)[17]>(x)),
			  "m"(*reinterpret_cast<const W(*)[8]>(y)), [ni] "x"(imm(mod.p - 2)), [p] "x"(p()));
		return e;
	}
	template <Mode mode = Mode::Both>
	[[gnu::noinline]] void bottom(V *__restrict__ a, V *__restrict__ b, size_t len, size_t k) const {
		Batch buf[2];
		prepare<mode>(buf[0], a, b, k);
		for (size_t i = 0; i < len; i += 4, ++k) {
			auto j = i / 4 % 2;
			if (i + 4 < len) prepare<mode>(buf[1 - j], a + i + 4, b + i + 4, k + 1);
			V v[4];
#pragma GCC unroll 4
			for (int t = 0; t < 4; ++t) v[t] = leaf(buf[j].word + 16 * t, buf[j].word + 64 + 8 * t);
			bottom_inverse(v, k);
			for (int t = 0; t < 4; ++t) a[i + t] = v[t];
		}
	}
	template <size_t H, Mode mode = Mode::Both>
	[[gnu::always_inline]] void tile(V *__restrict__ a, V *__restrict__ b, size_t k) const {
		for (size_t j = 0, g = k * (64 / H); j < 256; j += 4 * H, ++g) pair<mode>(a + j, b + j, H, g);
		if constexpr (H > 4) tile<H / 4, mode>(a, b, k);
		else bottom<mode>(a, b, 256, k * 64);
		for (size_t j = 0, g = k * (64 / H); j < 256; j += 4 * H, ++g) backward(a + j, H, g);
	}
	template <Mode mode = Mode::Both>
	void visit(V *__restrict__ a, V *__restrict__ b, size_t n, size_t k) const {
		if (n == 256) return tile<64, mode>(a, b, k);
		const auto h = n / 4;
		if (!k) {
			unit(a, h);
			if constexpr (mode == Mode::Both || mode == Mode::Keep) unit(b, h);
		} else pair<mode>(a, b, h, k);
		for (size_t j = 0; j < 4; ++j) visit<mode>(a + j * h, b + j * h, h, 4 * k + j);
		backward(a, h, k);
	}
	V input(const U *ptr) const {
		const auto l = load(ptr), r = load(ptr + 4);
		const auto invp = imm(2 - mod.p);
		const auto x = blend(mul(prod(l, invp), p()), mul(prod(r, invp), p()));
		const auto h = blend(l, r);
		const auto y = sub(h, prod(_mm256_srai_epi32(h, 29), p()));
		const auto v = diff(y, x);
		return permute(v);
	}
	template <size_t Keep = 8>
	void split(const U *src, V *__restrict__ a, size_t h) const {
		const auto x = get(root, 1), y = get(root, 2), z = get(root, 3);
		for (size_t j = 0; j < h; ++j) {
			const V u = input(src + 8 * j), v = input(src + 8 * (j + h)), c = input(src + 8 * (j + 2 * h)),
					d = input(src + 8 * (j + 3 * h));
			const V s = limit(add(u, c), p4()), t = sub(add(u, p4()), c), r = limit(add(v, d), p4()),
					q = times(sub(add(v, p4()), d), x);
			a[j] = add(s, r);
			a[j + h] = sub(add(s, p4()), r);
			a[j + 2 * h] = add(t, q);
			a[j + 3 * h] = sub(t, q);
			V f[4] = {u, v, c, d};
			forward<true>(f, x, y, z);
			for (size_t i = 0; i < Keep - 4; ++i) a[j + (i + 4) * h] = f[i];
		}
	}
	V permute(V a) const { return _mm256_permutevar8x32_epi32(a, _mm256_setr_epi32(0, 2, 4, 6, 1, 3, 5, 7)); }
	template <size_t Keep = 8>
	void split_full(const U *src, V *__restrict__ a, size_t h) const {
		const auto one = get(root, 0), x = get(root, 1), y = get(root, 2), z = get(root, 3);
		for (size_t j = 0; j < h; ++j) {
			V lo[4], hi[4];
			for (int i = 0; i < 4; ++i) {
				const V u = input(src + 8 * (j + i * h)), v = input(src + 8 * (j + (i + 4) * h));
				lo[i] = limit(add(u, v), p4());
				hi[i] = limit(sub(add(u, p4()), v), p4());
			}
			forward<true>(lo, one, one, x);
			forward<true>(hi, x, y, z);
			for (int i = 0; i < 4; ++i) {
				a[j + i * h] = lo[i];
				if (i + 4 < int(Keep)) a[j + (i + 4) * h] = hi[i];
			}
		}
	}
	template <size_t Keep>
	void merge_cut(V *__restrict__ a, size_t h) const {
		static_assert(Keep >= 5 && Keep <= 7);
		const auto s = mod.times(mod.scale, mod.p - (mod.p - 1) / (8 * h));
		auto ir = [&](size_t k) { return W(int(inv[k]) < 0 ? inv[k] + mod.p : inv[k]); };
		const Factor scale(mod, s), zi(mod, mod.times(ir(1), s)), yi(mod, mod.times(ir(2), s)), wi(mod, mod.times(ir(3), s)),
			ix(mod, ir(1));
		const Factor ex(mod, root[1]), ey(mod, root[2]), ez(mod, root[3]);
		const Factor ny(mod, mod.p - root[2]), nz(mod, mod.p - root[3]), s4(mod, mod.times(4, s));
		for (size_t j = 0; j < h; ++j) {
			V d[8];
			for (size_t i = 0; i < Keep / 2; ++i) {
				d[2 * i] = add(p(), add(a[j + 2 * i * h], a[j + (2 * i + 1) * h]));
				d[2 * i + 1] = diff(a[j + 2 * i * h], a[j + (2 * i + 1) * h]);
			}
			const V u = times(d[0], scale), v = times(d[2], scale);
			const V x = times(d[1], scale), y = times(d[3], zi);
			const V lo[] = {add(u, v), add(x, y), diff(u, v), diff(x, y)};
			V hi[] = {lo[0], lo[1], lo[2], lo[3]};
			if constexpr (Keep == 5) {
				const V v4 = times(add(a[j + 4 * h], p()), s4);
				hi[0] = limit(add(add(v4, times(lo[1], ny)), add(times(lo[2], ix), times(lo[3], nz))), p4());
			} else if constexpr (Keep == 6) {
				hi[0] = add(times(add(d[4], d[4]), scale), times(lo[2], ix));
				hi[1] = add(times(add(d[5], d[5]), yi), times(lo[3], ix));
			} else {
				if constexpr (Keep == 7) {
					d[7] = limit(add(add(times(d[1], ey), times(d[3], ez)), times(d[5], ex)), p4());
					d[6] = limit(sub(add(add(a[j + 6 * h], a[j + 6 * h]), p4()), limit(d[7], p2())), p4());
				}
				const V g = times(d[5], yi), t = times(d[7], wi);
				hi[0] = times(add(d[4], d[6]), scale);
				hi[1] = add(g, t);
				hi[2] = times(sub(add(d[4], p4()), d[6]), zi);
			}
#pragma GCC unroll 4
			for (size_t i = 0; i < 4; ++i) {
				a[j + i * h] = sub(add(lo[i], hi[i]), p4());
				if (i + 4 < Keep) a[j + (i + 4) * h] = sub(lo[i], hi[i]);
			}
		}
	}
	void merge(V *__restrict__ a, size_t h) const {
		const auto s = mod.times(mod.scale, mod.p - (mod.p - 1) / (8 * h));
		auto ir = [&](size_t k) { return W(int(inv[k]) < 0 ? inv[k] + mod.p : inv[k]); };
		const Factor scale(mod, s), zi(mod, mod.times(ir(1), s)), yi(mod, mod.times(ir(2), s)), wi(mod, mod.times(ir(3), s)),
			ix(mod, ir(1));
		for (size_t j = 0; j < h; ++j) {
			V d[8];
			for (int i = 0; i < 4; ++i) {
				d[2 * i] = add(p(), add(a[j + 2 * i * h], a[j + (2 * i + 1) * h]));
				d[2 * i + 1] = diff(a[j + 2 * i * h], a[j + (2 * i + 1) * h]);
			}
			const V u = times(d[0], scale), v = times(d[2], scale);
			const V x = times(d[1], scale), y = times(d[3], zi);
			const V l = times(add(d[4], d[6]), scale), r = times(sub(add(d[4], p4()), d[6]), zi);
			const V g = times(d[5], yi), t = times(d[7], wi);
			V lo[] = {add(u, v), add(x, y), diff(u, v), diff(x, y)};
			V hi[] = {l, add(g, t), r, times(diff(g, t), ix)};
#pragma GCC unroll 4
			for (int i = 0; i < 4; ++i) {
				a[j + i * h] = sub(add(lo[i], hi[i]), p4());
				a[j + (i + 4) * h] = sub(lo[i], hi[i]);
			}
		}
	}
	template <size_t Keep = 4>
	void split_four(const U *in, V *__restrict__ a, size_t h, bool full) const {
		const auto x = get(root, 1);
		if (full) {
			const auto one = get(root, 0);
			for (size_t j = 0; j < h; ++j) {
				V f[4];
				for (int i = 0; i < 4; ++i) f[i] = input(in + 8 * (j + i * h));
				forward<true>(f, one, one, x);
				for (size_t i = 0; i < Keep; ++i) a[j + i * h] = f[i];
			}
		} else {
			for (size_t j = 0; j < h; ++j) {
				const V u = input(in + 8 * j), v = input(in + 8 * (j + h));
				const V w = times(v, x), t = add(u, p());
				a[j] = add(u, v);
				a[j + h] = sub(add(u, p4()), v);
				a[j + 2 * h] = add(t, w);
				if constexpr (Keep == 4) a[j + 3 * h] = sub(t, w);
			}
		}
	}
	template <bool three = false>
	void merge_four(V *__restrict__ a, size_t h) const {
		const W s = mod.times(mod.scale, mod.p - (mod.p - 1) / (4 * h));
		const Factor scale(mod, s), rotation(mod, mod.times(mod.p - root[1], s));
		const Factor x(mod, root[1]);
		for (size_t j = 0; j < h; ++j) {
			const V u = add(p(), add(a[j], a[j + h])), d = diff(a[j], a[j + h]);
			const V v = three ? limit(sub(add(add(a[j + 2 * h], a[j + 2 * h]), p4()), times(d, x)), p4())
							  : add(p(), add(a[j + 2 * h], a[j + 3 * h]));
			const V r = times(d, scale), q = three ? r : times(diff(a[j + 2 * h], a[j + 3 * h]), rotation);
			a[j] = times(add(u, v), scale);
			a[j + h] = add(r, q);
			a[j + 2 * h] = times(sub(add(u, p4()), v), scale);
			if constexpr (!three) a[j + 3 * h] = sub(r, q);
		}
	}
	static size_t extent(size_t n, size_t count) {
		const size_t parts = std::countr_zero(n) % 2 ? 4 : 8;
		const size_t h = n / parts;
		if (count >= n) return n;
		const size_t keep = (count + h - 1) / h;
		return keep > parts / 2 ? keep * h : n / 2 + h;
	}
	template <size_t Keep, Mode mode>
	void run_parts(const U *left, const U *right, W *out, V *b, size_t n, bool full, bool second) const {
		auto *a = reinterpret_cast<V *>(out);
		const auto h = n / (Keep > 4 ? 64 : 32);
		auto top = [&](const U *input, V *work, bool all) {
			if constexpr (Keep <= 4) split_four<Keep>(input, work, h, all);
			else if (all) split_full<Keep>(input, work, h);
			else split<Keep>(input, work, h);
		};
		top(left, a, full);
		if constexpr (mode == Mode::Both) top(right, b, second);
		for (size_t i = 0; i < Keep; ++i) visit<mode>(a + i * h, b + i * h, h, i);
		if constexpr (Keep <= 4) merge_four<Keep == 3>(a, h);
		else if constexpr (Keep == 8) merge(a, h);
		else merge_cut<Keep>(a, h);
	}
	template <Mode mode>
	[[gnu::noinline]] void truncated(const U *left, const U *right, W *out, V *b, size_t n, bool full, bool second,
									 size_t used) const {
		if (std::countr_zero(n) % 2) return run_parts<3, mode>(left, right, out, b, n, full, second);
		if (used <= 5 * n / 8) return run_parts<5, mode>(left, right, out, b, n, full, second);
		if (used <= 3 * n / 4) return run_parts<6, mode>(left, right, out, b, n, full, second);
		run_parts<7, mode>(left, right, out, b, n, full, second);
	}
	template <Mode mode = Mode::Both>
	void run(const U *left, const U *right, W *out, V *b, size_t n, bool full, bool second, size_t used = 0) const {
		if constexpr (mode == Mode::Both || mode == Mode::Square)
			if (used && used < n) return truncated<mode>(left, right, out, b, n, full, second, used);
		if (std::countr_zero(n) % 2) return run_parts<4, mode>(left, right, out, b, n, full, second);
		run_parts<8, mode>(left, right, out, b, n, full, second);
	}
};
}
#pragma GCC pop_options
#endif

#line 7 "components/convolution_mod_2_64_crt.hpp"
#include <cstring>
#line 11 "components/convolution_mod_2_64_crt.hpp"

#if CP_GCC_LINUX64
#pragma GCC push_options
#pragma GCC optimize("O3")
_Pragma("GCC target(\"avx2\")")
namespace ntt_u64_detail {
struct Crt {
	std::array<U, 6> place{};
	std::array<W, 5> rec{};
	W bias = 1u << 25;
	constexpr Crt() {
		for (int i = 0; i < 6; ++i) {
			place[i] = i == 5 ? U(-1) : 1;
			for (int j = 0; j < 5; ++j)
				if (j != i) place[i] *= primes[j].p;
			if (i < 5) {
				rec[i] = (U(1) << 42) / primes[i].p + 1;
				bias += rec[i];
			}
		}
	}
};
inline constexpr Crt crt{};
using Residues = std::array<const W *, 5>;
inline void reconstruct(const Residues &a, U *__restrict__ out, size_t n) {
	for (size_t j = 0; j < n; j += 8) {
		V sum = imm(crt.bias);
		V x[6];
#pragma GCC unroll 5
		for (int i = 0; i < 5; ++i) {
			x[i] = load(a[i] + j);
			sum = add(sum, _mm256_madd_epi16(x[i], imm(crt.rec[i] << 16)));
		}
		x[5] = _mm256_srai_epi32(sum, 26);
		auto lo = _mm256_setzero_si256(), hi = lo, t = lo;
#pragma GCC unroll 6
		for (int i = 0; i < 6; ++i) {
			lo = addq(lo, _mm256_mul_epi32(x[i], imm(W(crt.place[i]))));
			hi = addq(hi, _mm256_mul_epi32(high(x[i]), imm(W(crt.place[i]))));
			t = add(t, prod(x[i], imm(W((crt.place[i] + (1ULL << 31)) >> 32))));
		}
		lo = addq(lo, _mm256_slli_epi64(t, 32));
		hi = addq(hi, _mm256_and_si256(t, _mm256_set1_epi64x(-4294967296LL)));
		const auto x0 = _mm256_unpacklo_epi64(lo, hi), x1 = _mm256_unpackhi_epi64(lo, hi);
		store(out + j, _mm256_permute2x128_si256(x0, x1, 0x20));
		store(out + j + 4, _mm256_permute2x128_si256(x0, x1, 0x31));
	}
}
inline constexpr size_t max_input = 1u << 19;
inline constexpr unsigned norm_limit = 15'300'000;
inline constexpr auto weight = [] {
	std::array<unsigned char, 16> a{};
	for (unsigned i = 0; i < 16; ++i) {
		unsigned z = i < 8 ? i + 1 : 16 - i;
		a[i] = z * z - 1;
	}
	return a;
}();
static_assert([] {
	for (unsigned i = 0; i < 4; ++i) {
		unsigned sum = 0;
		for (unsigned j = i; j < 16; j += 4) sum += 1 + weight[j];
		if (max_input * sum > 4u * norm_limit) return false;
	}
	constexpr U unit = 1u << 26;
	constexpr U sum = crt.bias - unit / 2;
	if (sum * 32769 + unit / 2 >= (1ULL << 31) || 100 * (sum + 5 * 32768) >= unit) return false;
	__uint128_t lower = 1;
	for (auto p : primes) {
		if (p.p >= (1u << 29) || 100ull * (1u << 29) >= 101ull * p.p || (p.p - 1) % (1u << 17)) return false;
		if (power(p.root, (p.p - 1) / 2, p.p) != p.p - 1) return false;
		lower *= p.p >> 5;
	}
	return (__uint128_t(norm_limit) << 95) < (lower / 100) * 48;
}());
inline unsigned norm(const U *a, size_t n, U shift) {
	const auto delta = _mm256_set1_epi64x(shift);
	const auto table = _mm256_broadcastsi128_si256(_mm_loadu_si128(reinterpret_cast<const __m128i *>(weight.data())));
	V sum = _mm256_setzero_si256();
	size_t i = 0;
	for (; i + 4 <= n; i += 4) {
		const V x = _mm256_sub_epi64(load(a + i), delta);
		sum = addq(sum, _mm256_shuffle_epi8(table, _mm256_srli_epi64(x, 60)));
	}
	alignas(32) U parts[4];
	store(parts, sum);
	unsigned result = n + parts[0] + parts[1] + parts[2] + parts[3];
	for (; i < n; ++i) result += weight[(a[i] - shift) >> 60];
	return result;
}
inline U center(U *a, size_t n) {
	if (n <= norm_limit / 64 || norm(a, n, 0) <= norm_limit) return 0;
	unsigned j = 1;
	while (j < 3 && norm(a, n, U(j) << 62) > norm_limit) ++j;
	const U shift = U(j) << 62;
	for (size_t i = 0; i < n; ++i) a[i] -= shift;
	return shift;
}
class Product {
	static constexpr size_t minimum = 8192;
	size_t n, m, size, len, excess, used;
	fps_detail::FpsWords inputs;
	U *a, *b;
	std::vector<unsigned char> correction;
	static size_t length(size_t n, size_t m) {
		const auto size = n + m - 1, full = std::max(minimum, std::bit_ceil(size)), half = full / 2;
		return half >= minimum && n <= half && size <= half + half / 8 ? half : full;
	}
	size_t capacity(size_t k) const { return k <= len / 2 ? len / 2 : len; }
	void adjust(const U *x, size_t count, U shift) {
		if (!shift) return;
		correction.resize(size);
		const unsigned s = shift >> 62;
		const auto width = size - count + 1;
		for (size_t i = 0; i < count; ++i) correction[i] += s * unsigned(x[i]);
		for (size_t i = 0; i + 1 < count; ++i) correction[i + width] -= s * unsigned(x[i]);
	}
	void center_inputs() {
		const U left = center(a, n), right = center(b, m);
		adjust(a, n, right);
		adjust(b, m, left);
		if (!correction.empty())
			for (size_t i = 1; i < size; ++i) correction[i] += correction[i - 1];
	}
	std::vector<U> prefix() const {
		if (!excess) return {};
		if (excess * excess <= 8 * len) {
			std::vector<U> c(excess);
			for (size_t i = 0; i < excess; ++i)
				for (size_t j = 0; j < excess - i; ++j) c[i + j] += a[i] * b[j];
			return c;
		}
		Product sub(excess, excess);
		std::copy_n(a, excess, sub.large());
		std::copy_n(b, excess, sub.small());
		auto v = sub.values<U>();
		v.resize(excess);
		return v;
	}
	[[gnu::noinline]] Residues transforms(W *tmp) const {
		const auto stride = used + 16;
		W *work = tmp + 4 * stride, *roots = work + stride;
		const bool square = n == m && a[0] == b[0] && a[n - 1] == b[n - 1] && !std::memcmp(a, b, n * sizeof(U));
		Residues y;
		for (unsigned i = 0; i < 5; ++i) {
			Kernel k(primes[i], roots, len);
			W *out = tmp + i * stride;
			out[used] = 0;
			V *other = i == 4 ? reinterpret_cast<V *>(a) : reinterpret_cast<V *>(work);
			if (i != 4) work[used] = 0;
			if (square) k.run<Mode::Square>(a, b, out, other, len, n > len / 2, false, used);
			else k.run(a, b, out, other, len, n > len / 2, m > len / 2, used);
			y[i] = out;
		}
		return y;
	}
	static bool constant(const U *x, size_t n) {
		return n < 2 || (x[0] == x[1] && x[0] == x[n - 1] && !std::memcmp(x, x + 1, (n - 1) * sizeof(U)));
	}
	template <class Emit>
	void uniform(Emit &emit, bool left, bool right) const {
		const U c = left ? a[0] : b[0];
		const U *x = left ? b : a;
		const size_t width = left ? n : m, count = left ? m : n;
		alignas(32) U values[block];
		const U step = a[0] * b[0];
		U sum = 0;
		for (size_t i = 0; i < size; i += block) {
			const size_t end = std::min(size, i + block);
			if (left && right) {
				size_t k = i;
				for (; k < end && k < m; ++k) values[k - i] = (k + 1) * step;
				for (; k < end && k < n; ++k) values[k - i] = m * step;
				for (; k < end; ++k) values[k - i] = (size - k) * step;
			} else {
				for (size_t k = i; k < end; ++k) {
					if (k < count) sum += x[k];
					if (k >= width) sum -= x[k - width];
					values[k - i] = sum * c;
				}
			}
			emit(values, end - i);
		}
	}

public:
	static constexpr size_t block = 8192;
	static bool fits(size_t n, size_t m) {
		return std::min(n, m) > 64 && std::max(n, m) <= max_input && n + m > minimum / 2 + 1 &&
			   std::max(n, m) < 8 * std::min(n, m);
	}
	Product(size_t first, size_t second)
		: n(std::max(first, second)), m(std::min(first, second)), size(n + m - 1), len(length(n, m)),
		  excess(size - std::min(size, len)), used(Kernel::extent(len, size)),
		  inputs(fps_detail::allocate_fps_words(2 * (capacity(n) + capacity(m)))),
		  a(::new(static_cast<void *>(inputs.get())) U[capacity(n) + capacity(m)]), b(a + capacity(n)) {
		assert(m && n <= max_input);
		if (!inputs.get_deleter().region) {
			std::fill(a + n, b, 0);
			std::fill(b + m, b + capacity(m), 0);
		}
	}
	U *large() const { return a; }
	U *small() const { return b; }
	template <class Emit>
	void multiply(Emit emit) {
		const bool left = constant(a, n), right = constant(b, m);
		if (left || right) return uniform(emit, left, right);
		center_inputs();
		auto tail = prefix();
		auto storage = fps_detail::allocate_fps_words(5 * (used + 16) + Kernel::table_size(len));
		auto y = transforms(storage.get());
		for (size_t i = 0; i < size;) {
			const size_t cnt = std::min((i < len ? std::min(size, len) : size) - i, block);
			if (i < len) {
				reconstruct(y, a, cnt);
				for (auto &p : y) p += cnt;
				if (i < excess) {
					for (size_t j = 0; j < std::min(excess - i, cnt); ++j) {
						const U v = tail[i + j];
						tail[i + j] = a[j] - v;
						a[j] = v;
					}
				}
			} else std::copy_n(tail.data() + (i - len), cnt, a);
			if (!correction.empty())
				for (size_t j = 0; j < cnt; ++j) a[j] += U(correction[i + j]) << 62;
			emit(a, cnt);
			i += cnt;
		}
	}
	template <class T>
	std::vector<T> values() {
		std::vector<T> result;
		result.reserve(size);
		multiply([&](const U *v, size_t count) { result.insert(result.end(), v, v + count); });
		return result;
	}
};
template <class T>
inline std::vector<T> blocked(const std::vector<T> &a, const std::vector<T> &b) {
	const size_t n = a.size(), m = b.size();
	const size_t len = std::max<size_t>(8192, (m <= 8192 ? 8 : 4) * std::bit_ceil(m)), stride = len + 16, step = len - m + 1;
	const size_t table = Kernel::table_size(len);
	auto storage = fps_detail::allocate_fps_words(2 * len + 5 * (2 * stride + table));
	W *tmp = storage.get() + 2 * len;
	auto *input = ::new (static_cast<void *>(storage.get())) U[len];
	const std::array<Kernel, 5> plans = [&]<size_t... I>(std::index_sequence<I...>) {
		return std::array{Kernel(primes[I], tmp + 10 * stride + I * table, len)...};
	}(std::make_index_sequence<5>{});
	Residues residues;
	for (unsigned i = 0; i < 5; ++i) {
		residues[i] = tmp + i * stride;
		tmp[i * stride + len] = tmp[(i + 5) * stride + len] = 0;
	}
	std::copy(b.begin(), b.end(), input);
	std::fill(input + m, input + len / 2, 0);
	for (unsigned i = 0; i < 5; ++i) {
		auto *other = reinterpret_cast<V *>(tmp + (i + 5) * stride);
		if (std::countr_zero(len) % 2 == 0) plans[i].split(input, other, len / 64);
		else plans[i].split_four(input, other, len / 32, false);
	}
	std::vector<T> result;
	result.reserve(n + m - 1);
	for (size_t j = 0; j < n; j += step) {
		const size_t take = std::min(n - j, step), count = take + m - 1;
		std::copy_n(a.data() + j, take, input);
		const bool full = take > len / 2;
		std::fill(input + take, input + (full ? len : len / 2), 0);
		for (unsigned i = 0; i < 5; ++i) {
			W *out = tmp + i * stride;
			auto *other = reinterpret_cast<V *>(tmp + (i + 5) * stride);
			if (j) plans[i].run<Mode::Reuse>(input, nullptr, out, other, len, full, false);
			else plans[i].run<Mode::Keep>(input, nullptr, out, other, len, full, false);
		}
		reconstruct(residues, input, count);
		const size_t overlap = j ? m - 1 : 0;
		for (size_t k = 0; k < overlap; ++k) result[j + k] += input[k];
		result.insert(result.end(), input + overlap, input + count);
	}
	return result;
}
}
#pragma GCC pop_options
#endif

#line 7 "convolution/convolution_mod_2_64.hpp"

namespace convolution_mod_2_64_detail {
using Word = std::uint32_t;
using Wide = std::uint64_t;
inline constexpr std::array<Word, 5> primes{998244353, 985661441, 943718401, 935329793, 918552577};
inline constexpr std::size_t max_length = std::size_t(1) << 22;
inline constexpr Wide unit = Wide(1) << 40;

template<std::size_t I>
inline constexpr Word scale = [] {
	constexpr auto p = primes[I];
	Wide x = 1;
	for (auto q : primes) if (q != p) x = x * q % p;
	return ntt_mod_detail::power<p>(x, p - 2);
}();

struct Crt {
	std::array<Wide, 5> place{}, reciprocal{};
	Wide modulus = 1;

	constexpr Crt() {
		for (std::size_t i = 0; i < primes.size(); ++i) {
			auto p = primes[i];
			modulus *= p;
			place[i] = 1;
			reciprocal[i] = unit / p + 1;
			for (auto q : primes) if (p != q) place[i] *= q;
		}
	}
};

inline constexpr Crt crt;
static_assert([] {
	constexpr int shift = 6;
	constexpr auto coefficient_bound = __uint128_t(max_length / 2) << (128 - shift * primes.size());
	__uint128_t modulus_lower_bound = 1;
	Wide error_bound = 0;
	for (auto p : primes) {
		modulus_lower_bound *= p >> shift;
		error_bound += p;
	}
	return coefficient_bound * 16 < modulus_lower_bound * 15 && error_bound * 16 < unit;
}());

template<class T, std::size_t... I>
auto products(const std::vector<T> &a, const std::vector<T> &b, std::index_sequence<I...>) {
	using Backend = convolution_mod_detail::FullBackend;
	auto storage = Backend::workspace<primes[I]...>(a.size(), b.size());
	return std::array{convolution_mod_detail::multiply_as<Backend, primes[I], convolution_mod_detail::ntt_root<primes[I]>()>(
		a, b, scale<I>, storage.get())...};
}

template<std::unsigned_integral T> requires (std::numeric_limits<T>::digits == 64)
std::vector<T> convolution_mod_2_64(const std::vector<T> &a, const std::vector<T> &b) {
	if (a.empty() || b.empty()) return {};
	const std::size_t length = a.size() + b.size() - 1;
	assert(length <= max_length);
	if (std::min(a.size(), b.size()) <= 64) {
		const auto &small = a.size() <= b.size() ? a : b;
		const auto &large = a.size() <= b.size() ? b : a;
		std::vector<T> result(length);
		for (std::size_t i = 0; i < small.size(); ++i)
			for (std::size_t j = 0; j < large.size(); ++j) result[i + j] += small[i] * large[j];
		return result;
	}
#if CP_GCC_LINUX64
	if (__builtin_cpu_supports("avx2")) {
		if (ntt_u64_detail::Product::fits(a.size(), b.size())) {
			ntt_u64_detail::Product product(a.size(), b.size());
			std::copy(a.begin(), a.end(), a.size() >= b.size() ? product.large() : product.small());
			std::copy(b.begin(), b.end(), a.size() >= b.size() ? product.small() : product.large());
			return product.values<T>();
		}
		const auto &large = a.size() >= b.size() ? a : b;
		const auto &small = a.size() >= b.size() ? b : a;
		if (large.size() >= 4096 && small.size() <= 65536 && large.size() >= 8 * small.size())
			return ntt_u64_detail::blocked(large, small);
	}
#endif
	auto residues = products(a, b, std::make_index_sequence<primes.size()>{});
	std::vector<T> result(length);
	for (std::size_t k = 0; k < length; ++k) {
		Wide sum = 0, quotient = 0;
		for (std::size_t i = 0; i < primes.size(); ++i) {
			sum += residues[i][k] * crt.place[i];
			quotient += residues[i][k] * crt.reciprocal[i];
		}
		result[k] = sum - (quotient / unit) * crt.modulus;
	}
	return result;
}
}

using convolution_mod_2_64_detail::convolution_mod_2_64;


#line 1 "components/fast_io_u64.hpp"


#line 1 "components/fast_io_residue_input.hpp"


#line 1 "components/fast_io_bulk.hpp"



#line 5 "components/fast_io_bulk.hpp"

#line 1 "components/fast_io_output.hpp"



#line 1 "components/fast_io.hpp"



#line 8 "components/fast_io.hpp"
#include <charconv>
#line 11 "components/fast_io.hpp"
#include <cstdio>
#line 14 "components/fast_io.hpp"
#include <stdexcept>
#include <string>
#include <string_view>
#line 18 "components/fast_io.hpp"
#if defined(__unix__) || defined(__APPLE__)
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

namespace fast_io_detail { struct BulkInput; struct BulkOutput; }

class FastInput {
	using byte = unsigned char;
	friend struct fast_io_detail::BulkInput;
	static constexpr std::size_t cap = 1 << 16;
	FILE *file = nullptr;
	std::unique_ptr<char[]> buf;
	const char *current = "", *end = current;
	std::string scratch;
	char local[64];
	void *map = nullptr;
	std::size_t mapped = 0;
	bool refill() {
		if (!file) return false;
		auto n = std::fread(buf.get(), 1, cap, file);
		current = buf.get();
		end = current + n;
		return n;
	}
	bool skip() {
		do {
			while (current != end && byte(*current) <= ' ') ++current;
			if (current != end) return true;
		} while (refill());
		return false;
	}
	static const char *scan(const char *p, const char *end) {
		while (end - p >= 8) {
			std::uint64_t x;
			std::memcpy(&x, p, 8);
			const auto mask = (x - 0x2121212121212121ULL) & ~x & 0x8080808080808080ULL;
			if (mask) {
				if constexpr (std::endian::native == std::endian::little) return p + std::countr_zero(mask) / 8;
				break;
			}
			p += 8;
		}
		while (p != end && byte(*p) > ' ') ++p;
		return p;
	}
public:
	explicit FastInput(FILE *input = stdin) {
#if defined(__unix__) || defined(__APPLE__)
		struct stat st;
		int fd = fileno(input);
		auto offset = ftello(input);
		if (fd >= 0 && offset >= 0 && !fstat(fd, &st) && S_ISREG(st.st_mode) && st.st_size > offset) {
			auto n = st.st_size - offset;
			if (n <= 16384) {
				if (n > off_t(sizeof local)) buf.reset(new char[n]);
				char *p = buf ? buf.get() : local;
				if (pread(fd, p, n, offset) == n) {
					current = p;
					end = p + n;
					return;
				}
			}
			mapped = st.st_size;
			map = mmap(nullptr, mapped, PROT_READ, MAP_PRIVATE, fd, 0);
			if (map != MAP_FAILED) {
				current = static_cast<const char *>(map) + offset;
				end = current + n;
				return;
			}
			map = nullptr;
		}
#endif
		file = input;
		buf.reset(new char[cap]);
	}
	explicit FastInput(std::string_view input) : current(input.empty() ? "" : input.data()), end(current + input.size()) {}
	FastInput(const FastInput &) = delete;
	FastInput &operator=(const FastInput &) = delete;
	~FastInput() {
#if defined(__unix__) || defined(__APPLE__)
		if (map) munmap(map, mapped);
#endif
	}
	std::string_view token() {
		if (!skip()) return {};
		const char *begin = current;
		current = scan(current, end);
		if (current != end || !file) return {begin, std::size_t(current - begin)};
		scratch.assign(begin, end);
		while (refill()) {
			current = scan(current, end);
			scratch.append(buf.get(), current - buf.get());
			if (current != end) break;
		}
		return scratch;
	}
	template <class T>
	bool read(T &value) {
		if constexpr (std::is_integral_v<T> && !std::is_same_v<T, bool>) {
			if (!skip()) return false;
			if constexpr (std::is_unsigned_v<T> && sizeof(T) == 4 && std::endian::native == std::endian::little) {
				if (end - current >= 11) {
					std::uint64_t x;
					std::memcpy(&x, current, 8);
					if (!(((x + 0x4646464646464646ULL) | (x - 0x3030303030303030ULL)) & 0x8080808080808080ULL)) {
						x &= 0x0f0f0f0f0f0f0f0fULL;
						x = (x * 10 + (x >> 8)) & 0x00ff00ff00ff00ffULL;
						x = (x * 100 + (x >> 16)) & 0x0000ffff0000ffffULL;
						std::uint64_t v = std::uint32_t(x * 10000 + (x >> 32));
						int n = 8;
						for (; n < 10 && byte(current[n]) - unsigned('0') < 10; ++n)
							v = v * 10 + (current[n] - '0');
						if (byte(current[n]) <= ' ' && v <= 0xffffffffULL) {
							current += n;
							value = T(v);
							return true;
						}
					}
				}
			}
			T v{};
			auto result = std::from_chars(current, end, v);
			if (result.ec == std::errc{} && (result.ptr != end ? byte(*result.ptr) <= ' ' : !file)) {
				current = result.ptr;
				value = v;
				return true;
			}
		}
		auto s = token();
		if (s.empty()) return false;
		if constexpr (std::is_same_v<T, bool>) {
			assert(s == "0" || s == "1");
			value = s[0] == '1';
		} else if constexpr (std::is_integral_v<T>) {
			auto result = std::from_chars(s.data(), s.data() + s.size(), value);
			assert(result.ec == std::errc{} && result.ptr == s.data() + s.size());
			(void)result;
		} else value = T(s);
		return true;
	}
};

class FastOutput {
	friend struct fast_io_detail::BulkOutput;
	inline static constexpr auto quads = [] {
		std::array<std::array<char, 4>, 10000> table{};
		for (int i = 0; i < 10000; ++i)
			table[i] = {char('0' + i / 1000), char('0' + i / 100 % 10), char('0' + i / 10 % 10), char('0' + i % 10)};
		return table;
	}();
	FILE *file;
	char local[128], *data = local;
	std::unique_ptr<char[]> heap;
	std::size_t cap = sizeof local, length = 0;
	char *reserve(std::size_t n) {
		if (n > cap - length) [[unlikely]] {
			if ((heap || n > 65536 - length) && !flush()) throw std::runtime_error("output failed");
			if (!heap || n > cap) {
				auto size = std::max(n, heap ? 2 * cap : std::size_t(65536) << (n > 65536));
				heap.reset(new char[size]);
				cap = size;
				if (length) std::memcpy(heap.get(), local, length);
				data = heap.get();
			}
		}
		return data + length;
	}

public:
	explicit FastOutput(FILE *output = stdout) : file(output) {}
	FastOutput(const FastOutput &) = delete;
	FastOutput &operator=(const FastOutput &) = delete;
	~FastOutput() { flush(); }
	bool flush() {
		std::size_t offset = 0;
		while (offset < length) {
			auto n = std::fwrite(data + offset, 1, length - offset, file);
			if (!n) {
				std::memmove(data, data + offset, length - offset);
				length -= offset;
				return false;
			}
			offset += n;
		}
		length = 0;
		return std::fflush(file) == 0;
	}
	void write(char c) { *reserve(1) = c; ++length; }
	void write(__uint128_t value) {
		if (value <= UINT64_MAX) return write(std::uint64_t(value));
		write(value / 10000);
		write(std::string_view(quads[value % 10000].data(), 4));
	}
	void write(__int128_t value) {
		__uint128_t mag = __uint128_t(value);
		if (value < 0) write('-'), mag = 0 - mag;
		write(mag);
	}
	void write(std::string_view s) {
		char *out = reserve(s.size());
		if (!s.empty()) std::memcpy(out, s.data(), s.size());
		length += s.size();
	}
	template <class T> requires std::is_integral_v<T>
	void write(T value) {
		char *out = reserve(32);
		if constexpr (std::is_same_v<T, bool>) *out = '0' + value, ++length;
		else if constexpr (std::is_unsigned_v<T> && sizeof(T) == 4) {
			char *p = out;
			if (value >= 100000000) {
				auto high = value / 100000000, low = value % 100000000;
				p = std::to_chars(p, p + 2, high).ptr;
				std::memcpy(p, quads[low / 10000].data(), 4);
				std::memcpy(p + 4, quads[low % 10000].data(), 4);
				p += 8;
			} else if (value >= 10000) {
				p = std::to_chars(p, p + 4, value / 10000).ptr;
				std::memcpy(p, quads[value % 10000].data(), 4);
				p += 4;
			} else p = std::to_chars(p, p + 4, value).ptr;
			length += p - out;
		} else length += std::to_chars(out, out + 32, value).ptr - out;
	}
	template <class T> requires requires(const T &value, char *out) { value.decimal_capacity(); value.to_chars(out); }
	void write(const T &value) {
		char *out = reserve(value.decimal_capacity());
		length += value.to_chars(out) - out;
	}
	template <class T>
	void println(const T &value) { write(value); write('\n'); }
};


#line 7 "components/fast_io_output.hpp"

namespace fast_io_detail {
struct BulkOutput {
	static char *small(char *out, std::uint32_t value) {
		unsigned n = 1 + (value >= 10) + (value >= 100) + (value >= 1000);
		if constexpr (std::endian::native == std::endian::little) {
			std::uint32_t word;
			std::memcpy(&word, FastOutput::quads[value].data(), 4);
			word >>= (4 - n) * 8;
			std::memcpy(out, &word, 4);
		} else std::memcpy(out, FastOutput::quads[value].data() + 4 - n, n);
		return out + n;
	}
	static char *number(char *out, std::uint32_t value) {
		if (value >= 100000000) {
			out = small(out, value / 100000000);
			value %= 100000000;
			std::memcpy(out, FastOutput::quads[value / 10000].data(), 4);
			std::memcpy(out + 4, FastOutput::quads[value % 10000].data(), 4);
			return out + 8;
		}
		if (value >= 10000) {
			out = small(out, value / 10000);
			std::memcpy(out, FastOutput::quads[value % 10000].data(), 4);
			return out + 4;
		}
		return small(out, value);
	}
	template<std::size_t Fields, class Read>
#if defined(__GNUC__) || defined(__clang__)
	[[gnu::noinline]]
#endif
	static void records(FastOutput &out, std::size_t count, Read read) {
		constexpr auto bytes = 11 * Fields;
		constexpr auto block = std::max<std::size_t>(1, (1 << 16) / bytes);
		for (std::size_t base = 0; base < count;) {
			const auto n = std::min(count - base, block);
			char *begin = out.reserve(n * bytes), *p = begin;
			for (std::size_t i = 0; i < n; ++i) {
				auto values = read(base + i);
				for (std::size_t j = 0; j < Fields; ++j) {
					p = number(p, std::uint32_t(values[j]));
					*p++ = j + 1 == Fields ? '\n' : ' ';
				}
			}
			out.length += p - begin;
			base += n;
		}
	}
	static void write(FastOutput &out, std::string_view text) {
		if (text.size() <= (1 << 16)) return out.write(text);
		if (out.length && !out.flush()) throw std::runtime_error("output failed");
		std::size_t done = 0;
		while (done < text.size()) {
			const auto written = std::fwrite(text.data() + done, 1, text.size() - done, out.file);
			if (!written) throw std::runtime_error("output failed");
			done += written;
		}
	}
};

}

template<std::size_t Fields, class Read>
void write_unsigned_records(FastOutput &output, std::size_t count, Read read) {
	static_assert(Fields > 0 && Fields <= std::numeric_limits<std::size_t>::max() / 11);
	fast_io_detail::BulkOutput::records<Fields>(output, count, std::move(read));
}


#line 8 "components/fast_io_bulk.hpp"
#include <span>
#line 10 "components/fast_io_bulk.hpp"

#if CP_GCC_LINUX64
#include <immintrin.h>
#pragma GCC push_options
_Pragma("GCC target(\"avx2\")")
#pragma GCC optimize("O3")
namespace fast_io_detail {
struct BulkInput {
	alignas(32) static inline constexpr auto rows = [] {
		std::array<std::array<unsigned char, 16>, 11> r{};
		for (int n = 0; n <= 10; ++n)
			for (int i = 0; i < 16; ++i) r[n][i] = i < 16 - n ? 128 : i - (16 - n);
		return r;
	}();
	static constexpr std::size_t kChunk = 1 << 17, kCapacity = kChunk / 4 + 66;

	static unsigned separators(__m256i bytes) {
		return unsigned(_mm256_movemask_epi8(_mm256_cmpeq_epi8(_mm256_max_epu8(bytes, _mm256_set1_epi8(' ')), _mm256_set1_epi8(' '))));
	}

	template <bool Signed = false>
	[[gnu::always_inline]] static __m256i two(const char *&p, __m256i &invalid, unsigned *signs = nullptr) {
		const auto bytes = _mm256_loadu_si256(reinterpret_cast<const __m256i *>(p));
		const unsigned sep = separators(bytes), a = std::countr_zero(sep), b = std::countr_zero(sep & (sep - 1));
		unsigned n0 = 0, n1 = 0;
		if constexpr (Signed) {
			if (a < 1 || a > 11 || b <= a + 1 || b - a - 1 > 11) [[unlikely]] {
				invalid = _mm256_set1_epi32(-1);
				p += std::min(b + 1, 32u);
				*signs = 0;
				return _mm256_setzero_si256();
			}
			n0 = p[0] == '-', n1 = p[a + 1] == '-';
			*signs = n0 | (n1 << 1);
		}
		if (a < n0 + 1 || a - n0 > 10 || b <= a + n1 + 1 || b - a - n1 - 1 > 10) [[unlikely]] {
			invalid = _mm256_set1_epi32(-1);
			p += std::min(b + 1, 32u);
			return _mm256_setzero_si256();
		}
		auto window = bytes;
		if constexpr (Signed) window = _mm256_set_m128i(_mm_loadu_si128(reinterpret_cast<const __m128i *>(p + a + 1 + n1)), _mm_loadu_si128(reinterpret_cast<const __m128i *>(p + n0)));
		else window = _mm256_inserti128_si256(bytes, _mm_loadu_si128(reinterpret_cast<const __m128i *>(p + a + 1)), 1);
		const auto control = _mm256_set_m128i(_mm_loadu_si128(reinterpret_cast<const __m128i *>(rows[b - a - n1 - 1].data())),
			_mm_loadu_si128(reinterpret_cast<const __m128i *>(rows[a - n0].data())));
		const auto digits = _mm256_shuffle_epi8(_mm256_sub_epi8(window, _mm256_set1_epi8('0')), control);
		invalid = _mm256_or_si256(invalid, _mm256_subs_epu8(digits, _mm256_set1_epi8(9)));
		p += b + 1;
		return _mm256_madd_epi16(_mm256_maddubs_epi16(digits, _mm256_set1_epi16(0x010a)), _mm256_set1_epi32(0x00010064));
	}

	template <bool Signed = false>
	static std::uint32_t one(const char *&p, bool &bad) {
		bool negative = false;
		if constexpr (Signed) negative = *p == '-', p += negative;
		const auto bytes = _mm_loadu_si128(reinterpret_cast<const __m128i *>(p));
		const auto spaces = _mm_cmpeq_epi8(_mm_max_epu8(bytes, _mm_set1_epi8(' ')), _mm_set1_epi8(' '));
		const unsigned n = std::countr_zero(unsigned(_mm_movemask_epi8(spaces)) | 0x10000u);
		if (n < 1 || n > 10) [[unlikely]] {
			bad = true;
			p += std::min(n + 1, 16u);
			return 0;
		}
		const auto digits = _mm_shuffle_epi8(_mm_sub_epi8(bytes, _mm_set1_epi8('0')),
			_mm_loadu_si128(reinterpret_cast<const __m128i *>(rows[n].data())));
		const auto invalid = _mm_subs_epu8(digits, _mm_set1_epi8(9));
		bad |= !_mm_testz_si128(invalid, invalid);
		const auto groups = _mm_madd_epi16(_mm_maddubs_epi16(digits, _mm_set1_epi16(0x010a)), _mm_set1_epi32(0x00010064));
		const auto halves = _mm_madd_epi16(_mm_packus_epi32(groups, groups), _mm_set1_epi32(0x00012710));
		const std::uint64_t value = std::uint64_t(unsigned(_mm_cvtsi128_si32(halves))) * 100000000 + unsigned(_mm_extract_epi32(halves, 1));
		if constexpr (Signed) bad |= value > 2147483647ULL + negative;
		else bad |= value > 0xffffffffULL;
		p += n + 1;
		return negative ? 0u - std::uint32_t(value) : std::uint32_t(value);
	}

	static const char *after_separator(const char *p) {
		const unsigned mask = separators(_mm256_loadu_si256(reinterpret_cast<const __m256i *>(p)));
		return mask ? p + std::countr_zero(mask) + 1 : nullptr;
	}

	template <bool Signed = false>
	static std::size_t lockstep(const char *(&streams)[4], const char *const (&end)[4], unsigned *const (&out)[4], __m256i &invalid) {
		const char *p[4] = {streams[0], streams[1], streams[2], streams[3]};
		std::size_t done = 0;
		for (;;) {
			std::ptrdiff_t left = end[0] - p[0];
			for (int k = 1; k < 4; ++k) left = std::min(left, end[k] - p[k]);
			const auto steps = std::min(left / 33, std::ptrdiff_t((kCapacity - done) / 2));
			if (steps <= 0) break;
			for (auto j = steps; j; --j, done += 2) {
				unsigned signs0 = 0, signs1 = 0, signs2 = 0, signs3 = 0;
				const auto g0 = two<Signed>(p[0], invalid, &signs0), g1 = two<Signed>(p[1], invalid, &signs1), g2 = two<Signed>(p[2], invalid, &signs2), g3 = two<Signed>(p[3], invalid, &signs3);
				const auto k = _mm256_set1_epi32(0x00012710);
				const auto h01 = _mm256_castsi256_ps(_mm256_madd_epi16(_mm256_packus_epi32(g0, g1), k));
				const auto h23 = _mm256_castsi256_ps(_mm256_madd_epi16(_mm256_packus_epi32(g2, g3), k));
				const auto high = _mm256_castps_si256(_mm256_shuffle_ps(h01, h23, 0x88));
				const auto low = _mm256_castps_si256(_mm256_shuffle_ps(h01, h23, 0xdd));
				auto max_high = _mm256_set1_epi32(42), max_low = _mm256_set1_epi32(94967295);
				auto signs = _mm256_setzero_si256();
				if constexpr (Signed) {
					signs = _mm256_setr_epi32(signs0 & 1, signs1 & 1, signs2 & 1, signs3 & 1, signs0 >> 1, signs1 >> 1, signs2 >> 1, signs3 >> 1);
					max_high = _mm256_set1_epi32(21), max_low = _mm256_add_epi32(_mm256_set1_epi32(47483647), signs);
				}
				const auto overflow = _mm256_or_si256(_mm256_cmpgt_epi32(high, max_high),
					_mm256_and_si256(_mm256_cmpeq_epi32(high, max_high), _mm256_cmpgt_epi32(low, max_low)));
				invalid = _mm256_or_si256(invalid, overflow);
				auto value = _mm256_add_epi32(_mm256_mullo_epi32(high, _mm256_set1_epi32(100000000)), low);
				if constexpr (Signed) {
					const auto mask = _mm256_sub_epi32(_mm256_setzero_si256(), signs);
					value = _mm256_sub_epi32(_mm256_xor_si256(value, mask), mask);
				}
				const auto q = _mm256_permutevar8x32_epi32(value, _mm256_setr_epi32(0, 4, 1, 5, 2, 6, 3, 7));
				const auto q01 = _mm256_castsi256_si128(q), q23 = _mm256_extracti128_si256(q, 1);
				_mm_storel_epi64(reinterpret_cast<__m128i *>(out[0] + done), q01);
				_mm_storeh_pd(reinterpret_cast<double *>(out[1] + done), _mm_castsi128_pd(q01));
				_mm_storel_epi64(reinterpret_cast<__m128i *>(out[2] + done), q23);
				_mm_storeh_pd(reinterpret_cast<double *>(out[3] + done), _mm_castsi128_pd(q23));
			}
		}
		for (int k = 0; k < 4; ++k) streams[k] = p[k];
		return done;
	}

	template <bool Signed = false, class Emit>
	static std::size_t chunk_blocks(const char *&p, const char *limit, std::size_t count, unsigned *const (&out)[4], Emit &&emit) {
		const auto bytes = std::min({kChunk, 2 * (count - 32), std::size_t(limit - p) - 64}) & ~std::size_t(3);
		const std::size_t stream = bytes / 4;
		const char *p1 = after_separator(p + stream), *p2 = after_separator(p + 2 * stream);
		const char *p3 = after_separator(p + 3 * stream), *last = after_separator(p + bytes);
		if (!p1 || !p2 || !p3 || !last) return 0;
		const char *s[4] = {p, p1, p2, p3}, *const end[4] = {p1, p2, p3, last};
		auto invalid = _mm256_setzero_si256();
		const auto done = lockstep<Signed>(s, end, out, invalid);
		bool bad = !_mm256_testz_si256(invalid, invalid);
		std::size_t n[4];
		for (int k = 0; k < 4; ++k) {
			n[k] = done;
			while (s[k] < end[k] && n[k] < kCapacity) out[k][n[k]++] = one<Signed>(s[k], bad);
			bad |= s[k] != end[k];
		}
		const auto parsed = n[0] + n[1] + n[2] + n[3];
		if (bad || parsed > count) return 0;
		for (int k = 0; k < 4; ++k) emit(out[k], n[k]);
		p = last;
		return parsed;
	}

	static std::size_t chunk(const char *&p, const char *limit, unsigned *dst, std::size_t count, unsigned *scratch) {
		unsigned *const out[4] = {dst, scratch, scratch + kCapacity, scratch + 2 * kCapacity};
		bool first = true;
		unsigned *next = dst;
		return chunk_blocks(p, limit, count, out, [&](const unsigned *values, std::size_t n) {
			if (!first) std::memcpy(next, values, n * sizeof(unsigned));
			first = false;
			next += n;
		});
	}

	template <bool Signed = false, class Emit>
	static void read_blocks(FastInput &in, std::size_t count, Emit emit) {
		std::unique_ptr<unsigned[]> scratch;
		std::size_t done = 0;
		bool chunks = true;
		while (done < count) {
			const char *p = in.current;
			while (p != in.end && static_cast<unsigned char>(*p) <= ' ') ++p;
			while (chunks && count - done >= 1024 && in.end - p >= 1088) {
				const auto stride = std::min(kCapacity, count / 4 * 2 + 66);
				if (!scratch) scratch = std::make_unique_for_overwrite<unsigned[]>(4 * stride);
				unsigned *const out[4] = {scratch.get(), scratch.get() + stride, scratch.get() + 2 * stride, scratch.get() + 3 * stride};
				const auto parsed = chunk_blocks<Signed>(p, in.end, count - done, out, emit);
				if (!parsed) {
					chunks = false;
					break;
				}
				done += parsed;
			}
			unsigned tail[64];
			std::size_t used = 0;
			while (!Signed && done + 2 <= count && in.end - p >= 32) {
				const char *next = p;
				auto invalid = _mm256_setzero_si256();
				const auto groups = two(next, invalid);
				if (!_mm256_testz_si256(invalid, invalid)) break;
				const auto halves = _mm256_madd_epi16(_mm256_packus_epi32(groups, groups), _mm256_set1_epi32(0x00012710));
				const unsigned h0 = _mm256_extract_epi32(halves, 0), l0 = _mm256_extract_epi32(halves, 1);
				const unsigned h1 = _mm256_extract_epi32(halves, 4), l1 = _mm256_extract_epi32(halves, 5);
				if (h0 > 42 || (h0 == 42 && l0 > 94967295) || h1 > 42 || (h1 == 42 && l1 > 94967295)) break;
				tail[used++] = h0 * 100000000 + l0;
				tail[used++] = h1 * 100000000 + l1;
				if (used == 64) {
					emit(tail, used);
					used = 0;
				}
				done += 2;
				p = next;
			}
			if (used) emit(tail, used);
			in.current = p;
			if (done < count) {
				std::conditional_t<Signed, std::int32_t, unsigned> value = 0;
				in.read(value);
				emit(reinterpret_cast<unsigned *>(&value), 1);
				++done;
			}
		}
	}

	static void read(FastInput &in, unsigned *out, std::size_t count) {
		read_blocks(in, count, [&](const unsigned *values, std::size_t n) {
			std::memcpy(out, values, n * sizeof(unsigned));
			out += n;
		});
	}

};
}
#pragma GCC pop_options
#endif


namespace fast_io_detail {
#if CP_GCC_LINUX64
inline bool bulk_available() {
#if defined(__AVX2__)
	return true;
#else
	return __builtin_cpu_supports("avx2");
#endif
}
#endif
template <class Emit, class T, std::size_t... I>
void emit_record(Emit &emit, const T *values, std::index_sequence<I...>) {
	emit(values[I]...);
}
}

template <class Emit>
void read_unsigned_blocks(FastInput &input, std::size_t count, Emit emit) {
#if CP_GCC_LINUX64
	if (fast_io_detail::bulk_available()) {
		fast_io_detail::BulkInput::read_blocks(input, count, emit);
		return;
	}
#endif
	std::uint32_t values[64];
	while (count) {
		const auto n = std::min<std::size_t>(count, 64);
		for (std::size_t i = 0; i < n; ++i) input.read(values[i]);
		emit(values, n);
		count -= n;
	}
}

inline void read_unsigned(FastInput &input, std::span<std::uint32_t> out) {
	read_unsigned_blocks(input, out.size(), [&](const std::uint32_t *values, std::size_t count) {
		std::memcpy(out.data(), values, count * sizeof(std::uint32_t));
		out = out.subspan(count);
	});
}

template <std::size_t Fields, class Emit>
void read_unsigned_records(FastInput &input, std::size_t count, Emit emit) {
	static_assert(Fields > 0);
	if (count > std::numeric_limits<std::size_t>::max() / Fields) throw std::length_error("input size");
	std::array<std::uint32_t, Fields> pending;
	std::size_t used = 0;
	constexpr auto indices = std::make_index_sequence<Fields>();
	read_unsigned_blocks(input, count * Fields, [&](const std::uint32_t *values, std::size_t n) {
		std::size_t i = 0;
		if (used) {
			while (used < Fields && i < n) pending[used++] = values[i++];
			if (used == Fields) {
				fast_io_detail::emit_record(emit, pending.data(), indices);
				used = 0;
			}
		}
		for (; i < n && n - i >= Fields; i += Fields) fast_io_detail::emit_record(emit, values + i, indices);
		while (i < n) pending[used++] = values[i++];
	});
}

template <class Emit>
void read_signed_blocks(FastInput &input, std::size_t count, Emit emit) {
#if CP_GCC_LINUX64
	if (fast_io_detail::bulk_available()) {
		fast_io_detail::BulkInput::read_blocks<true>(input, count, [&](const unsigned *values, std::size_t n) {
			emit(reinterpret_cast<const std::int32_t *>(values), n);
		});
		return;
	}
#endif
	std::int32_t values[64];
	while (count) {
		const auto n = std::min<std::size_t>(count, 64);
		for (std::size_t i = 0; i < n; ++i) input.read(values[i]);
		emit(values, n);
		count -= n;
	}
}

template <std::size_t Fields, class Emit>
void read_signed_records(FastInput &input, std::size_t count, Emit emit) {
	static_assert(Fields > 0);
	if (count > std::numeric_limits<std::size_t>::max() / Fields) throw std::length_error("input size");
	std::array<std::int32_t, Fields> pending;
	std::size_t used = 0;
	constexpr auto indices = std::make_index_sequence<Fields>();
	read_signed_blocks(input, count * Fields, [&](const std::int32_t *values, std::size_t n) {
		std::size_t i = 0;
		if (used) {
			while (used < Fields && i < n) pending[used++] = values[i++];
			if (used == Fields) {
				fast_io_detail::emit_record(emit, pending.data(), indices);
				used = 0;
			}
		}
		for (; i < n && n - i >= Fields; i += Fields) fast_io_detail::emit_record(emit, values + i, indices);
		while (i < n) pending[used++] = values[i++];
	});
}


#line 4 "components/fast_io_residue_input.hpp"
#include <optional>
namespace fast_io_detail {
#if CP_GCC_LINUX64
#pragma GCC push_options
_Pragma("GCC target(\"avx2\")")
#pragma GCC optimize("O3")
struct ResidueParser {
	struct alignas(32) Shuffle {
		std::array<signed char, 32> first, second;
	};
	static constexpr auto slot = [](unsigned mask) { return mask * 3718277101u >> 24; };
	static inline constexpr auto table = [] {
		struct {
			Shuffle controls[256];
			std::uint64_t keys[256];
		} t{};
		for (auto &key : t.keys) key = ~std::uint64_t(0);
		for (int i = 0; i < 81; ++i) {
			Shuffle row;
			row.first.fill(-1);
			row.second.fill(-1);
			std::uint64_t mask = 0;
			int start = 0, code = i;
			for (int j = 0; j < 4; ++j, code /= 3) {
				const int n = 7 + code % 3;
				auto &v = j % 2 ? row.second : row.first;
				for (int k = 0; k < n; ++k) v[16 * (1 + j / 2) - n + k] = start + k - 8 * j;
				mask |= 1ULL << (start + n);
				start += n + 1;
			}
			const auto index = slot(unsigned(mask >> 8));
			assert(t.keys[index] == ~std::uint64_t(0));
			t.keys[index] = mask;
			t.controls[index] = row;
		}
		return t;
	}();
	static __m256i load(const char *p) { return _mm256_loadu_si256(reinterpret_cast<const __m256i *>(p)); }
	static __m256i digits(const char *p) { return _mm256_sub_epi8(load(p), _mm256_set1_epi8('0')); }
	static unsigned separators(__m256i values) { return _mm256_movemask_epi8(values); }
	static __m256i groups(__m256i bytes, const std::array<signed char, 32> &row) {
		const auto order = _mm256_load_si256(reinterpret_cast<const __m256i *>(row.data()));
		const auto v = _mm256_shuffle_epi8(bytes, order);
		return _mm256_madd_epi16(_mm256_maddubs_epi16(v, _mm256_set1_epi16(0x010a)), _mm256_set1_epi32(0x00010064));
	}
	static __m256 halves(__m256i a, __m256i b, const Shuffle &row) {
		const auto pairs = _mm256_packus_epi32(groups(a, row.first), groups(b, row.second));
		return _mm256_castsi256_ps(_mm256_madd_epi16(pairs, _mm256_set1_epi32(0x00012710)));
	}
	static __m256i join(__m256 x, __m256 y) {
		const auto high = _mm256_castps_si256(_mm256_shuffle_ps(x, y, 0x88));
		const auto low = _mm256_castps_si256(_mm256_shuffle_ps(x, y, 0xdd));
		const auto values = _mm256_add_epi32(_mm256_mullo_epi32(high, _mm256_set1_epi32(100000000)), low);
		return _mm256_permute4x64_epi64(values, 0xd8);
	}
	static bool nine(const char *p, unsigned *out) {
		const auto a = digits(p), b = digits(p + 8), c = digits(p + 40), d = digits(p + 48);
		constexpr unsigned m0 = (1u << 9) | (1u << 19) | (1u << 29), m1 = (m0 >> 8) | (1u << 31);
		constexpr auto &row = table.controls[slot(m1)];
		const auto bad = (separators(a) ^ m0) | (separators(b) ^ m1) | (separators(c) ^ m0) | (separators(d) ^ m1);
		if (bad) return false;
		_mm256_storeu_si256(reinterpret_cast<__m256i *>(out), join(halves(a, b, row), halves(c, d, row)));
		return true;
	}
	static bool one(const char *p, unsigned *out) {
		const auto bytes = digits(p);
		if (separators(bytes) != 0xaaaaaaaa) return false;
		const auto values = _mm256_and_si256(bytes, _mm256_set1_epi16(15));
		_mm256_storeu_si256(reinterpret_cast<__m256i *>(out), _mm256_cvtepu16_epi32(_mm256_castsi256_si128(values)));
		_mm256_storeu_si256(reinterpret_cast<__m256i *>(out + 8), _mm256_cvtepu16_epi32(_mm256_extracti128_si256(values, 1)));
		return true;
	}
#if defined(__AVX512VBMI__) && defined(__AVX512VL__) && defined(__AVX512BW__) && defined(__BMI2__)
	static constexpr int batch = 6;
	static constexpr auto slot_six = [](std::uint64_t mask) { return mask * 11727473301560882149ULL >> 56; };
	struct alignas(64) Entry {
		unsigned char order[56];
		std::uint64_t key;
	};
	static inline constexpr auto table_six = [] {
		std::array<Entry, 256> a{};
		for (auto &entry : a) entry.key = ~std::uint64_t(0);
		for (int i = 0; i < 729; ++i) {
			Entry row{};
			int at = 0;
			for (int j = 0, z = i; j < 6; ++j, z /= 3) {
				const int n = 7 + z % 3;
				for (int k = 0; k < 8; ++k) row.order[8 * j + k] = n + k < 8 ? at + n : at + n + k - 8;
				row.order[48 + j] = n == 9 ? at : at + n;
				at += n;
				row.key |= 1ULL << at++;
			}
			auto &entry = a[slot_six(row.key)];
			if (entry.key == ~std::uint64_t(0) || entry.key < row.key) entry = row;
		}
		return a;
	}();
#if defined(__AVX512VBMI2__)
	static bool mixed(const char *p, const char *limit, std::size_t count) {
		int short_fields = 0;
		constexpr int sample = 16;
		const auto gap = std::min<std::size_t>((limit - p - 64) / (sample - 1), count / sample * 4);
		for (int i = 0; i < sample; ++i) {
			const auto x = _mm512_cmplt_epi8_mask(_mm512_loadu_si512(p + gap * i), _mm512_set1_epi8('0'));
			short_fields += std::popcount((x >> 10) & ~(x | (x >> 1)));
		}
		return short_fields >= 4;
	}
	[[gnu::always_inline]] static __m512i varied_six(__m512i bytes, std::uint64_t spaces, std::uint64_t &mismatch) {
		static constexpr auto layout = [] {
			struct alignas(64) Layout { signed char index[64], last[64], prev[64], shift[64]; };
			Layout t{};
			for (int i = 0; i < 64; ++i) {
				const int j = i < 48 ? i / 8 : i % 6;
				t.index[i] = i;
				t.last[i] = j;
				t.prev[i] = j - 1;
				t.shift[i] = i < 48 ? i % 8 - 8 : i < 54 ? -9 : -2;
			}
			return t;
		}();
		const auto ends = _mm512_mask_compress_epi8(_mm512_set1_epi8(-1), spaces, _mm512_load_si512(layout.index));
		const auto last = _mm512_permutexvar_epi8(_mm512_load_si512(layout.last), ends);
		const auto prev = _mm512_permutexvar_epi8(_mm512_load_si512(layout.prev), ends);
		const auto order = _mm512_add_epi8(last, _mm512_load_si512(layout.shift));
		mismatch |= _mm512_cmpgt_epu8_mask(_mm512_sub_epi8(order, prev), _mm512_set1_epi8(8)) & (63ULL << 54);
		return _mm512_maskz_permutexvar_epi8(_mm512_cmpgt_epi8_mask(order, prev), order, _mm512_sub_epi8(bytes, _mm512_set1_epi8('0')));
	}
#endif
	template <bool Flexible>
	[[gnu::always_inline]] static __m256i six(const char *&p, std::uint64_t &mismatch) {
		const auto bytes = _mm512_loadu_si512(p);
		const auto spaces = _mm512_cmplt_epi8_mask(bytes, _mm512_set1_epi8('0'));
		const auto end = _pdep_u64(32, spaces);
		const auto mask = (end ^ (end - 1)) & spaces;
		const auto &entry = table_six[slot_six(mask)];
		p += std::countr_zero(end) + 1;
		__m512i z;
#if defined(__AVX512VBMI2__)
		if (Flexible || entry.key != mask) [[unlikely]] z = varied_six(bytes, spaces, mismatch);
		else
#else
		mismatch |= entry.key ^ mask;
#endif
			z = _mm512_permutexvar_epi8(_mm512_load_si512(&entry), _mm512_subs_epu8(bytes, _mm512_set1_epi8('0')));
		const auto pairs = _mm512_maddubs_epi16(z, _mm512_set1_epi16(0x010a));
		const auto groups = _mm512_madd_epi16(pairs, _mm512_set1_epi32(0x00010064));
		const auto low = _mm256_madd_epi16(_mm512_cvtepi32_epi16(groups), _mm256_set1_epi32(0x00012710));
		const auto high = _mm256_cvtepu8_epi32(_mm512_extracti32x4_epi32(z, 3));
		return _mm256_add_epi32(low, _mm256_mullo_epi32(high, _mm256_set1_epi32(100000000)));
	}
	template <bool Flexible>
	[[gnu::always_inline]] static bool decode(const char *&s, const char *&t, unsigned *x, unsigned *y) {
		std::uint64_t mismatch = 0;
		const auto u = six<Flexible>(s, mismatch), v = six<Flexible>(t, mismatch);
		if (mismatch) return false;
		_mm256_mask_storeu_epi32(x, 63, u);
		_mm256_mask_storeu_epi32(y, 63, v);
		return true;
	}
#else
	static constexpr int batch = 4;
	[[gnu::always_inline]] static __m256 four(const char *&p, std::uint64_t &mismatch) {
		const auto a = digits(p), b = digits(p + 8);
		const unsigned high = separators(b);
		const auto mask = separators(a) | (std::uint64_t(high) << 8);
		const auto i = slot(high);
		mismatch |= table.keys[i] ^ mask;
		p = p + 40 - std::countl_zero(high);
		return halves(a, b, table.controls[i]);
	}
	template <bool Flexible>
	[[gnu::always_inline]] static bool decode(const char *&s, const char *&t, unsigned *x, unsigned *y) {
		std::uint64_t mismatch = 0;
		const auto v = join(four(s, mismatch), four(t, mismatch));
		if (mismatch) return false;
		_mm_storeu_si128(reinterpret_cast<__m128i *>(x), _mm256_castsi256_si128(v));
		_mm_storeu_si128(reinterpret_cast<__m128i *>(y), _mm256_extracti128_si256(v, 1));
		return true;
	}
#endif
	static constexpr std::size_t min_count = batch == 6 ? 256 : 1024;
	static bool enough(std::size_t count, std::ptrdiff_t bytes) {
		return count >= min_count && bytes >= (batch == 6 ? 384 : 1088);
	}
	template <bool Flexible>
	[[gnu::always_inline]] static bool pair(const char *&a, const char *&b, unsigned *x, unsigned *y, unsigned &fails) {
		const char *s = a, *t = b;
		if (!decode<Flexible>(s, t, x, y)) [[unlikely]] {
			if (!fails) return false;
			--fails;
			bool bad = false;
			for (int k = 0; k < batch; ++k) {
				x[k] = BulkInput::one(a, bad);
				y[k] = BulkInput::one(b, bad);
			}
			return !bad;
		}
		a = s;
		b = t;
		return true;
	}
	template <bool Flexible>
	[[gnu::noinline]] static void varied(const char *&p, const char *limit, unsigned *&out, std::size_t &count) {
		constexpr std::size_t stream = 32768;
		alignas(32) unsigned scratch[3][stream / 2 + 32];
		while (enough(count, limit - p)) {
			const auto cap = Flexible || batch == 4 ? (count - 64) / 2 : 2 * (count - 64);
			const auto len = std::min({stream, cap, std::size_t(limit - p - 128) / 4});
			const char *cur[4] = {p}, *end[4];
			unsigned *dst[4] = {out, scratch[0], scratch[1], scratch[2]};
			for (int i = 0; i < 4; ++i) {
				end[i] = BulkInput::after_separator(p + (i + 1) * len);
				if (!end[i]) return;
				if (i != 3) cur[i + 1] = end[i];
			}
			unsigned done = 0, fails = len / 512 + 4;
			for (;;) {
				auto left = end[0] - cur[0];
				for (int i = 1; i < 4; ++i) left = std::min(left, end[i] - cur[i]);
				if (left < 11 * batch) break;
				for (auto steps = left / (11 * batch); steps; --steps, done += batch) {
					if (!pair<Flexible>(cur[0], cur[1], dst[0] + done, dst[1] + done, fails)) return;
					if (!pair<Flexible>(cur[2], cur[3], dst[2] + done, dst[3] + done, fails)) return;
				}
			}
			bool bad = false;
			unsigned total = 0;
			for (int i = 0; i < 4; ++i) {
				unsigned n = done;
				while (cur[i] < end[i] && !bad) dst[i][n++] = BulkInput::one(cur[i], bad);
				if (bad || cur[i] != end[i] || total + n > count) return;
				if (i) std::memcpy(out + total, dst[i], n * sizeof(unsigned));
				total += n;
			}
			count -= total;
			out += total;
			p = end[3];
		}
	}
	static std::size_t read(const char *&p, const char *limit, unsigned *out, std::size_t count) {
		while (p != limit && static_cast<unsigned char>(*p) <= ' ') ++p;
		while (count >= 8 && limit - p >= 80 && nine(p, out)) p += 80, out += 8, count -= 8;
		while (count >= 16 && limit - p >= 32 && one(p, out)) p += 32, out += 16, count -= 16;
		if (enough(count, limit - p)) {
#if defined(__AVX512VBMI__) && defined(__AVX512VL__) && defined(__AVX512BW__) && defined(__BMI2__) && defined(__AVX512VBMI2__)
			if (mixed(p, limit, count)) varied<true>(p, limit, out, count);
			else
#endif
				varied<false>(p, limit, out, count);
		}
		return count;
	}
};
#pragma GCC pop_options

class ResidueInput {
	friend struct U64Parser;
	friend struct QueryParser;
	friend struct SmallInput;
	std::optional<FastInput> fallback;
	const char *p = "", *end = p;
	void *mapping = MAP_FAILED;
	std::size_t size = 0, discarded = 0;

public:
	explicit ResidueInput(FILE *file = stdin, std::size_t populate_limit = 1u << 24) {
		struct stat st;
		const auto offset = ftello(file);
		const int fd = fileno(file);
		if (__builtin_cpu_supports("avx2") && fd >= 0 && offset >= 0 && !fstat(fd, &st) && S_ISREG(st.st_mode) && st.st_size > offset) {
			size = st.st_size;
			const int flags = offset == 0 && size <= populate_limit ? MAP_PRIVATE | MAP_POPULATE : MAP_PRIVATE;
			mapping = mmap(nullptr, size, PROT_READ, flags, fd, 0);
			if (mapping != MAP_FAILED) {
				p = static_cast<const char *>(mapping) + offset;
				end = static_cast<const char *>(mapping) + size;
				return;
			}
		}
		fallback.emplace(file);
	}
	void discard_read_pages() {
		if (mapping == MAP_FAILED) return;
		long page = sysconf(_SC_PAGESIZE);
		if (page <= 0) return;
		auto *base = static_cast<char *>(mapping);
		const auto done = std::size_t((p - base) / page * page);
		if (done > discarded) {
			if (!discarded) static_cast<void>(madvise(base, size, MADV_SEQUENTIAL));
			static_cast<void>(madvise(base + discarded, done - discarded, MADV_DONTNEED));
			discarded = done;
		}
	}
	~ResidueInput() {
		if (mapping != MAP_FAILED) munmap(mapping, size);
	}
	template<class T>
	bool read(T &value) {
		if (fallback) return fallback->read(value);
		while (p != end && static_cast<unsigned char>(*p) <= ' ') ++p;
		auto r = std::from_chars(p, end, value);
		p = r.ptr;
		return r.ec == std::errc{};
	}
	friend void read_unsigned(ResidueInput &input, std::span<unsigned> values) {
		if (!input.fallback) {
			const auto left = ResidueParser::read(input.p, input.end, values.data(), values.size());
			values = values.last(left);
			if (left < ResidueParser::min_count) {
				for (auto &v : values) input.read(v);
				return;
			}
			input.fallback.emplace(std::string_view(input.p, input.end - input.p));
		}
		::read_unsigned(*input.fallback, values);
	}
};
#else
using ResidueInput = FastInput;
#endif
}

#line 4 "components/fast_io_u64.hpp"
namespace fast_io_detail {
#if CP_GCC_LINUX64
#pragma GCC push_options
#pragma GCC optimize("O3")
_Pragma("GCC target(\"avx2\")")
struct U64Parser {
	using T = std::uint64_t;
	using V = __m256i;
	alignas(64) static constexpr auto mask = [] {
		std::array<unsigned char, 96> x{};
		for (int i = 0; i < 96; ++i) x[i] = i < 32 ? 255 : '0';
		return x;
	}();
	static V load(const void *p) { return _mm256_loadu_si256(static_cast<const V *>(p)); }
	static unsigned sep(const char *p) {
		return unsigned(_mm256_movemask_epi8(_mm256_cmpgt_epi8(_mm256_set1_epi8(33), load(p))));
	}
	static V part(const char *p, std::size_t n) {
		auto d = _mm256_subs_epu8(load(p - 32), load(mask.data() + n));
		return _mm256_madd_epi16(_mm256_maddubs_epi16(d, _mm256_set1_epi16(266)), _mm256_set1_epi32(65636));
	}
	[[gnu::always_inline]] static V pair(const char *&p, T &bad) {
		const T all = sep(p) | (T(sep(p + 32)) << 32);
		const unsigned i = std::countr_zero(all), j = std::countr_zero(all & (all - 1));
		const unsigned n = (j - i - 1) & 63;
		bad |= (i - 1) | (n - 1) | (j >> 1);
		auto x = _mm256_packus_epi32(part(p + i, i), part(p + j, n));
		p += j + 1;
		return _mm256_madd_epi16(x, _mm256_set1_epi32(75536));
	}
	[[gnu::always_inline]] static V join(V x, V y) {
		const auto hi = _mm256_permute2x128_si256(x, y, 0x20), lo = _mm256_permute2x128_si256(x, y, 0x31);
		constexpr T base = 10000000000000000ULL;
		const auto a = _mm256_mul_epu32(_mm256_srli_epi64(hi, 32), _mm256_set1_epi32(int(base)));
		const auto b = _mm256_mullo_epi32(hi, _mm256_set1_epi32(int(base >> 32)));
		const auto c = _mm256_mul_epu32(lo, _mm256_set1_epi32(100000000));
		return _mm256_add_epi64(_mm256_add_epi64(a, b), _mm256_add_epi64(c, _mm256_srli_epi64(lo, 32)));
	}
	static void store(T *a, T *b, V v) {
		_mm_storeu_si128(reinterpret_cast<__m128i *>(a), _mm256_castsi256_si128(v));
		_mm_storeu_si128(reinterpret_cast<__m128i *>(b), _mm256_extracti128_si256(v, 1));
	}
	[[gnu::noinline]] static std::size_t parse(const char *&p, const char *limit, T *out, std::size_t count) {
		constexpr std::size_t chunk = 32768;
		alignas(32) T buf[3][chunk / 2 + 32];
		while (count >= 1024 && limit - p >= 1152) {
			const auto step = std::min({chunk, (count - 64) / 2, std::size_t(limit - p - 128) / 4});
			const char *s[4] = {p}, *e[4];
			for (int j = 0; j < 4; ++j) {
				const auto at = p + (j + 1) * step;
				const auto hit = sep(at);
				if (!hit) return count;
				e[j] = at + 1 + std::countr_zero(hit);
				if (j < 3) s[j + 1] = e[j];
			}
			T bad = 0;
			std::size_t pos = 0;
			for (;;) {
				auto left = e[0] - s[0];
				for (int j = 1; j < 4; ++j) left = std::min(left, e[j] - s[j]);
				if (left < 65) break;
				if (bad >= 32) return count;
				for (auto it = left / 65; it; --it, pos += 2) {
					auto a = pair(s[0], bad), b = pair(s[1], bad), c = pair(s[2], bad), d = pair(s[3], bad);
					store(out + pos, buf[0] + pos, join(a, b));
					store(buf[1] + pos, buf[2] + pos, join(c, d));
				}
			}
			if (bad >= 32) return count;
			std::size_t used = 0;
			for (int j = 0; j < 4; ++j) {
				if (j) std::memcpy(out + used, buf[j - 1], 8 * pos);
				used += pos;
				while (s[j] < e[j]) {
					const auto n = std::countr_zero(sep(s[j]));
					if (!n || n > 20) return count;
					const auto v = join(_mm256_madd_epi16(_mm256_packus_epi32(part(s[j] + n, n), _mm256_setzero_si256()),
														  _mm256_set1_epi32(75536)),
										_mm256_setzero_si256());
					out[used++] = _mm256_extract_epi64(v, 0);
					s[j] += n + 1;
				}
			}
			p = e[3];
			out += used;
			count -= used;
		}
		return count;
	}
	static void read(ResidueInput &in, std::span<T> out) {
		if (in.fallback) {
			for (auto &v : out) in.read(v);
			return;
		}
		const char *p = in.p;
		while (!out.empty() && in.p - p < 32) {
			in.read(out[0]);
			out = out.subspan(1);
		}
		if (out.empty()) return;
		while (in.p < in.end && *in.p <= ' ') ++in.p;
		out = out.last(parse(in.p, in.end, out.data(), out.size()));
		for (auto &v : out) in.read(v);
	}
};
struct U64Writer {
	using T = std::uint64_t;
	using V = __m256i;
	static constexpr auto prefix = [] {
		std::array<std::array<char, 4>, 1845> t{};
		for (unsigned i = 0; i < t.size(); ++i) {
			int x = i;
			for (int j = 3; j >= 0; --j, x /= 10) t[i][j] = x ? char('0' + x % 10) : ' ';
		}
		return t;
	}();
	static V lane(T x) { return _mm256_set1_epi64x(x); }
	static V packed(int k) { return _mm256_set1_epi32(k); }
	static V pair16(int k) {
		auto v = _mm256_set1_epi16(k);
		asm("" : "+x"(v));
		return v;
	}
	static V digits(V v) {
		const auto t = _mm256_mulhi_epu16(v, pair16(6554));
		return _mm256_or_si256(_mm256_sub_epi16(_mm256_slli_epi16(v, 8), _mm256_mullo_epi16(t, pair16(2559))),
							   pair16(0x3030));
	}
	static V blank(V v, V start) {
		const auto zero = _mm256_setzero_si256();
		const auto d = _mm256_and_si256(v, _mm256_set1_epi8(15));
		const auto more =
			_mm256_or_si256(_mm256_slli_si256(_mm256_cmpeq_epi64(d, zero), 8), _mm256_setr_epi64x(-1, 0, -1, 0));
		const auto cutoff = _mm256_or_si256(d, _mm256_setr_epi64x(0, 1LL << 56, 0, 1LL << 56));
		const auto lead = _mm256_xor_si256(cutoff, _mm256_add_epi64(cutoff, lane(~T(0))));
		return _mm256_blendv_epi8(v, _mm256_set1_epi8(' '), _mm256_and_si256(_mm256_and_si256(lead, start), more));
	}
	struct alignas(32) Fields {
		V top, quads;
	};
	[[gnu::always_inline]] static Fields split(const T *x) {
		const auto v = _mm256_loadu_si256(reinterpret_cast<const V *>(x));
		constexpr T scale = T((__uint128_t(1) << 71) / 1000000000000ULL);
		const auto a = _mm256_srli_epi64(_mm256_mul_epu32(_mm256_srli_epi64(v, 32), lane(scale)), 39);
		const auto b = _mm256_sub_epi64(v, _mm256_slli_epi64(_mm256_mul_epu32(a, lane(244140625)), 12));
		const auto adj = _mm256_cmpgt_epi64(b, lane(999999999999ULL));
		const auto t = _mm256_sub_epi64(a, adj);
		const auto r = _mm256_sub_epi64(b, _mm256_and_si256(adj, lane(1000000000000ULL)));
		const auto h = _mm256_srli_epi64(_mm256_mul_epu32(t, lane(109951163)), 40);
		const auto m = _mm256_srli_epi64(_mm256_mul_epu32(_mm256_srli_epi64(r, 8), lane(1441151881)), 49);
		const auto lo = _mm256_sub_epi32(r, _mm256_mullo_epi32(m, packed(100000000)));
		const auto u = _mm256_add_epi32(_mm256_sub_epi32(t, _mm256_mullo_epi32(h, packed(10000))), _mm256_slli_epi32(m, 16));
		const auto q = _mm256_srli_epi64(_mm256_mul_epu32(lo, lane(109951163)), 40);
		const auto rest = _mm256_add_epi32(_mm256_slli_epi32(lo, 16), _mm256_mullo_epi32(q, packed(1 - 10000 * 65536)));
		return {h, _mm256_blend_epi32(u, _mm256_slli_epi64(rest, 32), 0xaa)};
	}
	[[gnu::always_inline]] static void emit(char *p, Fields a, Fields b) {
		V d0[2], d1[2];
		Fields fields[2] = {a, b};
#pragma GCC unroll 2
		for (int i = 0; i < 2; ++i) {
			const auto q = fields[i].quads;
			const auto h = _mm256_srli_epi16(_mm256_mulhi_epu16(q, pair16(5243)), 3);
			const auto l = _mm256_sub_epi16(q, _mm256_mullo_epi16(h, pair16(100)));
			d0[i] = digits(_mm256_unpacklo_epi16(h, l));
			d1[i] = digits(_mm256_unpackhi_epi16(h, l));
		}
		const auto z0 = _mm256_cmpeq_epi64(a.top, _mm256_setzero_si256()),
				   z1 = _mm256_cmpeq_epi64(b.top, _mm256_setzero_si256());
		if (_mm256_movemask_epi8(_mm256_or_si256(z0, z1))) [[unlikely]] {
			d0[0] = blank(d0[0], _mm256_unpacklo_epi64(z0, z0));
			d1[0] = blank(d1[0], _mm256_unpackhi_epi64(z0, z0));
			d0[1] = blank(d0[1], _mm256_unpacklo_epi64(z1, z1));
			d1[1] = blank(d1[1], _mm256_unpackhi_epi64(z1, z1));
		}
#pragma GCC unroll 2
		for (int i = 0; i < 2; ++i, p += 84) {
			alignas(32) T hs[4];
			_mm256_store_si256(reinterpret_cast<V *>(hs), fields[i].top);
#pragma GCC unroll 4
			for (int j = 0; j < 4; ++j) std::memcpy(p + 21 * j, prefix[hs[j]].data(), 4);
			_mm_storeu_si128(reinterpret_cast<__m128i *>(p + 4), _mm256_castsi256_si128(d0[i]));
			_mm_storeu_si128(reinterpret_cast<__m128i *>(p + 25), _mm256_castsi256_si128(d1[i]));
			_mm_storeu_si128(reinterpret_cast<__m128i *>(p + 46), _mm256_extracti128_si256(d0[i], 1));
			_mm_storeu_si128(reinterpret_cast<__m128i *>(p + 67), _mm256_extracti128_si256(d1[i], 1));
		}
	}
	static void fill(char *p, const T *v, std::size_t n) {
		std::size_t i = 0;
		if (n >= 8) {
			auto a = split(v), b = split(v + 4);
			for (i = 8; i < n / 8 * 8; i += 8) {
				auto c = split(v + i), d = split(v + i + 4);
				emit(p + 21 * (i - 8), a, b);
				a = c;
				b = d;
			}
			emit(p + 21 * (i - 8), a, b);
		}
		if (i < n) {
			alignas(32) T tail[8]{};
			std::copy(v + i, v + n, tail);
			emit(p + 21 * i, split(tail), split(tail + 4));
		}
	}
};
#pragma GCC pop_options
#endif
inline void read_u64(ResidueInput &input, std::span<std::uint64_t> values) {
#if CP_GCC_LINUX64
	if (values.size() >= 1024 && __builtin_cpu_supports("avx2")) return U64Parser::read(input, values);
#endif
	for (auto &x : values) input.read(x);
}
class U64Output {
	FastOutput &out;
#if CP_GCC_LINUX64
	static constexpr std::size_t block = 8192;
	alignas(64) char text[21 * block];
	bool ready = false;
#endif
public:
	explicit U64Output(FastOutput &output) : out(output) {}
	void write(std::span<const std::uint64_t> values, bool last = true) {
#if CP_GCC_LINUX64
		if (values.size() >= 128 && __builtin_cpu_supports("avx2")) {
			if (!ready) {
				std::memset(text, ' ', sizeof(text));
				ready = true;
			}
			while (!values.empty()) {
				const auto count = std::min(block, values.size());
				U64Writer::fill(text, values.data(), count);
				values = values.subspan(count);
				if (values.empty() && last) text[21 * count - 1] = '\n';
				BulkOutput::write(out, std::string_view(text, 21 * count));
				if (values.empty() && last) text[21 * count - 1] = ' ';
			}
			return;
		}
#endif
		for (std::size_t i = 0; i < values.size(); ++i) {
			out.write(values[i]);
			out.write(i + 1 == values.size() && last ? '\n' : ' ');
		}
		if (values.empty() && last) out.write('\n');
	}
};
}

#line 4 "test/convolution_mod_2_64.test.cpp"

int main() {
#if CP_GCC_LINUX64
	fast_io_detail::ResidueInput input(stdin, 1u << 25);
#else
	fast_io_detail::ResidueInput input;
#endif
	FastOutput output;
	fast_io_detail::U64Output writer(output);
	std::size_t n = 0, m = 0;
	input.read(n);
	input.read(m);
#if CP_GCC_LINUX64
	if (__builtin_cpu_supports("avx2") && ntt_u64_detail::Product::fits(n, m)) {
		ntt_u64_detail::Product product(n, m);
		fast_io_detail::read_u64(input, {n >= m ? product.large() : product.small(), n});
		fast_io_detail::read_u64(input, {n >= m ? product.small() : product.large(), m});
		auto left = n + m - 1;
		product.multiply([&](const std::uint64_t *values, std::size_t count) {
			left -= count;
			writer.write({values, count}, !left);
		});
		return 0;
	}
#endif
	std::vector<std::uint64_t> a(n), b(m);
	fast_io_detail::read_u64(input, a);
	fast_io_detail::read_u64(input, b);
	writer.write(convolution_mod_2_64(a, b));
}
