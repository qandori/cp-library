#ifndef MAGIC_SQUARE_HPP
#define MAGIC_SQUARE_HPP

#include <cstdint>
#include <optional>
#include <utility>
#include <vector>

namespace magic_square_detail {
inline void fill_odd(std::vector<std::vector<std::int64_t>> &square, int n) {
	int row = 0, column = n / 2;
	const auto size = std::int64_t(n) * n;
	for (std::int64_t value = 1; value <= size; ++value) {
		square[row][column] = value;
		const int up = row == 0 ? n - 1 : row - 1;
		const int right = column + 1 == n ? 0 : column + 1;
		if (square[up][right] == 0) {
			row = up;
			column = right;
		} else {
			row = row + 1 == n ? 0 : row + 1;
		}
	}
}
}

[[nodiscard]] inline std::optional<std::vector<std::vector<std::int64_t>>> magic_square(int n) {
	if (n <= 0 || n == 2) return std::nullopt;

	std::vector<std::vector<std::int64_t>> square(n);
	for (auto &row : square) row.resize(n);
	if (n % 2 == 1) {
		magic_square_detail::fill_odd(square, n);
	} else if (n % 4 == 0) {
		const auto complement = std::int64_t(n) * n + 1;
		for (int row = 0; row < n; ++row) {
			for (int column = 0; column < n; ++column) {
				const auto value = std::int64_t(row) * n + column + 1;
				const bool reflect = row % 4 == column % 4 || row % 4 + column % 4 == 3;
				square[row][column] = reflect ? complement - value : value;
			}
		}
	} else {
		const int half = n / 2, k = half / 2;
		const auto area = std::int64_t(half) * half;
		magic_square_detail::fill_odd(square, half);
		for (int row = 0; row < half; ++row) {
			for (int column = 0; column < half; ++column) {
				const auto value = square[row][column];
				square[row][column + half] = value + 2 * area;
				square[row + half][column] = value + 3 * area;
				square[row + half][column + half] = value + area;
			}
			for (int column = 0; column < k; ++column)
				std::swap(square[row][column], square[row + half][column]);
			for (int column = n - k + 1; column < n; ++column)
				std::swap(square[row][column], square[row + half][column]);
		}
		std::swap(square[k][0], square[k + half][0]);
		std::swap(square[k][k], square[k + half][k]);
	}
	return square;
}

#endif
