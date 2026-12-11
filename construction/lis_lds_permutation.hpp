#ifndef LIS_LDS_PERMUTATION_HPP
#define LIS_LDS_PERMUTATION_HPP

#include <algorithm>
#include <optional>
#include <vector>

[[nodiscard]] inline std::optional<std::vector<int>> lis_lds_permutation(int n, int lis_size, int lds_size) {
	if (n == 0 && lis_size == 0 && lds_size == 0) return std::vector<int>{};
	if (n <= 0 || lis_size <= 0 || lds_size <= 0) return std::nullopt;
	if (n - lis_size < lds_size - 1 || 1 + (n - 1) / lis_size > lds_size) return std::nullopt;

	std::vector<int> permutation;
	permutation.reserve(n);
	int first = 0, extra = n - lis_size;
	for (int block = 0; block < lis_size; ++block) {
		const int extra_in_block = std::min(extra, lds_size - 1);
		const int last = first + 1 + extra_in_block;
		for (int value = last; value > first;) permutation.push_back(--value);
		first = last;
		extra -= extra_in_block;
	}
	return permutation;
}

#endif
