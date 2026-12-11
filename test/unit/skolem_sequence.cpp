#include "construction/skolem_sequence.hpp"
#include <cassert>
#include <vector>

static void check(int n) {
	const auto sequence = skolem_sequence(n);
	const bool exists = n >= 0 && n % 4 < 2;
	assert(sequence.has_value() == exists);
	if (!sequence) return;

	assert(sequence->size() == 2 * std::size_t(n));
	std::vector<int> first(std::size_t(n) + 1, -1);
	for (int i = 0; i < 2 * n; ++i) {
		const int value = (*sequence)[i];
		assert(1 <= value && value <= n);
		int &position = first[value];
		assert(position != -2);
		if (position == -1) position = i;
		else {
			assert(i - position == value);
			position = -2;
		}
	}
	for (int value = 1; value <= n; ++value) assert(first[value] == -2);
}

int main() {
	for (int n = -8; n <= 2048; ++n) check(n);
	for (int n : {1000000, 1000001, 1000002, 1000003}) check(n);
}
