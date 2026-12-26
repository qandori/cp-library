#define PROBLEM "https://judge.yosupo.jp/problem/scc"
#include "graph/scc.hpp"
#include "fixtures/scc_io.hpp"
#include "components/fast_io.hpp"

int main() {
#if CP_GCC_LINUX64
	if (scc_io::run()) return 0;
#endif
	FastInput in;
	FastOutput out;
	int n = 0, m = 0;
	in.read(n), in.read(m);
	SCCGraph graph(n);
	graph.reserve(m);
	for (int i = 0; i < m; ++i) {
		int from = 0, to = 0;
		in.read(from), in.read(to);
		graph.add_edge(from, to);
	}
	auto groups = graph.decomposition();
	out.println(groups.size());
	for (int i = 0; i < groups.size(); ++i) {
		auto group = groups[i];
		out.write(group.size());
		for (int v : group) out.write(' '), out.write(v);
		out.write('\n');
	}
}
