#ifndef DE_BRUIJN_SEQUENCE_HPP
#define DE_BRUIJN_SEQUENCE_HPP

#include <cstddef>
#include <stdexcept>
#include <vector>

[[nodiscard]] inline std::vector<int> de_bruijn_sequence(int alphabet_size, int order) {
	if (alphabet_size <= 0 || order <= 0) throw std::invalid_argument("de_bruijn_sequence");
	if (alphabet_size == 1) return {0};

	std::vector<int> sequence;
	std::size_t size = 1;
	for (int i = 0; i < order; ++i) {
		if (size > sequence.max_size() / static_cast<std::size_t>(alphabet_size))
			throw std::length_error("de_bruijn_sequence");
		size *= alphabet_size;
	}
	sequence.reserve(size);
	std::vector<int> word(order);
	const auto generate = [&](const auto &self, int position, int period) -> void {
		if (position == order) {
			if (order % period == 0) sequence.insert(sequence.end(), word.begin(), word.begin() + period);
			return;
		}

		const int repeated = word[position - period];
		word[position] = repeated;
		self(self, position + 1, period);
		for (int symbol = repeated + 1; symbol < alphabet_size; ++symbol) {
			word[position] = symbol;
			self(self, position + 1, position + 1);
		}
	};
	for (int first = 0; first < alphabet_size; ++first) {
		word[0] = first;
		generate(generate, 1, 1);
	}
	return sequence;
}

#endif
