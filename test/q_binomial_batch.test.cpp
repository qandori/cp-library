#define PROBLEM "https://judge.yosupo.jp/problem/q_binomial_coefficient_prime_mod"
#include "math/q_binomial_batch.hpp"
#include "components/fast_io_residue_input.hpp"
#include "components/fast_io_residues.hpp"
#include "components/fast_io_small.hpp"

int main() {
	fast_io_detail::ResidueInput input;
	FastOutput output;
	unsigned t = 0, p = 0, q = 0;
	input.read(t);
	input.read(p);
	input.read(q);
	constexpr unsigned block = 16384;
	std::vector<unsigned> values(2 * block);
	std::vector<std::pair<unsigned, unsigned>> queries(block);
	QBinomialBatch binom(p, q, std::min(p - 1, 9999999u));
	while (t) {
		unsigned size = std::min(t, block);
		fast_io_detail::SmallInput::read(input, {values.data(), 2 * size});
		for (unsigned i = 0; i < size; ++i) queries[i] = {values[2 * i], values[2 * i + 1]};
		auto answers = binom.comb({queries.data(), size});
		fast_io_detail::write_residues(output, answers);
		t -= size;
	}
}
