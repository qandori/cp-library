#include "tree/offline_dynamic_forest_sum.hpp"
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <random>
#include <utility>
#include <vector>

template <bool lazy>
void check(std::mt19937 &g, int n, int q, int mode) {
	using Value = std::int64_t;
	std::vector<Value> a(n);
	auto delta = [&] { return Value(g() % 2000000001) - 1000000000; };
	for (auto &x : a) x = delta();
	OfflineDynamicForestSum<Value, lazy> tree(a);
	if (mode & 1) tree.reserve(n + q);
	std::vector<std::vector<int>> graph(n);
	std::vector<std::pair<int, int>> edges;
	std::vector<Value> expected;
	auto link = [&](int x, int y) {
		if (g() & 1) std::swap(x, y);
		edges.emplace_back(x, y);
		graph[x].push_back(y);
		graph[y].push_back(x);
		tree.link(x, y);
	};
	auto component = [&](int v, int avoid = -1) {
		std::vector<int> out{v};
		std::vector<bool> seen(n);
		seen[v] = true;
		if (avoid >= 0) seen[avoid] = true;
		for (int i = 0; i < int(out.size()); ++i) for (int u : graph[out[i]]) if (!seen[u]) {
			seen[u] = true;
			out.push_back(u);
		}
		return out;
	};
	auto ask = [&](int x, int p = -1) {
		Value s = 0;
		for (int v : component(x, p)) s += a[v];
		int id = p < 0 ? tree.query_sum(x) : tree.query_subtree_sum(p, x);
		assert(id == int(expected.size()));
		expected.push_back(s);
	};
	for (int i = 1; i < n; ++i) if (mode < 3 || g() % 4) link(i, mode == 0 ? i - 1 : mode == 1 ? 0 : g() % i);
	for (int i = 0; i < q; ++i) {
		int x = g() % n, y = g() % n;
		int t = g() % 10;
		if (t < 3) {
			if (edges.size() + 1 < a.size()) {
				auto set = component(x);
				if (std::find(set.begin(), set.end(), y) == set.end()) link(x, y);
			}
		} else if ((t <= 4 || t >= 8) && !edges.empty()) {
			int at = g() % edges.size();
			auto [u, v] = edges[at];
			if (g() & 1) std::swap(u, v);
			if (t <= 4) {
				tree.cut(u, v);
				std::erase(graph[u], v);
				std::erase(graph[v], u);
				edges[at] = edges.back();
				edges.pop_back();
				if (i % 7 == 4) link(v, u);
			} else if (lazy && t == 8) {
				if constexpr (lazy) {
					Value w = delta();
					tree.add_subtree(v, u, w);
					for (int z : component(u, v)) a[z] += w;
				}
			} else ask(v, u);
		} else if (t == 5) {
			Value w = delta();
			tree.add(x, w);
			a[x] += w;
		} else if (t == 6 && lazy) {
			if constexpr (lazy) {
				Value w = delta();
				tree.add_component(x, w);
				for (int u : component(x)) a[u] += w;
			}
		} else ask(x);
		if (i == 4 || i == 127) assert(tree.solve() == expected);
	}
	for (int i = 0; i < n; ++i) ask(i);
	for (auto [u, v] : edges) { ask(u, v); ask(v, u); }
	assert(tree.solve() == expected);
	auto copy = tree;
	ask(0);
	assert(tree.solve() == expected);
	expected.pop_back();
	assert(copy.solve() == expected);
}

void path() {
	using T = std::int64_t;
	const int n = 8192;
	OfflineDynamicForestSum<T> tree(std::vector<T>(n, 1));
	for (int i = 1; i < n; ++i) tree.link(i - 1, i);
	std::vector<T> expected;
	std::mt19937 gen(4872);
	for (int i = 0; i < 4 * n; ++i) {
		int v = 1 + gen() % (n - 1);
		tree.cut(v - 1, v);
		tree.link(0, n - 1);
		tree.query_subtree_sum(n - 1, 0);
		expected.push_back(v);
		tree.cut(n - 1, 0);
		tree.link(v, v - 1);
		tree.query_subtree_sum(v - 1, v);
		expected.push_back(n - v);
	}
	assert(tree.solve() == expected);
}

int main() {
	assert(OfflineDynamicForestSum<int>({}).solve().empty());
	OfflineDynamicForestSum<long long, true> tree({1, 2, 4, 8});
	tree.link(0, 1);
	tree.link(1, 2);
	tree.add_subtree(0, 1, 3);
	int a = tree.query_subtree_sum(0, 1);
	tree.cut(1, 2);
	tree.link(2, 3);
	int b = tree.query_sum(3);
	auto answer = tree.solve();
	assert(answer[a] == 12 && answer[b] == 15);
	std::mt19937 g(148275);
	for (int r = 0; r < 3; ++r) for (int n : {1, 2, 5, 17, 46, 107}) for (int mode = 0; mode < 4; ++mode) {
		check<true>(g, n, 400, mode);
		check<false>(g, n, 400, mode);
	}
	path();
}
