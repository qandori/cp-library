#ifndef MIN_COST_FLOW_HPP
#define MIN_COST_FLOW_HPP

#include "../components/flow_graph.hpp"
#include "../components/min_cost_circulation.hpp"
#include "../components/min_cost_simplex.hpp"
#include "../components/RadixHeap.hpp"
#include <cstdint>
#include <type_traits>
#include <utility>

template<class Cap = std::int64_t, class Cost = std::int64_t,
	class Total = std::conditional_t<std::is_floating_point_v<Cost>, Cost, __int128_t>>
class MinCostFlow {
	static constexpr bool fractional = std::is_floating_point_v<Cost>;
	static_assert(std::is_integral_v<Cap> && !std::is_same_v<Cap, bool> && sizeof(Cap) <= 8);
	static_assert(fractional || (std::is_integral_v<Cost> && std::is_signed_v<Cost> && sizeof(Cost) <= 8));
	static_assert(fractional ? std::is_floating_point_v<Total> : std::numeric_limits<Total>::is_integer && std::numeric_limits<Total>::is_signed);
	using Distance = std::conditional_t<fractional, long double, Cost>;
	using Accumulator = std::conditional_t<fractional, long double, Total>;
	struct Empty {};
	flow_detail::Graph<Cap> graph_;
	std::vector<Cost> cost_;
	std::vector<Distance> potential_;
	[[no_unique_address]] std::conditional_t<std::is_same_v<Cost, Distance>, Empty, std::vector<Cost>> public_potential_;
	bool valid_ = false, zero_flow_ = true;
	void vertex([[maybe_unused]] int v) const { assert(0 <= v && v < graph_.n); }
	int index(int i) const { assert(0 <= i && std::size_t(i) < graph_.arcs.size() / 2); return 2 * i; }
	bool relax(int from, int to, int i) {
		Distance next = potential_[from] + cost_[i];
		if constexpr (fractional) {
			if (flow_detail::reduced_cost(Distance(cost_[i]), potential_[from], potential_[to]) >= 0) return false;
		} else if (next >= potential_[to]) return false;
		potential_[to] = next;
		return true;
	}
	void initialize() {
		if (valid_) return;
		auto& g = graph_;
		potential_.assign(g.n, Distance(0));
		int step = zero_flow_ ? 2 : 1;
		for (int round = 0; round < 2; ++round) {
			bool changed = false;
			for (int i = 0; i < int(cost_.size()); i += step)
				if (g.arcs[i].cap) changed |= relax(g.arcs[i ^ 1].to, g.arcs[i].to, i);
			if (!changed) { valid_ = true; return; }
		}
		g.build();
		std::vector<int> degree(g.n), queue;
		queue.reserve(g.n);
		for (int i = 0; i < int(cost_.size()); i += step)
			if (g.arcs[i].cap) ++degree[g.arcs[i].to];
		for (int v = 0; v < g.n; ++v) if (!degree[v]) queue.push_back(v);
		for (std::size_t head = 0; head < queue.size(); ++head) {
			int v = queue[head];
			for (int j = g.start[v]; j < g.start[v + 1]; ++j) {
				int i = g.order[j], to = g.arcs[i].to;
				if (!g.arcs[i].cap) continue;
				relax(v, to, i);
				if (!--degree[to]) queue.push_back(to);
			}
		}
		int remaining = g.n - int(queue.size());
		bool changed = false;
		for (int round = 0; round < remaining; ++round) {
			changed = false;
			for (int i = 0; i < int(cost_.size()); i += step) {
				int from = g.arcs[i ^ 1].to;
				if (g.arcs[i].cap && degree[from]) changed |= relax(from, g.arcs[i].to, i);
			}
			if (!changed) break;
		}
		assert(!changed);
		valid_ = true;
	}
	static Distance mark(Distance d) {
		if constexpr (fractional) return -d;
		else return Distance(~d);
	}
	static bool marked(Distance d) {
		if constexpr (fractional) return std::signbit(d);
		else return d < 0;
	}
	bool sparse() const { return graph_.arcs.size() < std::size_t(graph_.n) / 8; }
	template<class Report> std::pair<Cap, Accumulator> run(int s, int t, Cap limit, Report report, int rounds = -1) {
		vertex(s), vertex(t);
		assert(s != t && limit >= 0);
		if (!limit) return {0, 0};
		graph_.build();
		initialize();
		auto& g = graph_;
		const Distance inf = std::numeric_limits<Distance>::max();
		std::vector<Distance> distance(g.n, inf);
		const bool reset_edges = sparse();
		std::vector<int> parent(g.n), zero, settled;
		zero.reserve(g.n), settled.reserve(g.n);
		using State = std::pair<Distance, int>;
		std::conditional_t<fractional, DaryHeap<State, std::greater<State>, 4>, RadixHeap<Cost>> heap;
		Cap sent = 0;
		Accumulator total = 0;
		Distance last_price = 0;
		int streak = 0, batches = 0;
		while (sent < limit && rounds != 0) {
			if (sent && reset_edges) {
				for (const auto& e : g.arcs) distance[e.to] = inf;
			} else if (sent) std::fill(distance.begin(), distance.end(), inf);
			zero.clear(), settled.clear(), heap.clear();
			distance[s] = 0;
			zero.push_back(s);
			while (!zero.empty() || !heap.empty()) {
				int v;
				if (!zero.empty()) v = zero.back(), zero.pop_back();
				else {
					auto [d, u] = heap.pop_value();
					if (d != distance[u]) continue;
					v = u;
				}
				Distance d = distance[v];
				distance[v] = mark(d);
				settled.push_back(v);
				if (v == t) break;
				for (int j = g.start[v]; j < g.start[v + 1]; ++j) {
					int i = g.order[j];
					const auto& e = g.arcs[i];
					if (!e.cap || marked(distance[e.to])) continue;
					Distance reduced = flow_detail::reduced_cost(Distance(cost_[i]), potential_[v], potential_[e.to]);
					if constexpr (fractional) reduced = std::max(Distance(0), reduced);
					else assert(reduced >= 0);
					if (reduced >= inf - d) continue;
					Distance next = d + reduced;
					if (next >= distance[e.to]) continue;
					distance[e.to] = next, parent[e.to] = i;
					if (!reduced) zero.push_back(e.to);
					else heap.push({next, e.to});
				}
			}
			if (!marked(distance[t])) break;
			Distance best = mark(distance[t]);
			if (best) for (int v : settled) potential_[v] -= best - mark(distance[v]);
			Cap amount = limit - sent;
			for (int v = t; v != s; v = g.arcs[parent[v] ^ 1].to) amount = std::min(amount, g.arcs[parent[v]].cap);
			zero_flow_ = false;
			Distance price = 0;
			for (int v = t; v != s; v = g.arcs[parent[v] ^ 1].to) {
				int i = parent[v];
				g.arcs[i].cap -= amount, g.arcs[i ^ 1].cap += amount;
				if constexpr (fractional) price += cost_[i];
			}
			if constexpr (!fractional) {
				price = potential_[t] - potential_[s];
				streak = price == last_price ? streak + 1 : 1;
				last_price = price;
				if (streak == 4 && (rounds < 0 || batches < 2) && amount < limit - sent) {
					auto tight = [&](int i) {
						return __int128_t(cost_[i]) + potential_[g.arcs[i ^ 1].to] == potential_[g.arcs[i].to];
					};
					amount += flow_detail::dinic<true>(g, s, t, Cap(limit - sent - amount), tight);
					if (rounds > 0) ++batches;
					streak = 0;
				}
			}
			sent += amount;
			if constexpr (!fractional && std::is_integral_v<Total> && sizeof(Total) < 16)
				total = Total(__int128_t(total) + __int128_t(amount) * price);
			else total += Accumulator(amount) * Accumulator(price);
			report(sent, total, price);
			if (rounds > 0) --rounds;
		}
		return {sent, total};
	}

