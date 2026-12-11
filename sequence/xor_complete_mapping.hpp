#ifndef XOR_COMPLETE_MAPPING_HPP
#define XOR_COMPLETE_MAPPING_HPP

#include <bit>
#include <optional>
#include <vector>

[[nodiscard]] inline std::optional<std::vector<int>> xor_complete_mapping(int n) {
	if (n <= 0 || n == 2 || !std::has_single_bit(static_cast<unsigned>(n))) return std::nullopt;
	if (n == 1) return std::vector<int>{0};

	std::vector<int> permutation(n);
	const int half = n / 2;
	for (int i = 0; i < half; ++i) {
		permutation[i] = 2 * i;
		permutation[half + i] = (2 * i) ^ 3;
	}
	return permutation;
}

#endif
