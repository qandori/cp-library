#define PROBLEM "https://judge.yosupo.jp/problem/dynamic_tree_vertex_add_path_sum"
#include "tree/offline_dynamic_tree_path.hpp"
#include "components/fast_io_queries.hpp"
#include <cstdint>
#include <utility>
#include <vector>

using S = std::int64_t;
S op(S a, S b) { return a + b; }
S e() { return 0; }

int main() {
	FastInput input;
	FastOutput output;
	int n = 0, q = 0;
	input.read(n);
	input.read(q);
	std::vector<S> values(n);
	int k = 0;
	read_unsigned_records<1>(input, n, [&](unsigned x) { values[k++] = x; });
	std::vector<std::pair<int, int>> edges;
	edges.reserve(n - 1);
	read_unsigned_records<2>(input, n - 1, [&](unsigned u, unsigned v) { edges.emplace_back(u, v); });
	OfflineDynamicTreePath<S, op, e, true> tree(values, std::move(edges));
	tree.reserve(q);
	read_unsigned_queries<3, 5>(input, q, [](unsigned t) { return t == 0 ? 5u : 3u; }, [&](const std::uint32_t *p) {
		if (p[0] == 0) tree.relink(p[1], p[2], p[3], p[4]);
		else if (p[0] == 1) tree.set(p[1], values[p[1]] += p[2]);
		else tree.query_prod(p[1], p[2]);
	});
	for (auto x : tree.solve()) output.println(x);
}