  public:
	using capacity_type = Cap;
	using cost_type = Cost;
	using total_type = Total;
	struct Edge { int from, to; Cap cap, flow; Cost cost; };
	explicit MinCostFlow(int n = 0) : graph_(n) {}
	int size() const { return graph_.n; }
	int edge_count() const { return int(cost_.size() / 2); }
	void reserve(std::size_t m) { graph_.reserve(m); cost_.reserve(2 * m); }
	int add_edge(int from, int to, Cap cap, Cost cost) {
		if constexpr (fractional) assert(std::isfinite(cost));
		else assert(cost > std::numeric_limits<Cost>::min());
		int id = graph_.add_edge(from, to, cap);
		cost_.push_back(cost), cost_.push_back(-cost);
		if (!zero_flow_) valid_ = false;
		else if (valid_ && cap) {
			if constexpr (fractional) valid_ = flow_detail::reduced_cost(Distance(cost), potential_[from], potential_[to]) >= 0;
			else {
				__int128_t next = __int128_t(cost) + potential_[from];
				valid_ = next >= std::numeric_limits<Cost>::lowest() && next <= std::numeric_limits<Cost>::max()
					&& next >= potential_[to] && next - potential_[to] <= std::numeric_limits<Cost>::max();
			}
		}
		return id;
	}
	Edge get_edge(int i) const {
		int j = index(i);
		const auto& a = graph_.arcs[j];
		const auto& b = graph_.arcs[j ^ 1];
		return {b.to, a.to, Cap(a.cap + b.cap), b.cap, cost_[j]};
	}
	std::vector<Edge> edges() const {
		std::vector<Edge> result;
		result.reserve(edge_count());
		for (int i = 0; i < edge_count(); ++i) result.push_back(get_edge(i));
		return result;
	}
	void reset_flow() { graph_.reset_flow(); valid_ = false; zero_flow_ = true; }
	const std::vector<Cost>& potentials() {
		initialize();
		if constexpr (std::is_same_v<Cost, Distance>) return potential_;
		else {
			public_potential_.assign(potential_.begin(), potential_.end());
			return public_potential_;
		}
	}
	std::pair<Cap, Total> flow(int s, int t, Cap limit = std::numeric_limits<Cap>::max()) {
		int count = 0, budget = 8;
		if constexpr (!fractional) {
			if (sparse()) budget = std::max(budget, edge_count());
		}
		auto result = run(s, t, limit, [&](Cap, Accumulator, Distance) { ++count; }, budget);
		if (count == budget && result.first < limit) {
			Cap remaining = limit - result.first;
			std::pair<Cap, Accumulator> extra;
			if constexpr (fractional) extra = flow_detail::scaling_flow<Cap, Cost, Accumulator>(graph_, cost_, s, t, remaining);
			else {
				auto simplex = flow_detail::simplex_flow<Cap, Cost, Total>(graph_, cost_, s, t, remaining);
				extra = simplex ? *simplex : flow_detail::scaling_flow<Cap, Cost, Total>(graph_, cost_, s, t, remaining);
			}
			result.first += extra.first, result.second += extra.second;
			valid_ = false;
		}
		return result;
	}
	std::vector<std::pair<Cap, Total>> slope(int s, int t, Cap limit = std::numeric_limits<Cap>::max()) {
		std::vector<std::pair<Cap, Total>> result{{Cap(0), Total(0)}};
		Distance previous = 0;
		bool first = true;
		run(s, t, limit, [&](Cap sent, Accumulator total, Distance price) {
			if (!first && previous == price) result.pop_back();
			result.emplace_back(sent, total);
			previous = price, first = false;
		});
		return result;
	}
};

#endif
