#define PROBLEM "https://judge.yosupo.jp/problem/dirichlet_convolution_and_prefix_sums"
#define TIME_LIMIT 30
#include "math/dirichlet_prefix_sums.hpp"
#include "test/fixtures/dirichlet_io.hpp"

int main() {
	DirichletInput reader;
	FastOutput output;
	int t = reader.cases(2);
	while (t--) {
		auto n = reader.read_size();
		DirichletPrefixSums<mint> sums(n);
		auto f = reader.read_table(sums.size());
		auto g = reader.read_table(sums.size());
		const auto h = sums.convolution(f, g);
		write_table(output, h);
	}
}
