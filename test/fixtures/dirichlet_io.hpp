#ifndef TEST_DIRICHLET_IO_HPP
#define TEST_DIRICHLET_IO_HPP

#include "components/fast_io_residue_input.hpp"
#include "components/fast_io_output_values.hpp"
#include "components/floor_quotients.hpp"
#include "components/fps_output.hpp"
#include "components/fps_write.hpp"
#include "math/mint.hpp"
#include <algorithm>
#include <cstddef>
#include <span>
#include <vector>

class DirichletInput {
	fast_io_detail::ResidueInput input;
	static constexpr std::size_t block = 1 << 15;
	alignas(64) unsigned buffer[block];
	std::size_t remaining = 0, pos = 0, end = 0;
	void refill() {
		end = std::min(remaining, block);
		read_unsigned(input, std::span<unsigned>(buffer, end));
		pos = 0;
		remaining -= end;
	}

public:
	int cases(unsigned tables) {
		int t = 0;
		input.read(t);
		if (t > 1) for (int i = 1; i <= t; ++i) remaining += 1 + tables * FloorQuotientRange(i).size();
		return t;
	}
	std::uint64_t read_size() {
		if (pos == end && remaining) refill();
		if (pos < end) return buffer[pos++];
		std::uint64_t n = 0;
		input.read(n);
		return n;
	}
	std::vector<mint> read_table(std::size_t size) {
		std::vector<mint> result;
#if CP_GCC_LINUX64 && defined(__AVX2__)
		fps_detail::prepare_fps_output(result, size);
#else
		result.resize(size);
#endif
		for (std::size_t offset = 0; offset < size;) {
			if (pos == end) {
				if (!remaining) remaining = size - offset;
				refill();
			}
			auto count = std::min(size - offset, end - pos);
#if CP_GCC_LINUX64 && defined(__AVX2__)
			fps_detail::append_fps_words<false>(result, buffer + pos, count);
#else
			for (std::size_t i = 0; i < count; ++i) result[offset + i] = mint::raw(buffer[pos + i]);
#endif
			pos += count;
			offset += count;
		}
		return result;
	}
};

inline void write_table(FastOutput &output, const std::vector<mint> &h) {
	if (h.size() < 1024)
		write_unsigned_values<unsigned>(output, h.size(), [&](std::size_t i) { return h[i].val(); });
	else fps_detail::write_coefficients(output, h.data(), h.size());
}

#endif
