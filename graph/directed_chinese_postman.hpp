#ifndef DIRECTED_CHINESE_POSTMAN_HPP
#define DIRECTED_CHINESE_POSTMAN_HPP

#include "../components/chinese_postman.hpp"
#include "../components/scc_core.hpp"
#include "../flow/min_cost_flow.hpp"

class DirectedChinesePostman {
	using Graph = chinese_postman_detail::Graph;
	Graph graph_;

  public:
	using weight_type = chinese_postman_detail::Weight;
	using cost_type = chinese_postman_detail::Cost;
	using Result = chinese_postman_detail::Result;
	using Tour = chinese_postman_detail::Tour;

	explicit DirectedChinesePostman(int n = 0) : graph_(n) {}
	int size() const { return graph_.n; }
	int edge_count() const { return int(graph_.edges.size()); }
	int add_edge(int from, int to, weight_type w) {
		assert(from == to || 4 * (cost_type(size()) + 2) * w <= std::numeric_limits<weight_type>::max());
		return graph_.add_edge(from, to, w);
	}
	std::optional<Result> solve() const {
		if (!edge_count()) return Result{0, {}};
		auto [count, component] = scc_detail::ids(size(), graph_.endpoints());
		int active = component[graph_.edges.front().from], arcs = 0;
		std::vector<int> balance(size());
		for (auto [u, v, w] : graph_.edges) {
			if (component[u] != active || component[v] != active) return std::nullopt;
			if (u != v) ++balance[v], --balance[u], ++arcs;
		}
		int demand = 0, terminals = 0;
		for (int b : balance) {
			if (b > 0) demand += b;
			terminals += b != 0;
		}
		auto result = graph_.base_result();
		if (!demand) return result;
		int source = size(), sink = source + 1;
		MinCostFlow<int, weight_type, cost_type> flow(size() + 2);
		const auto flow_edges = std::size_t(arcs) + terminals;
		if (flow_edges >= std::size_t(Graph::edge_limit)) throw std::length_error("Chinese Postman flow graph is too large");
		flow.reserve(flow_edges);
		for (auto [u, v, w] : graph_.edges) if (u != v) flow.add_edge(u, v, demand, w);
		for (int v = 0; v < size(); ++v) {
			if (balance[v] > 0) flow.add_edge(source, v, balance[v], 0);
			if (balance[v] < 0) flow.add_edge(v, sink, -balance[v], 0);
		}
		auto [sent, cost] = flow.flow(source, sink, demand);
		assert(sent == demand);
		result.cost += cost;
		for (int id = 0, arc = 0; id < edge_count(); ++id) {
			const auto &e = graph_.edges[id];
			if (e.from != e.to) result.multiplicity[id] += flow.get_edge(arc++).flow;
		}
		return result;
	}
	std::optional<Tour> solve_tour(int start = -1) const {
		assert(start == -1 || (0 <= start && start < size()));
		auto result = solve();
		if (!result) return std::nullopt;
		return graph_.tour<true>(std::move(*result), start);
	}
};

#endif
