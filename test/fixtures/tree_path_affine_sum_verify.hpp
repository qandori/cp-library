#ifndef TEST_TREE_PATH_AFFINE_SUM_VERIFY_HPP
#define TEST_TREE_PATH_AFFINE_SUM_VERIFY_HPP

#include "tree/tree_path_affine_sum.hpp"
#include "math/mint.hpp"
#include "components/fast_io_queries.hpp"
#include <algorithm>
#include <array>
#include <vector>

template<bool fixed_root>
int verify_tree_path_affine_sum() {
	FastInput input;
	FastOutput output;
	int n = 0, q = 0;
	input.read(n), input.read(q);
	using Tree = TreePathAffineSum<mint, fixed_root>;
	std::vector<mint> values;
	std::vector<typename Tree::Edge> edges;
	values.reserve(n), edges.reserve(n - 1);
	read_unsigned_records<1>(input, n, [&](unsigned x) { values.push_back(mint::raw(x)); });
	read_unsigned_records<4>(input, n - 1, [&](unsigned u, unsigned v, unsigned a, unsigned b) {
		edges.push_back({int(u), int(v), mint::raw(a), mint::raw(b)});
	});
	Tree tree(values, edges);
	struct Query { unsigned type, i, x, y, root; };
	std::array<Query, 2048> queries;
	constexpr unsigned fields = fixed_root ? 3 : 4;
	while (q) {
		int count = std::min(int(queries.size()), q), pos = 0;
		read_unsigned_queries<fields, fields + 1>(input, count, [](unsigned type) { return fields + type; },
			[&](const unsigned* x) {
				queries[pos++] = {x[0], x[1], x[2], x[0] ? x[3] : 0, fixed_root ? 0 : x[3 + x[0]]};
			});
		for (int k = 0; k < count; ++k) {
			auto prefetch = [&](int i, int levels) {
				if (i >= count) return;
				const auto& g = queries[i];
				if (g.type) tree.prefetch_edge(g.i, levels);
				else tree.prefetch_vertex(g.i, levels);
				if constexpr (!fixed_root) tree.prefetch_vertex(g.root, levels);
			};
			prefetch(k + 12, 0);
			prefetch(k + 8, 1);
			prefetch(k + 4, 2);
			prefetch(k + 2, 4);
			const auto& g = queries[k];
			if (g.type) tree.set_edge(g.i, mint::raw(g.x), mint::raw(g.y));
			else tree.set_vertex(g.i, mint::raw(g.x));
			if constexpr (fixed_root) output.println(tree.all_prod().val());
			else output.println(tree.sum_from(g.root).val());
		}
		q -= count;
	}
	return 0;
}

#endif
