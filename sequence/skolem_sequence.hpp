#ifndef SKOLEM_SEQUENCE_HPP
#define SKOLEM_SEQUENCE_HPP

#include <cstddef>
#include <optional>
#include <vector>

[[nodiscard]] inline std::optional<std::vector<int>> skolem_sequence(int n) {
	if (n < 0 || n % 4 >= 2) return std::nullopt;
	if (n == 0) return std::vector<int>{};
	if (n == 1) return std::vector<int>{1, 1};
	if (n == 4) return std::vector<int>{1, 1, 4, 2, 3, 2, 4, 3};
	if (n == 5) return std::vector<int>{1, 1, 3, 4, 5, 3, 2, 4, 2, 5};

	const std::size_t order = n, m = order / 4, offset = order % 4;
	std::vector<int> result(2 * order);
	const auto place = [&](std::size_t left, std::size_t right) {
		result[left - 1] = result[right - 1] = static_cast<int>(right - left);
	};
	for (std::size_t i = 0; i < 2 * m; ++i) place(order + offset + i, 2 * order - i);
	if (offset == 0) {
		place(2 * m + 1, 6 * m);
		place(2 * m, 4 * m - 1);
		for (std::size_t i = 1; i < m; ++i) place(i, 4 * m - 1 - i);
		place(m, m + 1);
		for (std::size_t i = 0; i + 2 < m; ++i) place(m + 2 + i, 3 * m - 1 - i);
	} else {
		place(2 * m + 1, 6 * m + 2);
		place(2 * m + 2, 4 * m + 1);
		for (std::size_t i = 1; i <= m; ++i) place(i, 4 * m + 1 - i);
		place(m + 1, m + 2);
		for (std::size_t i = 1; i + 1 < m; ++i) place(m + 2 + i, 3 * m + 1 - i);
	}
	return result;
}

#endif
