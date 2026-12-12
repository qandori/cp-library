#ifndef FLOW_GRAPH_HPP
#define FLOW_GRAPH_HPP

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <limits>
#include <vector>

namespace flow_detail {
template<class Cap> struct Graph {
	struct Arc { int to; Cap cap; };
	int n;
	std::vector<Arc> arcs;
	std::vector<int> start, order;
	bool built = false;
	explicit Graph(int n = 0) : n(n) { assert(n >= 0); }
	void reserve(std::size_t m) { assert(m <= std::size_t(std::numeric_limits<int>::max() / 2)); arcs.reserve(2 * m); }
	int add_edge(int from, int to, Cap cap) {
		assert(0 <= from && from < n && 0 <= to && to < n && cap >= 0);
		assert(arcs.size() <= std::size_t(std::numeric_limits<int>::max() - 2));
		int id = int(arcs.size());
		arcs.push_back({to, cap});
		arcs.push_back({from, Cap(0)});
		built = false;
		return id / 2;
	}
	void build() {
		if (built) return;
		start.assign(std::size_t(n) + 1, 0);
		for (std::size_t i = 0; i < arcs.size(); ++i) ++start[arcs[i ^ 1].to + 1];
		for (int v = 0; v < n; ++v) start[v + 1] += start[v];
		order.resize(arcs.size());
		for (int i = 0; i < int(arcs.size()); ++i) order[start[arcs[i ^ 1].to]++] = i;
		std::move_backward(start.begin(), start.end() - 1, start.end());
		start[0] = 0;
		built = true;
	}
	void reset_flow() {
		for (std::size_t i = 0; i < arcs.size(); i += 2) arcs[i].cap += arcs[i + 1].cap, arcs[i + 1].cap = 0;
	}
};

template<bool Single = false, class Cap, class Allow>
[[gnu::noinline]] Cap dinic(Graph<Cap>& g, int s, int t, Cap limit, Allow allow) {
	std::vector<int> level(g.n), iter(g.n), queue(g.n);
	struct Frame { int v; Cap limit, sent; };
	std::vector<Frame> stack;
	stack.reserve(g.n);
	Cap total = 0;
	while (total < limit) {
		std::fill(level.begin(), level.end(), -1);
		level[s] = 0;
		int head = 0, tail = 0;
		queue[tail++] = s;
		while (head < tail && level[t] < 0) {
			int v = queue[head++];
			for (int i = g.start[v]; i < g.start[v + 1]; ++i) {
				const auto& e = g.arcs[g.order[i]];
				if (!e.cap || level[e.to] >= 0 || !allow(g.order[i])) continue;
				level[e.to] = level[v] + 1;
				queue[tail++] = e.to;
			}
		}
		if (level[t] < 0) break;
		std::copy_n(g.start.begin(), g.n, iter.begin());
		stack.push_back({t, Cap(limit - total), Cap(0)});
		while (!stack.empty()) {
			auto& frame = stack.back();
			int v = frame.v;
			if (v == s || frame.sent == frame.limit || iter[v] == g.start[v + 1]) {
				Cap sent = v == s ? frame.limit : frame.sent;
				if (sent < frame.limit) level[v] = g.n;
				stack.pop_back();
				if (stack.empty()) { total += sent; break; }
				auto& parent = stack.back();
				int id = g.order[iter[parent.v]];
				g.arcs[id].cap += sent, g.arcs[id ^ 1].cap -= sent;
				parent.sent += sent;
				if (parent.sent < parent.limit) ++iter[parent.v];
			} else {
				int id = g.order[iter[v]], u = g.arcs[id].to;
				if (level[u] < 0 || level[u] >= level[v] || !g.arcs[id ^ 1].cap || !allow(id ^ 1)) ++iter[v];
				else stack.push_back({u, std::min<Cap>(frame.limit - frame.sent, g.arcs[id ^ 1].cap), Cap(0)});
			}
		}
		if constexpr (Single) break;
	}
	return total;
}
}

#endif
