#include "construction/de_bruijn_sequence.hpp"
#include <cassert>
#include <limits>

static void check(int alphabet_size, int order) {
	const auto sequence = de_bruijn_sequence(alphabet_size, order);
	std::size_t size = 1;
	for (int i = 0; i < order; ++i) size *= alphabet_size;
	assert(sequence.size() == size);
	for (int symbol : sequence) assert(0 <= symbol && symbol < alphabet_size);

	std::vector<bool> seen(size);
	for (std::size_t start = 0; start < size; ++start) {
		std::size_t pattern = 0;
		for (int i = 0; i < order; ++i)
			pattern = pattern * alphabet_size + sequence[(start + i) % size];
		assert(!seen[pattern]);
		seen[pattern] = true;
	}
}

int main() {
	for (int alphabet_size = 1; alphabet_size <= 5; ++alphabet_size)
		for (int order = 1; order <= 6; ++order) check(alphabet_size, order);
	check(2, 16);
	assert(de_bruijn_sequence(1, std::numeric_limits<int>::max()) == std::vector<int>{0});
	for (const auto &input : {std::vector<int>{0, 2}, {2, 0}, {-1, 2}, {2, -1}}) {
		try {
			static_cast<void>(de_bruijn_sequence(input[0], input[1]));
			assert(false);
		} catch (const std::invalid_argument &) {
		}
	}
	try {
		static_cast<void>(de_bruijn_sequence(2, std::numeric_limits<std::size_t>::digits));
		assert(false);
	} catch (const std::length_error &) {
	}
}
