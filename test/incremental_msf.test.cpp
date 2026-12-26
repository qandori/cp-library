#define PROBLEM "https://judge.yosupo.jp/problem/incremental_minimum_spanning_forest"
#include "graph/incremental_msf.hpp"
#include "components/fast_io_bulk.hpp"
#include <algorithm>
#include <array>
#include <string_view>

int main() {
	FastInput input;
	FastOutput output;
	int n = 0, m = 0;
	input.read(n), input.read(m);
	IncrementalMSF<int, std::int64_t> graph(n);
	std::array<decltype(graph)::InputEdge, 4096> edges;
	while (m) {
		const int count = std::min(m, int(edges.size()));
		int i = 0;
		read_unsigned_records<3>(input, count, [&](unsigned u, unsigned v, unsigned cost) {
			edges[i++] = {int(u), int(v), int(cost)};
		});
		for (int id : graph.add_edges({edges.data(), std::size_t(count)})) {
			if (id < 0) output.write(std::string_view("-1"));
			else output.write(unsigned(id));
			output.write(' ');
		}
		m -= count;
	}
	output.write('\n');
}
