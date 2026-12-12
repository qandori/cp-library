#include "graph/directed_chinese_postman.hpp"
#include "graph/undirected_chinese_postman.hpp"
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <functional>
#include <limits>
#include <optional>
#include <queue>
#include <random>
#include <utility>
#include <vector>

using Cost = __int128_t;
struct Edge { int u, v; std::int64_t weight; };

template<bool Directed>
std::optional<Cost> brute(int n, const std::vector<Edge> &edges) {
	if (edges.empty()) return 0;
	const int full = (1 << edges.size()) - 1, start = edges.front().u;
	constexpr auto inf = std::numeric_limits<Cost>::max();
	std::vector<Cost> distance(n * (full + 1), inf);
	using State = std::pair<Cost, int>;
	std::priority_queue<State, std::vector<State>, std::greater<State>> queue;
	queue.emplace(0, start);
	distance[start] = 0;
	while (!queue.empty()) {
		auto [d, state] = queue.top();
		queue.pop();
		if (d != distance[state]) continue;
		int v = state % n, mask = state / n;
		if (v == start && mask == full) return d;
		for (int id = 0; id < int(edges.size()); ++id) {
			auto [u, to, w] = edges[id];
			if (!Directed && v == to) std::swap(u, to);
			if (u != v) continue;
			int next = (mask | (1 << id)) * n + to;
			if (d + w >= distance[next]) continue;
			distance[next] = d + w;
			queue.emplace(d + w, next);
		}
	}
	return std::nullopt;
}

template<bool Directed, class Graph>
void check(int n, const std::vector<Edge> &edges) {
	Graph graph(n);
	assert(graph.size() == n);
	for (int id = 0; id < int(edges.size()); ++id) {
		auto [u, v, w] = edges[id];
		assert(graph.add_edge(u, v, w) == id);
	}
	assert(graph.edge_count() == int(edges.size()));
	auto expected = brute<Directed>(n, edges);
	auto result = graph.solve();
	assert(bool(result) == bool(expected));
	if (result) {
		assert(result->cost == *expected && result->multiplicity.size() == edges.size());
		std::vector<int> degree(n);
		Cost cost = 0;
		for (std::size_t i = 0; i < edges.size(); ++i) {
			int count = result->multiplicity[i];
			auto [u, v, w] = edges[i];
			assert(count > 0);
			cost += Cost(w) * count;
			degree[u] += count;
			degree[v] += Directed ? -count : count;
		}
		assert(cost == *expected);
		for (int d : degree) assert((Directed ? d : d % 2) == 0);
	}
	for (int start = -1; start < n; ++start) {
		int first = start;
		if (first == -1 && n) {
			first = edges.empty() ? 0 : n;
			for (auto [u, v, w] : edges) first = std::min({first, u, v});
		}
		bool valid = edges.empty() || std::any_of(edges.begin(), edges.end(),
			[&](const Edge &e) { return e.u == first || e.v == first; });
		auto tour = graph.solve_tour(start);
		assert(bool(tour) == (bool(expected) && valid));
		if (!tour) continue;
		assert(tour->cost == *expected);
		assert(tour->vertices.size() == tour->edges.size() + (n != 0));
		if (n) assert(tour->vertices.front() == first && tour->vertices.back() == first);
		std::vector<int> counts(edges.size());
		Cost cost = 0;
		for (std::size_t i = 0; i < tour->edges.size(); ++i) {
			int id = tour->edges[i], from = tour->vertices[i], to = tour->vertices[i + 1];
			assert(0 <= id && id < int(edges.size()));
			auto [u, v, w] = edges[id];
			assert((from == u && to == v) || (!Directed && from == v && to == u));
			cost += w;
			++counts[id];
		}
		assert(cost == *expected);
		for (int count : counts) assert(count > 0);
	}
}

template<bool Directed, class Graph>
void cases() {
	check<Directed, Graph>(0, {});
	check<Directed, Graph>(3, {});
	check<Directed, Graph>(3, { {0, 0, 2}, {2, 2, 3} });
	check<Directed, Graph>(4, { {2, 3, 2}, {2, 3, 0}, {3, 2, 1}, {3, 3, 2} });
	const auto maximum = std::numeric_limits<std::int64_t>::max();
	const auto weight = maximum / (Directed ? 20 : 3);
	check<Directed, Graph>(3, { {0, 0, maximum}, {0, 0, maximum}, {0, 1, weight}, {1, 0, weight - 1}, {0, 1, 0} });

	std::vector<std::pair<int, int>> pairs;
	for (int u = 0; u < 3; ++u)
		for (int v = Directed ? 0 : u; v < 3; ++v) pairs.emplace_back(u, v);
	for (int mask = 0; mask < (1 << pairs.size()); ++mask) {
		std::vector<Edge> edges;
		for (int i = 0; i < int(pairs.size()); ++i) if (mask >> i & 1)
			edges.push_back({pairs[i].first, pairs[i].second, i % 3});
		check<Directed, Graph>(3, edges);
	}
	std::mt19937 random(20261207);
	for (int trial = 0; trial < 700; ++trial) {
		int n = 1 + random() % 5, m = random() % 9;
		std::vector<Edge> edges;
		for (int i = 0; i < m; ++i)
			edges.push_back({int(random() % n), int(random() % n), std::int64_t(random() % 6)});
		check<Directed, Graph>(n, edges);
	}
}

int main() {
	cases<false, UndirectedChinesePostman>();
	cases<true, DirectedChinesePostman>();
	DirectedChinesePostman wheel(13);
	for (int v = 1; v < wheel.size(); ++v) {
		wheel.add_edge(0, v, v);
		wheel.add_edge(0, v, v + 1);
		wheel.add_edge(v, 0, v + 2);
	}
	auto result = wheel.solve();
	assert(result && result->cost == 4 * 78 + 5 * 12);
	for (int v = 1; v < wheel.size(); ++v) assert(result->multiplicity[3 * v - 1] == 2);

	DirectedChinesePostman repeated(65);
	for (int i = 0; i < 64; ++i) repeated.add_edge(i, (i + 1) % 64, 1);
	for (int i = 0; i < 100; ++i) repeated.add_edge(0, 1, 1);
	auto counts = repeated.solve();
	auto tour = repeated.solve_tour(42);
	assert(counts && tour && tour->vertices.front() == 42 && tour->vertices.back() == 42);
	assert(tour->edges.size() == 64 * 101 && tour->cost == 64 * 101);
	std::vector<int> used(repeated.edge_count());
	for (int id : tour->edges) ++used[id];
	assert(used == counts->multiplicity && !repeated.solve_tour(64));

	constexpr int n = 33000;
	DirectedChinesePostman long_tour(n);
	for (int v = 0; v < n; ++v) long_tour.add_edge(v, (v + 1) % n, 1);
	for (int i = 0; i < n; ++i) long_tour.add_edge(0, 1, 1);
	auto compact = long_tour.solve();
	assert(compact && compact->cost == Cost(n) * (n + 1));
	bool too_long = false;
	try { long_tour.solve_tour(); }
	catch (const std::length_error &) { too_long = true; }
	assert(too_long);
}
