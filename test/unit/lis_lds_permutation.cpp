#include "construction/lis_lds_permutation.hpp"
#include "sequence/lis.hpp"
#include <algorithm>
#include <cassert>
#include <functional>
#include <limits>
#include <numeric>
#include <vector>

static void check(const std::vector<int> &p, int n, int a, int b) {
	assert(p.size() == static_cast<std::size_t>(n));
	std::vector<bool> seen(n);
	for (int value : p) {
		assert(0 <= value && value < n && !seen[value]);
		seen[value] = true;
	}
	assert(lis_length(p) == a);
	assert(lis_length(p, std::greater<>{}) == b);
}

int main() {
	for (int n = 0; n <= 8; ++n) {
		std::vector<int> candidate(n);
		std::iota(candidate.begin(), candidate.end(), 0);
		std::vector exists(n + 2, std::vector<bool>(n + 2));
		do {
			exists[lis_length(candidate)][lis_length(candidate, std::greater<>{})] = true;
		} while (std::next_permutation(candidate.begin(), candidate.end()));

		for (int a = 0; a <= n + 1; ++a) {
			for (int b = 0; b <= n + 1; ++b) {
				const auto p = lis_lds_permutation(n, a, b);
				assert(p.has_value() == exists[a][b]);
				if (p) check(*p, n, a, b);
			}
		}
	}
	assert(!lis_lds_permutation(-1, 0, 0));
	assert(!lis_lds_permutation(1, -1, 1));
	assert(!lis_lds_permutation(1, 1, -1));
	const int max = std::numeric_limits<int>::max();
	assert(!lis_lds_permutation(max, max, max));
	const auto large = lis_lds_permutation(1000001, 500001, 500001);
	assert(large);
	check(*large, 1000001, 500001, 500001);
}
