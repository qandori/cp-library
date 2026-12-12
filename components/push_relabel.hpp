#ifndef PUSH_RELABEL_HPP
#define PUSH_RELABEL_HPP

#include "flow_graph.hpp"
#include <cstdint>

namespace flow_detail {
template<class Cap, class Excess> Cap push_relabel_run(Graph<Cap>& graph, int s, int t) {
	int n = graph.n;
	assert(n <= std::numeric_limits<int>::max() / 2 - 1);
	std::vector<Excess> excess(n);
	std::vector<int> height(n), current(n), count(n), head(n, -1), next(n), queue(n);
	int highest = -1, tallest = 0;
	std::size_t work = 0, threshold = 4 * graph.arcs.size() + n;
	auto activate = [&](int v) {
		int h = height[v];
		next[v] = head[h], head[h] = v;
		highest = std::max(highest, h);
	};
	auto global = [&](int root) {
		std::fill(height.begin(), height.end(), n);
		std::fill(count.begin(), count.end(), 0);
		std::copy_n(graph.start.begin(), n, current.begin());
		height[root] = 0;
		int first = 0, last = 0;
		queue[last++] = root;
		while (first < last) {
			int v = queue[first++];
			++count[height[v]];
			tallest = height[v];
			for (int j = graph.start[v]; j < graph.start[v + 1]; ++j) {
				int i = graph.order[j], u = graph.arcs[i].to;
				if (height[u] == n && u != s && u != t && graph.arcs[i ^ 1].cap)
					height[u] = height[v] + 1, queue[last++] = u;
			}
		}
		work = 0;
	};
	global(t);
	for (int j = graph.start[s]; j < graph.start[s + 1]; ++j) {
		int i = graph.order[j];
		auto& e = graph.arcs[i];
		if (!e.cap || height[e.to] == n) continue;
		if (!excess[e.to] && e.to != t) activate(e.to);
		excess[e.to] += e.cap, graph.arcs[i ^ 1].cap += e.cap, e.cap = 0;
	}
	bool pending = false;
	for (int root : {t, s}) {
		if (root == s) {
			if (!pending) break;
			global(s);
			for (int v = 0; v < n; ++v) if (v != s && v != t && excess[v]) activate(v);
		}
		while (highest >= 0) {
			if (head[highest] < 0) { --highest; continue; }
			int v = head[highest];
			head[highest] = next[v];
			int end = graph.start[v + 1];
			while (excess[v]) {
				int &j = current[v];
				if (j == end) {
					int old = height[v], value = n;
					if (--count[old] == 0 && root == t) {
						if (tallest > old) {
							for (int& h : height) if (h > old) h = n;
							std::fill(count.begin() + old, count.begin() + tallest + 1, 0);
						}
						tallest = old - 1;
					} else {
						for (int k = graph.start[v]; k < end; ++k) {
							const auto& e = graph.arcs[graph.order[k]];
							if (e.cap && height[e.to] + 1 < value) value = height[e.to] + 1, j = k;
						}
						work += end - graph.start[v];
					}
					if (value == n) {
						assert(root == t);
						height[v] = n;
						pending = true;
						break;
					}
					++count[value], height[v] = value;
					tallest = std::max(tallest, value);
					continue;
				}
				++work;
				int i = graph.order[j];
				auto& e = graph.arcs[i];
				if (!e.cap || height[v] != height[e.to] + 1) { ++j; continue; }
				if (!excess[e.to] && e.to != root) activate(e.to);
				Cap amount = Cap(std::min(excess[v], Excess(e.cap)));
				e.cap -= amount, graph.arcs[i ^ 1].cap += amount;
				excess[v] -= amount, excess[e.to] += amount;
			}
			if (work >= threshold) {
				global(root);
				std::fill(head.begin(), head.end(), -1);
				highest = -1;
				for (int u = 0; u < n; ++u) if (u != s && u != t && excess[u]) {
					if (height[u] < n) activate(u);
					else pending = true;
				}
			}
		}
	}
	assert(excess[t] <= Excess(std::numeric_limits<Cap>::max()));
	return Cap(excess[t]);
}
template<class Cap> Cap push_relabel(Graph<Cap>& graph, int s, int t) {
	graph.build();
	if (graph.start[s] == graph.start[s + 1] || graph.start[t] == graph.start[t + 1]) return Cap(0);
	if constexpr (sizeof(Cap) <= 4) return push_relabel_run<Cap, std::uint64_t>(graph, s, t);
	else {
		if (graph.start[s + 1] - graph.start[s] > graph.n) return push_relabel_run<Cap, __uint128_t>(graph, s, t);
		__uint128_t total = 0;
		for (int j = graph.start[s]; j < graph.start[s + 1]; ++j) {
			const auto& e = graph.arcs[graph.order[j]];
			if (e.to != s) total += e.cap;
		}
		if (!total) return Cap(0);
		if (total <= std::numeric_limits<std::uint64_t>::max()) return push_relabel_run<Cap, std::uint64_t>(graph, s, t);
		return push_relabel_run<Cap, __uint128_t>(graph, s, t);
	}
}
}

#endif
