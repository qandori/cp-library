#include "construction/gray_code.hpp"
#include <bit>
#include <cassert>

static_assert(inverse_gray_code(gray_code(UINT64_MAX)) == UINT64_MAX);
static_assert(gray_code(UINT64_MAX) == (std::uint64_t{1} << 63));

int main() {
	for (int bits = 0; bits <= 16; ++bits) {
		const auto sequence = gray_code_sequence(bits);
		assert(sequence.size() == (std::size_t{1} << bits));
		assert(sequence.front() == 0);
		for (std::size_t i = 0; i < sequence.size(); ++i) {
			assert(sequence[i] < sequence.size());
			assert(inverse_gray_code(sequence[i]) == i);
			if (bits != 0) assert(std::has_single_bit(sequence[i] ^ sequence[(i + 1) % sequence.size()]));
		}
	}

	for (int bit = 0; bit < 64; ++bit) {
		const auto code = std::uint64_t{1} << bit;
		assert(gray_code(inverse_gray_code(code)) == code);
	}
	try {
		static_cast<void>(gray_code_sequence(-1));
		assert(false);
	} catch (const std::invalid_argument &) {
	}
	try {
		static_cast<void>(gray_code_sequence(64));
		assert(false);
	} catch (const std::length_error &) {
	}
}
