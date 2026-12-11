#ifndef GRAY_CODE_HPP
#define GRAY_CODE_HPP

#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <vector>

[[nodiscard]] constexpr std::uint64_t gray_code(std::uint64_t index) {
	return index ^ (index >> 1);
}

[[nodiscard]] constexpr std::uint64_t inverse_gray_code(std::uint64_t code) {
	for (int shift = 1; shift < 64; shift *= 2) code ^= code >> shift;
	return code;
}

[[nodiscard]] inline std::vector<std::uint64_t> gray_code_sequence(int bits) {
	if (bits < 0) throw std::invalid_argument("gray_code_sequence: negative bit count");
	if (bits > 64 || bits >= std::numeric_limits<std::size_t>::digits)
		throw std::length_error("gray_code_sequence: sequence too large");
	const std::size_t size = std::size_t{1} << bits;
	std::vector<std::uint64_t> result(size);
	for (std::size_t i = 0; i < size; ++i) result[i] = gray_code(i);
	return result;
}

#endif
