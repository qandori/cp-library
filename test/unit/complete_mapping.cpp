#include "construction/complete_mapping.hpp"
#include <algorithm>
#include <cassert>
#include <cstdint>

static bool is_complete(const std::vector<int> &p) {
	const int n = static_cast<int>(p.size());
	std::vector<unsigned char> used(n), used_sums(n);
	for (int i = 0; i < n; ++i) {
		if (p[i] < 0 || p[i] >= n || used[p[i]]++) return false;
		const auto sum = (std::int64_t(i) + p[i]) % n;
		if (used_sums[sum]++) return false;
	}
	return true;
}

int main() {
	assert(!complete_mapping(-3));
	assert(!complete_mapping(0));
	for (int n = 1; n <= 8; ++n) {
		std::vector<int> candidate(n);
		std::iota(candidate.begin(), candidate.end(), 0);
		bool exists = false;
		do {
			if (is_complete(candidate)) {
				exists = true;
				break;
			}
		} while (std::next_permutation(candidate.begin(), candidate.end()));
		const auto result = complete_mapping(n);
		assert(result.has_value() == exists);
		if (result) {
			assert(result->size() == candidate.size());
			assert(is_complete(*result));
		}
	}
	const auto large = complete_mapping(1000001);
	assert(large && large->size() == 1000001 && is_complete(*large));
}
