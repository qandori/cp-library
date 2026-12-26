#define PROBLEM "https://judge.yosupo.jp/problem/binomial_coefficient"
#include "math/binomial_mod.hpp"
#include "components/fast_io_u64.hpp"
#include "components/fast_io_residues.hpp"
int main() {
	fast_io_detail::ResidueInput in;
	FastOutput out;
	unsigned t = 0, m = 0;
	in.read(t);
	in.read(m);
	BinomialMod binom(m);
	std::vector<unsigned> ans(t);
	std::vector<std::uint64_t> queries(16384);
	for (unsigned i = 0; i < t;) {
		unsigned size = std::min(8192u, t - i);
		fast_io_detail::read_u64(in, {queries.data(), size * 2});
		for (unsigned j = 0; j < size; ++j) ans[i + j] = binom(queries[2 * j], queries[2 * j + 1]);
		i += size;
	}
	fast_io_detail::write_residues(out, ans);
}
