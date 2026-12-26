#define PROBLEM "https://judge.yosupo.jp/problem/many_factorials"
#include "math/factorial_mod_batch.hpp"
#include "components/fast_io_residue_input.hpp"
#include "components/fast_io_residues.hpp"
#include <utility>

int main() {
	fast_io_detail::ResidueInput input;
	FastOutput output;
	unsigned n = 0;
	input.read(n);
	std::vector<unsigned> values(n + 8);
	values.resize(n);
	read_unsigned(input, values);
	auto result = factorial_mod_batch(std::move(values));
	fast_io_detail::write_residues(output, result);
}
