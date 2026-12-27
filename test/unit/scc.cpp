#include "../../graph/scc.hpp"
#include <cassert>
#include <random>

void check(int n, const std::vector<std::pair<int, int>> &edges) {
	SCCGraph graph(n);
	std::vector<std::vector<bool>> reaches(n, std::vector<bool>(n));
	for (int v = 0; v < n; ++v) reaches[v][v] = true;
	for (auto [u, v] : edges) graph.add_edge(u, v), reaches[u][v] = true;
	for (int k = 0; k < n; ++k) for (int u = 0; u < n; ++u) for (int v = 0; v < n; ++v)
		reaches[u][v] = reaches[u][v] || (reaches[u][k] && reaches[k][v]);
	auto result = graph.decomposition();
	auto old = graph.scc();
	assert(result.size() == int(old.size()) && result.id.size() == std::size_t(n));
	std::vector<bool> seen(n);
	for (int id = 0; id < result.size(); ++id) {
		auto group = result[id];
		assert(std::vector<int>(group.begin(), group.end()) == old[id]);
		for (int v : group) { assert(result.id[v] == id && !seen[v]); seen[v] = true; }
	}
	for (int v = 0; v < n; ++v) assert(seen[v]);
	for (int u = 0; u < n; ++u) for (int v = 0; v < n; ++v) {
		assert((result.id[u] == result.id[v]) == (reaches[u][v] && reaches[v][u]));
		if (reaches[u][v]) assert(result.id[u] <= result.id[v]);
	}
	auto [dag, component] = graph.scc_dag();
	assert(dag.size() == std::size_t(result.size()) && component == result.id);
	std::vector<std::vector<bool>> expected(dag.size(), std::vector<bool>(dag.size()));
	for (auto [u, v] : edges) if (component[u] != component[v]) expected[component[u]][component[v]] = true;
	for (int from = 0; from < result.size(); ++from) {
		for (int to : dag[from]) {
			assert(from < to && to < result.size() && expected[from][to]);
			expected[from][to] = false;
		}
		assert(std::none_of(expected[from].begin(), expected[from].end(), [](bool exists) { return exists; }));
	}
	if (n % 2 == 0) {
		bool conflict = false;
		for (int v = 0; v < n; v += 2) conflict |= reaches[v][v ^ 1] && reaches[v ^ 1][v];
		auto paired = scc_detail::ids<true>(n, edges);
		if (conflict) assert(paired.first == -1 && paired.second.empty());
		else assert(paired.first == result.size() && paired.second == result.id);
	}
	auto copy = result;
	auto moved = std::move(result);
	assert(copy.id == moved.id && result.size() == 0);
	for (int id = 0; id < moved.size(); ++id) {
		auto a = moved[id], b = copy[id];
		assert(std::equal(a.begin(), a.end(), b.begin(), b.end()));
	}
}

void check_large(int n, const std::vector<std::pair<int, int>> &edges) {
	SCCGraph graph(n);
	graph.reserve(edges.size());
	for (auto [from, to] : edges) graph.add_edge(from, to);
	auto [count, id] = scc_detail::ids(n, edges);
	auto parts = graph.decomposition();
	assert(parts.size() == count && parts.vertices.size() == std::size_t(n));
	std::vector<bool> seen(count);
	for (int c = 0; c < count; ++c) {
		auto group = parts[c];
		assert(!group.empty() && std::is_sorted(group.begin(), group.end()));
		int expected = id[group.front()];
		assert(!seen[expected]);
		seen[expected] = true;
		for (int v : group) assert(id[v] == expected && parts.id[v] == c);
	}
	for (auto [u, v] : edges) assert(parts.id[u] <= parts.id[v]);
	assert(graph.scc_ids().second == parts.id);
}

