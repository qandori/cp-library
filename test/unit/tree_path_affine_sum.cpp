#include "tree/tree_path_affine_sum.hpp"
#include "math/mint.hpp"
#include <algorithm>
#include <bit>
#include <cassert>
#include <random>
#include <utility>
#include <vector>

using Tree = TreePathAffineSum<mint>;
using Fixed = TreePathAffineSum<mint, true>;
using Edge = Tree::Edge;

void verify(const Tree& tree, const Fixed& fixed, const std::vector<mint>& values, const std::vector<Edge>& edges) {
	int n = int(values.size());
	assert(tree.size() == n && tree.empty() == (n == 0));
	assert(fixed.size() == n && fixed.empty() == (n == 0));
	assert(fixed.all_prod() == tree.all_prod());
	std::vector<std::vector<std::pair<int, int>>> adj(n);
	for (int i = 0; i + 1 < n; ++i) {
		const auto& e = edges[i];
		adj[e.u].emplace_back(e.v, i), adj[e.v].emplace_back(e.u, i);
	}
	std::vector<int> parent(n), order(n), index(n);
	for (int root = 0; root < n; ++root) {
		order[0] = root;
		parent[root] = -1;
		int end = 1;
		for (int i = 0; i < n; ++i) {
			int v = order[i];
			for (auto [u, id] : adj[v]) if (u != parent[v]) {
				parent[u] = v, index[u] = id;
				order[end++] = u;
			}
		}
		mint sum = 0;
		for (int start = 0; start < n; ++start) {
			mint value = values[start];
			for (int v = start; v != root; v = parent[v]) {
				auto& e = edges[index[v]];
				value = e.a * value + e.b;
			}
			sum += value;
		}
		assert(tree.sum_from(root) == sum);
		if (!root) assert(tree.all_prod() == sum);
	}
}

template<bool ordered>
void verify_shape(int n, const weighted_heavy_paths_detail::HeavyPaths<ordered>& layout) {
	std::vector<int> height(n);
	int count = 0;
	for (int i = 0; i < n; ++i) {
		int head = ordered ? i : layout.order[i];
		if (!layout.is_head(head)) continue;
		int h = layout.fold(head, [&](int v) { ++count; return height[v]; },
			[&](int a, int b) { ++count; return 1 + std::max(a, b); });
		int p = layout.vertices[head].parent;
		if (p == -1) assert(h <= 5 * int(std::bit_width(unsigned(n))));
		else height[p] = std::max(height[p], 1 + h);
	}
	assert(count == layout.clusters);
}

void verify_layout(int n, const std::vector<Edge>& edges) {
	weighted_heavy_paths_detail::Layout layout(n, std::span<const Edge>(edges));
	weighted_heavy_paths_detail::OrderedLayout ordered(n, std::span<const Edge>(edges));
	assert(ordered.order == layout.order && ordered.clusters == layout.clusters);
	for (int i = 0; i < n; ++i) {
		const auto& x = layout.vertices[layout.order[i]];
		const auto& y = ordered.vertices[i];
		assert(y.size == x.size && y.edge == x.edge);
		assert(y.parent == -1 ? x.parent == -1 : i < y.parent && layout.order[y.parent] == x.parent);
		assert(y.heavy == -1 ? x.heavy == -1 : y.heavy < i && layout.order[y.heavy] == x.heavy);
	}
	verify_shape(n, layout);
	verify_shape(n, ordered);
}

