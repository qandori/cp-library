#ifndef FACTORIAL_MOD_HPP
#define FACTORIAL_MOD_HPP

#include "mint.hpp"
#include "../components/factorial_mod_table.hpp"
#include "../components/mint_simd.hpp"
#include <algorithm>
#include <array>
#include <cstdint>

#if CP_X86 && defined(__AVX2__)
namespace factorial_mod_detail {
inline constexpr auto scale = [] {
	std::array<unsigned, 513> powers{};
	constexpr std::uint64_t base = std::uint64_t(1) << 32;
	std::uint64_t unit = 1;
	for (int i = 0; i < 32; ++i) unit = unit * base % mint::mod();
	powers[0] = 1;
	for (unsigned i = 1; i < powers.size(); ++i) powers[i] = unsigned(powers[i - 1] * unit % mint::mod());
	return powers;
}();

inline mint paired_product(unsigned outer, unsigned len) {
	using Ops = mint_detail::SimdOps;
	using V = Ops::I8;
	const V index = _mm256_setr_epi32(0, 1, 2, 3, 4, 5, 6, 7);
	const V span = _mm256_set1_epi32(int(len - 1));
	V term = _mm256_add_epi32(_mm256_set1_epi32(int(outer)), _mm256_mullo_epi32(index, _mm256_sub_epi32(span, index)));
	V delta = _mm256_sub_epi32(_mm256_set1_epi32(int((len - 9) * 8)), _mm256_slli_epi32(index, 4));
	V parts[4];
	for (auto& x : parts) x = _mm256_set1_epi32(int(mint(1).v));
	for (unsigned i = 0; i < len / 64; ++i) {
#pragma GCC unroll 4
		for (auto& x : parts) {
			x = Ops::mul8(x, term);
			term = _mm256_add_epi32(term, delta);
			delta = _mm256_sub_epi32(delta, _mm256_set1_epi32(128));
		}
	}
	V joined = Ops::mul8(Ops::mul8(parts[0], parts[1]), Ops::mul8(parts[2], parts[3]));
	unsigned a[8];
	Ops::store8(a, joined);
	mint value = mint::raw(scale[len / 64]);
	for (auto x : a) value *= mint::word(x);
	return value;
}
}
#endif

inline mint factorial_mod(std::uint64_t n) {
	if (n >= mint::mod()) return 0;
	constexpr std::uint32_t step = 65536;
	std::uint32_t block = std::uint32_t((n + step / 2) / step), anchor = block * step;
	mint result = mint::raw(factorial_mod_detail::table[block]);
	if (anchor == n) return result;
	const std::uint32_t first = std::uint32_t(std::min<std::uint64_t>(n, anchor)) + 1;
	const std::uint32_t last = std::uint32_t(std::max<std::uint64_t>(n, anchor));
	const std::uint32_t len = last + 1 - first, half = len / 2;
	const std::uint64_t outer = std::uint64_t(first) * last % mint::mod();
	auto pair = [&](std::uint32_t j) { return outer + j * (len - 1 - j); };
	std::uint64_t a = len & 1 ? first + half : 1, b = 1, c = 1, d = 1;
	std::uint32_t i = 0;
	mint product = 1;
#if CP_X86 && defined(__AVX2__)
	if (half >= 32) {
		product = factorial_mod_detail::paired_product(std::uint32_t(outer), len);
		i = half / 32 * 32;
	}
#endif
	for (; i + 4 <= half; i += 4) {
		a = a * pair(i) % mint::mod();
		b = b * pair(i + 1) % mint::mod();
		c = c * pair(i + 2) % mint::mod();
		d = d * pair(i + 3) % mint::mod();
	}
	for (; i < half; ++i) a = a * pair(i) % mint::mod();
	product *= mint::raw(std::uint32_t((a * b % 998244353) * (c * d % 998244353) % 998244353));
	return anchor > n ? result / product : result * product;
}

#endif
