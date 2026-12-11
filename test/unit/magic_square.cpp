#include "construction/magic_square.hpp"
#include <cassert>

static void check(int n) {
	const auto square = magic_square(n);
	if (n <= 0 || n == 2) {
		assert(!square);
		return;
	}

	assert(square && square->size() == std::size_t(n));
	for (const auto &row : *square) assert(row.size() == std::size_t(n));

	const auto cells = std::int64_t(n) * n;
	const auto target = n * (cells + 1) / 2;
	std::vector<bool> seen(cells + 1);
	std::int64_t diagonal = 0, other_diagonal = 0;
	for (int i = 0; i < n; ++i) {
		std::int64_t row_sum = 0, column_sum = 0;
		for (int j = 0; j < n; ++j) {
			const auto value = (*square)[i][j];
			assert(1 <= value && value <= cells && !seen[value]);
			seen[value] = true;
			row_sum += value;
			column_sum += (*square)[j][i];
		}
		assert(row_sum == target && column_sum == target);
		diagonal += (*square)[i][i];
		other_diagonal += (*square)[i][n - 1 - i];
	}
	assert(diagonal == target && other_diagonal == target);
}

int main() {
	for (int n = -2; n <= 80; ++n) check(n);
	for (int n : {1024, 1025, 1026}) check(n);
}
