#define PROBLEM "https://judge.yosupo.jp/problem/prefix_sum_of_binomial_coefficient"
#include "math/binomial_prefix_sum.hpp"
#include "components/fast_io_small.hpp"
#include "components/fast_io_residues.hpp"

int main() {
	fast_io_detail::ResidueInput input;
	FastOutput output;
	unsigned t = 0;
	input.read(t);
	constexpr unsigned batch = 16384;
	std::vector<std::pair<int, int>> v(t);
	int n = 0;
	unsigned buf[2 * batch];
	for (unsigned i = 0; i < t; i += batch) {
		unsigned chunk = std::min(batch, t - i);
		fast_io_detail::SmallInput::read(input, {buf, 2 * chunk});
		for (unsigned j = 0; j < chunk; ++j) {
			v[i + j] = {int(buf[2 * j]), int(buf[2 * j + 1]) + 1};
			n = std::max(n, v[i + j].first);
		}
	}
	int block = std::max(512, int(n / std::sqrt(double(std::max(1u, t)))));
	BinomialPrefixSum<> prefix(n, block);
	auto ans = prefix.query_batch(v);
	for (unsigned i = 0; i < t; i += batch) {
		unsigned size = std::min(batch, t - i);
		for (unsigned j = 0; j < size; j++) buf[j] = ans[i + j].val();
		fast_io_detail::write_residues(output, {buf, size});
	}
}