void large_graphs() {
	constexpr int n = 16397;
	std::mt19937 random(1327);
	std::vector<std::pair<int, int>> edges;
	for (int m : {n / 16, n / 5, n / 5 + 1, n, n + n / 4, 4 * n - 1, 4 * n}) {
		while (int(edges.size()) < m) edges.emplace_back(random() % n, random() % n);
		check_large(n, edges);
	}
	edges.clear();
	for (int i = 0; i < n / 8; ++i) edges.emplace_back(i, i % 2 ? n - 1 - i / 256 : i / 256);
	check_large(n, edges);
	edges.clear();
	for (int v = 1; v + 2 < n; v += 32) {
		edges.emplace_back(v, v + 1);
		edges.emplace_back(v, v + 1);
		edges.emplace_back(v + 1, v);
		edges.emplace_back(v + 1, v + 2);
	}
	check_large(n, edges);
	edges.clear();
	for (int i = 0; i < n; ++i) edges.emplace_back(i, (i + 1) % n);
	check_large(n, edges);
	edges[2].second = 0;
	edges.back().second = 3;
	check_large(n, edges);
	edges.clear();
	for (int i = 0; i < n; ++i) edges.emplace_back(i, i);
	for (int i = 0; i < n / 2; i += 2) std::swap(edges[i].second, edges[n - 1 - i].second);
	check_large(n, edges);
	edges.clear();
	auto vertex = [](int i) { return i % 2 ? n - 1 - i / 2 : i / 2; };
	edges.emplace_back(0, 0);
	edges.emplace_back(vertex(n - 1), vertex(n - 1));
	for (int i = 1; i < n; ++i) edges.emplace_back(vertex(i), vertex(i - 1));
	check_large(n, edges);
	for (int i = 3; i < n; i += 4) edges.emplace_back(vertex(i - 3), vertex(i));
	check_large(n, edges);
	edges.clear();
	for (int i = 0; i < n; ++i) edges.emplace_back(i, (i + n / 2) % n);
	for (int i = 0; i < n / 4; ++i) edges.emplace_back(i, (i + n / 2) % n);
	check_large(n, edges);
	edges.clear();
	for (int i = 1; i < n; ++i) edges.emplace_back(0, i);
	for (int j = 1; j <= 255; ++j) {
		edges.emplace_back(j, 0);
		if (j == 1 || j == 127 || j == 128 || j == 255) check_large(n, edges);
	}
	edges.clear();
	for (int v = 0; v < n; v += 8) {
		edges.emplace_back(v, v);
		if (v + 4 >= n) break;
		edges.emplace_back(v, v + 1);
		edges.emplace_back(v, v + 1);
		edges.emplace_back(v + 1, v + 2);
		edges.emplace_back(v + 2, v + 1);
		edges.emplace_back(v + 2, v + 3);
		edges.emplace_back(v + 3, v + 4);
	}
	check_large(n, edges);
	edges.clear();
	for (int i = 0; i + 7 < n; i += 8) {
		edges.emplace_back(i, i + 1);
		edges.emplace_back(i + 1, i);
		edges.emplace_back(i, i + 2);
		edges.emplace_back(i + 2, i + 3);
		for (int j = 4; j < 8; ++j) edges.emplace_back(i + j, i + 1);
	}
	check_large(n, edges);
}

int main() {
	large_graphs();
	check(0, {});
	for (unsigned mask = 0; mask < 512; ++mask) {
		std::vector<std::pair<int, int>> edges;
		for (int u = 0; u < 3; ++u) for (int v = 0; v < 3; ++v) if ((mask >> (u * 3 + v)) & 1) edges.emplace_back(u, v);
		check(3, edges);
	}
	check(5, { {0, 1}, {1, 0}, {0, 0}, {0, 2}, {1, 3}, {1, 3}, {2, 3}, {3, 2}, {2, 4} });
	std::mt19937 random(29);
	for (int repeat = 0; repeat < 500; ++repeat) {
		int n = random() % 35;
		std::vector<std::pair<int, int>> edges;
		for (int i = 0, m = n ? random() % 150 : 0; i < m; ++i) edges.emplace_back(random() % n, random() % n);
		check(n, edges);
	}
	for (int repeat = 0; repeat < 200; ++repeat) {
		int n = random() % 40;
		std::vector<std::pair<int, int>> edges;
		for (int v = 0; v < n; ++v) if (random() % 3) edges.emplace_back(v, random() % n);
		std::shuffle(edges.begin(), edges.end(), random);
		check(n, edges);
	}
	check(6, { {5, 4}, {4, 3}, {3, 2}, {2, 1}, {1, 0} });
	check(6, { {0, 1}, {1, 0}, {2, 3}, {3, 2}, {4, 5}, {5, 4} });
	check(200, {});
	std::vector<std::pair<int, int>> cycle;
	for (int v = 0; v < 200; ++v) cycle.emplace_back(v, (v + 1) % 200);
	check(200, cycle);
}
