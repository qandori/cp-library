#ifndef CONVOLUTION_LARGE_HPP
#define CONVOLUTION_LARGE_HPP

#include "convolution_ntt.hpp"
#include "../components/ntt_mod_998244353.hpp"

namespace convolution_large_detail {
using Word = std::uint32_t;

template<Word Mod, Word Root, class T, class Backend = convolution_mod_detail::FullBackend>
std::vector<Word> multiply(const std::vector<T> &a, const std::vector<T> &b) {
	constexpr auto limit = convolution_mod_detail::ntt_limit<Mod>;
	const auto small = std::min(a.size(), b.size()), large = std::max(a.size(), b.size());
	const auto shape = ntt_mod_detail::ConvolutionShape(small, large);
#if CP_GCC_LINUX64
	if constexpr (Mod == 998244353 && Backend::accelerated)
		if (small > ntt_mod_detail::naive_limit && (!shape.blocked || shape.n <= ntt_mod_detail::large998::max_block) &&
		    ntt_mod_detail::large998::enabled(shape))
			return ntt_mod_detail::large998::multiply(a, b, shape);
#endif
	if (small <= ntt_mod_detail::naive_limit || shape.n <= limit)
		return convolution_mod_detail::multiply_as<Backend, Mod, Root>(a, b);
	if constexpr (Backend::accelerated && Mod < (Word(1) << 30))
		if (shape.n / 8 <= limit && Backend::enabled(shape.n))
			return Backend::template multiply<Mod, Root>(a, b, 1, nullptr);

	constexpr auto block = limit / 2;
	bool vectorized = false;
#if defined(__x86_64__) || defined(__i386__)
	vectorized = __builtin_cpu_supports("avx2");
#endif
	ntt_mod_detail::Plan<Mod, Root> plan(limit, vectorized);
	auto split = [&](const std::vector<T> &input) {
		std::vector<std::vector<Word>> parts;
		parts.reserve((input.size() + block - 1) / block);
		for (std::size_t start = 0; start < input.size(); start += block) {
			auto &part = parts.emplace_back(limit);
			const auto count = std::min(block, input.size() - start);
			for (std::size_t j = 0; j < count; ++j) part[j] = ntt_mod_detail::residue(input[start + j], Mod);
			ntt_mod_detail::forward(part, plan, vectorized);
		}
		return parts;
	};
	auto x = split(a), y = &a == &b ? decltype(x){} : split(b);
	const auto &other = &a == &b ? x : y;
	std::vector<Word> result(shape.length), part(limit);
	for (std::size_t k = 0; k < x.size() + other.size() - 1; ++k) {
		std::fill(part.begin(), part.end(), 0);
		const auto first = k + 1 > other.size() ? k + 1 - other.size() : 0;
		for (std::size_t i = first; i <= k && i < x.size(); ++i) {
			const auto &u = x[i], &v = other[k - i];
			for (std::size_t j = 0; j < limit; ++j)
				part[j] = (part[j] + std::uint64_t(u[j]) * v[j]) % Mod;
		}
		ntt_mod_detail::backward(part, plan, vectorized);
		std::reverse(part.begin() + 1, part.end());
		ntt_mod_detail::scale<Mod>(part, Mod - (Mod - 1) / limit, vectorized);
		const auto start = k * block, count = std::min(limit, result.size() - start);
		for (std::size_t j = 0; j < count; ++j) {
			const Word sum = result[start + j] + part[j];
			result[start + j] = sum < Mod ? sum : sum - Mod;
		}
	}
	return result;
}
}

template<std::uint32_t Mod = 998244353, std::integral T> requires (sizeof(T) <= 8 && !std::is_same_v<T, bool>)
std::vector<std::uint32_t> convolution_large(const std::vector<T> &a, const std::vector<T> &b) {
	constexpr auto root = convolution_mod_detail::ntt_root<Mod>();
	static_assert(root != 0, "convolution_large requires an odd prime below 2^31");
	if (a.empty() || b.empty()) return {};
	if constexpr (root != 0) return convolution_large_detail::multiply<Mod, root>(a, b);
}

template<class T> requires requires(T x) {
	std::integral_constant<std::uint32_t, T::mod()>{};
	{ T::raw(0) } -> std::same_as<T>;
	x.val();
}
std::vector<T> convolution_large(const std::vector<T> &a, const std::vector<T> &b) {
	if (a.empty() || b.empty()) return {};
#if CP_GCC_LINUX64
	if constexpr (T::mod() == 998244353) {
		const auto small = std::min(a.size(), b.size()), large = std::max(a.size(), b.size());
		const ntt_mod_detail::ConvolutionShape shape(small, large);
		if (small > ntt_mod_detail::naive_limit && ntt_mod_detail::large998::enabled(shape))
			return ntt_mod_detail::large998::multiply(a, b, shape);
	}
#endif
	auto words = [](const auto &v) {
		std::vector<std::uint32_t> result;
		result.reserve(v.size());
		for (auto x : v) result.push_back(x.val());
		return result;
	};
	auto x = words(a), y = &a == &b ? std::vector<std::uint32_t>{} : words(b);
	auto values = convolution_large<T::mod()>(x, &a == &b ? x : y);
	std::vector<T> result;
	result.reserve(values.size());
	for (auto v : values) result.push_back(T::raw(v));
	return result;
}

#endif