int main() {
	Tree empty;
	assert(empty.empty() && empty.size() == 0 && empty.all_prod() == mint(0));
	assert(Tree({}, {}).empty());
	Fixed fixed_empty;
	assert(fixed_empty.empty() && fixed_empty.size() == 0 && fixed_empty.all_prod() == mint(0));
	assert(Fixed({}, {}).empty());
	verify_layout(0, {});
	{
		using Small = TreePathAffineSum<long long>;
		std::vector<long long> values{1, 2, 3};
		std::vector<Small::Edge> edges{ {1, 0, 2, 1}, {1, 2, -1, 4} };
		Small tree(values, edges);
		TreePathAffineSum<long long, true> fixed(values, edges);
		assert(fixed.all_prod() == 9);
		assert(tree.all_prod() == 9 && tree.sum_from(1) == 6 && tree.sum_from(2) == 6);
		tree.set_edge(0, 0, -3);
		fixed.set_edge(0, 0, -3);
		assert(fixed.all_prod() == -5);
		assert(tree.all_prod() == -5 && tree.sum_from(1) == 0 && tree.sum_from(2) == 12);
		tree.set_vertex(1, -1);
		fixed.set_vertex(1, -1);
		assert(fixed.all_prod() == -5);
		assert(tree.all_prod() == -5 && tree.sum_from(1) == -3 && tree.sum_from(2) == 15);
	}
	std::mt19937 rng(812762);
	auto random_value = [&]() -> mint { return rng() % 3 ? mint(int(rng() % 17) - 8) : mint(0); };
	for (int trial = 0; trial < 160; ++trial) {
		int n = trial % 26 + 1;
		std::vector<mint> values(n);
		for (auto& x : values) x = random_value();
		std::vector<Edge> edges;
		for (int v = 1; v < n; ++v) {
			int u = trial % 4 == 0 ? v - 1 : int(rng() % v);
			edges.push_back({u, v, random_value(), random_value()});
			if (rng() & 1) std::swap(edges.back().u, edges.back().v);
		}
		std::shuffle(edges.begin(), edges.end(), rng);
		Tree tree(values, edges);
		Fixed fixed(values, edges);
		verify_layout(n, edges);
		verify(tree, fixed, values, edges);
		for (int step = 0; step < 50; ++step) {
			int levels = step % 9;
			if (n == 1 || (rng() & 1)) {
				int v = rng() % n;
				tree.prefetch_vertex(v, levels);
				fixed.prefetch_vertex(v, levels);
				tree.set_vertex(v, values[v] = random_value());
				fixed.set_vertex(v, values[v]);
			} else {
				int e = rng() % (n - 1);
				tree.prefetch_edge(e, levels);
				fixed.prefetch_edge(e, levels);
				auto& x = edges[e];
				x.a = random_value(), x.b = random_value();
				tree.set_edge(e, x.a, x.b);
				fixed.set_edge(e, x.a, x.b);
			}
			verify(tree, fixed, values, edges);
		}
	}
	for (int shape = 0; shape < 5; ++shape) {
		const int n = 131073;
		std::vector<mint> values(n, 1);
		std::vector<Edge> edges;
		for (int i = 1; i < n; ++i) {
			int parent = shape == 0 ? i - 1 : shape == 1 ? 0 : shape == 2 ? (i - 1) / 2 :
				shape == 3 ? (i <= n / 2 ? i - 1 : i - n / 2) : int(rng() % i);
			edges.push_back({i, parent, 1, 0});
		}
		verify_layout(n, edges);
		Tree tree(values, edges);
		Fixed fixed(values, edges);
		assert(tree.all_prod() == mint(n) && fixed.all_prod() == mint(n));
		tree.set_vertex(0, 8);
		tree.set_edge(n - 2, 2, 3);
		fixed.set_vertex(0, 8);
		fixed.set_edge(n - 2, 2, 3);
		assert(tree.all_prod() == mint(n + 11) && fixed.all_prod() == mint(n + 11));
		assert(tree.sum_from(n - 1) == mint(5 * n + 10));
		for (int i = 0; i < 2048; ++i) {
			int v = rng() % n, e = rng() % (n - 1);
			mint x = random_value(), a = random_value(), b = random_value();
			fixed.set_vertex(v, x);
			tree.set_vertex(v, x);
			assert(fixed.all_prod() == tree.all_prod());
			fixed.set_edge(e, a, b);
			tree.set_edge(e, a, b);
			assert(fixed.all_prod() == tree.all_prod());
		}
	}
}
