#ifndef COMPLETE_MAPPING_HPP
#define COMPLETE_MAPPING_HPP

#include <numeric>
#include <optional>
#include <vector>

[[nodiscard]] inline std::optional<std::vector<int>> complete_mapping(int n) {
	if (n <= 0 || n % 2 == 0) return std::nullopt;
	std::vector<int> permutation(n);
	std::iota(permutation.begin(), permutation.end(), 0);
	return permutation;
}

#endif
