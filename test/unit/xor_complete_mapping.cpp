#include "construction/xor_complete_mapping.hpp"
#include <cassert>
#include <limits>
#include <vector>

int main() {
	for (int n : {-4, 0, 2, 3, 6, 12, std::numeric_limits<int>::max()}) {
		assert(!xor_complete_mapping(n));
	}
	for (int n = 1; n <= (1 << 20); n *= 2) {
		if (n == 2) continue;
		const auto p = xor_complete_mapping(n);
		assert(p && p->size() == static_cast<std::size_t>(n));
		std::vector<bool> seen(n), seen_xor(n);
		for (int i = 0; i < n; ++i) {
			const int value = (*p)[i];
			assert(0 <= value && value < n);
			assert(!seen[value] && !seen_xor[value ^ i]);
			seen[value] = seen_xor[value ^ i] = true;
		}
	}
}
