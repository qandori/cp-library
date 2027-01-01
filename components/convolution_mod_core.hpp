#ifndef CONVOLUTION_MOD_CORE_HPP
#define CONVOLUTION_MOD_CORE_HPP

#include "ntt_mod_core.hpp"
#include <algorithm>
#include <array>
#include <bit>
#include "assert.hpp"
#include <cstdint>
#include <limits>
#include <type_traits>
#include <utility>
#include <vector>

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

#endif
