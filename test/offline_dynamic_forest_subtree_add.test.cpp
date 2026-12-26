#define PROBLEM "https://judge.yosupo.jp/problem/dynamic_tree_subtree_add_subtree_sum"
#include "tree/offline_dynamic_forest_sum.hpp"
#include "components/fast_io_queries.hpp"
#include <cstdint>
#include <utility>
#include <vector>

int main() {
	FastInput input;
	FastOutput output;
	int n = 0, q = 0;
	input.read(n);
	input.read(q);
	std::vector<std::int64_t> values(n);
	int k = 0;
	read_unsigned_records<1>(input, n, [&](std::uint32_t x) { values[k++] = x; });
	OfflineDynamicForestSum<std::int64_t, true> tree(std::move(values));
	tree.reserve(n + 2 * q);
	read_unsigned_records<2>(input, n - 1, [&](unsigned u, unsigned v) { tree.link(u, v); });
	read_unsigned_queries<3, 5>(input, q, [](unsigned t) { return t == 0 ? 5u : 3u + (t == 1); }, [&](const std::uint32_t *p) {
		if (p[0] == 0) {
			tree.cut(p[1], p[2]);
			tree.link(p[3], p[4]);
		} else if (p[0] == 1) tree.add_subtree(p[2], p[1], p[3]);
		else tree.query_subtree_sum(p[2], p[1]);
	});
	for (auto x : tree.solve()) output.println(x);
}
