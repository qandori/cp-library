#define PROBLEM "https://judge.yosupo.jp/problem/dynamic_tree_vertex_set_path_composite"
#include "tree/offline_dynamic_tree_path.hpp"
#include "components/fast_io_queries.hpp"
#include "math/mint.hpp"
#include <array>
#include <cstdint>
#include <utility>
#include <vector>

using S = std::array<mint, 2>;
S op(const S &a, const S &b) { return {a[0] * b[0], a[1] * b[0] + b[1]}; }
S e() { return {1, 0}; }

int main() {
	FastInput input;
	FastOutput output;
	int n = 0, q = 0;
	input.read(n);
	input.read(q);
	std::vector<S> values;
	values.reserve(n);
	read_unsigned_records<2>(input, n, [&](unsigned x, unsigned y) { values.push_back({mint::raw(x), mint::raw(y)}); });
	std::vector<std::pair<int, int>> edges;
	edges.reserve(n - 1);
	read_unsigned_records<2>(input, n - 1, [&](unsigned u, unsigned v) { edges.emplace_back(u, v); });
	OfflineDynamicTreePath<S, op, e> tree(std::move(values), std::move(edges));
	tree.reserve(q);
	std::vector<mint> init;
	init.reserve(q);
	read_unsigned_queries<4, 5>(input, q, [](unsigned t) { return t == 0 ? 5u : 4u; }, [&](const std::uint32_t *p) {
		if (p[0] == 0) tree.relink(p[1], p[2], p[3], p[4]);
		else if (p[0] == 1) tree.set(p[1], {mint::raw(p[2]), mint::raw(p[3])});
		else {
			tree.query_prod(p[1], p[2]);
			init.push_back(mint::raw(p[3]));
		}
	});
	int k = 0;
	for (auto f : tree.solve()) output.println((f[0] * init[k++] + f[1]).val());
}
