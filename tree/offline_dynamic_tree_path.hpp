#ifndef OFFLINE_DYNAMIC_TREE_PATH_HPP
#define OFFLINE_DYNAMIC_TREE_PATH_HPP

#include "../components/assert.hpp"
#include "../components/path_rope.hpp"
#include "link_cut_tree.hpp"
#include <algorithm>
#include <bit>
#include <cstddef>
#include <limits>
#include <utility>
#include <vector>

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC push_options
#pragma GCC optimize("O3")
#endif

template <class S, auto op, auto e, bool commutative = false>
class OfflineDynamicTreePath {
	struct Event { int u, v, w, x; };
	using Edge = std::pair<int, int>;
	std::vector<Event> events;
	std::vector<S> initial, updates;
	std::vector<Edge> edges;
	int queries = 0;
	struct Layout {
		std::vector<int> count, next, depth, order;
		Layout(int n, const std::vector<Edge> &edges) : count(n), next(n) {
			for (auto [u, v] : edges) {
				assert(0 <= u && u < n && 0 <= v && v < n && u != v);
				++count[u], ++count[v];
				next[u] ^= v, next[v] ^= u;
			}
		}
		bool strip(const std::vector<Event> &events) {
			int n = int(next.size());
			std::vector<unsigned char> marked(n);
			for (auto [u, v, w, x] : events) if (w >= 0) marked[u] = marked[v] = marked[w] = marked[x] = 1;
			std::vector<int> fringe;
			if (std::any_of(count.begin(), count.end(), [](int x) { return x > 2; })) {
				for (int i = 0; i < n; ++i) if (!marked[i] && count[i] == 1) fringe.push_back(i);
			}
			for (int i = 0; i < int(fringe.size()); ++i) {
				int v = fringe[i], p = next[v];
				if (count[v] == 0) return false;
				count[v] = 0;
				next[p] ^= v;
				if (--count[p] == 1 && !marked[p]) fringe.push_back(p);
			}
			int start = -1;
			for (int i = 0; i < n; ++i) {
				if (count[i] > 2) return false;
				if (count[i] == 1) start = i;
			}
			if (start < 0) return false;
			for (auto [u, v, w, x] : events) if (w >= 0) {
				--count[u], --count[v];
				if (++count[w] > 2 || ++count[x] > 2) return false;
			}
			depth.resize(n);
			int cap = std::bit_width(unsigned(n));
			for (auto it = fringe.rbegin(); it != fringe.rend(); ++it) {
				int u = *it;
				if ((depth[u] = depth[next[u]] + 1) > cap) return false;
			}
			int len = n - int(fringe.size()), prev = 0, u = start;
			order.reserve(len);
			for (int i = 0; i < len; ++i) {
				order.push_back(u);
				int v = next[u] ^ prev;
				prev = u;
				u = v;
			}
			return true;
		}
		int orient() {
			int n = int(next.size()), root = -1;
			order.reserve(n);
			for (int i = 0; i < n; ++i) if (count[i] <= 1) order.push_back(i);
			for (int k = 0; k < int(order.size()); ++k) {
				int v = order[k], p = next[v];
				if (!count[v]) {
					root = v;
					next[v] = -1;
					continue;
				}
				next[p] ^= v;
				if (--count[p] == 1) order.push_back(p);
			}
			assert(int(order.size()) == n);
			return root;
		}
	};
	void rope(Layout &layout, std::vector<S> &out) const {
		auto val = initial;
		auto &p = layout.next, &depth = layout.depth;
		path_rope_detail::Rope<S, op, commutative> seq(val, layout.order);
		auto ptr = updates.begin();
		for (int j = 0; j < int(events.size()); ++j) {
			auto [u, v, w, x] = events[j];
#if defined(__GNUC__) || defined(__clang__)
			if (j < int(events.size()) - 2) {
				const auto &f = events[j + 2];
				seq.prefetch_block(f.u);
				if (f.v >= 0) seq.prefetch_block(f.v);
			}
			if (j < int(events.size()) - 5) {
				const auto &f = events[j + 5];
				__builtin_prefetch(&depth[f.u]);
				seq.prefetch_vertex(f.u);
				if (f.v >= 0) {
					__builtin_prefetch(&depth[f.v]);
					seq.prefetch_vertex(f.v);
				}
			}
#endif
			if (w >= 0) seq.relink(u, v, w, x);
			else if (v < 0) {
				auto key = *ptr++;
				if (!depth[u]) seq.set(u, key);
				else val[u] = key;
			} else if (!depth[u] && !depth[v]) out.push_back(seq.prod(u, v));
			else {
				S l = e(), r = e();
				while (u != v && (depth[u] || depth[v])) {
					if (depth[u] >= depth[v]) {
						l = op(l, val[u]);
						u = p[u];
					} else {
						r = op(val[v], r);
						v = p[v];
					}
				}
				S mid = depth[u] ? val[u] : seq.prod(u, v);
				out.push_back(op(op(l, mid), r));
			}
		}
	}
	bool direct(std::vector<S> &out) const {
		const int n = int(initial.size());
		Layout layout(n, edges);
		int root = layout.orient();
		auto &p = layout.next;
		auto val = initial;
		long long budget = 4LL * (int(events.size()) + 1LL * n) * std::bit_width(unsigned(n));
		std::vector<int> marked(n, -1), stack;
		stack.reserve(128);
		auto ptr = updates.begin();
		for (auto [u, v, w, x] : events) {
			if (budget < 0) return false;
			if (w >= 0) {
				if (p[u] != v) std::swap(u, v);
				assert(p[u] == v);
				p[u] = -1;
				int a = w, b = x;
				while (p[a] >= 0 && p[b] >= 0) {
					a = p[a]; b = p[b]; --budget;
				}
				if (a == root || b == u) std::swap(w, x);
				while (w >= 0) {
					int t = p[w];
					p[w] = x;
					x = w;
					w = t;
					--budget;
				}
			} else if (v < 0) val[u] = *ptr++;
			else {
				stack.clear();
				int k = int(out.size());
				for (int z = u; z >= 0; z = p[z]) {
					marked[z] = k;
					stack.push_back(z);
				}
				budget -= int(stack.size());
				S b = e();
				while (marked[v] != k) {
					b = op(val[v], b);
					v = p[v]; --budget;
				}
				S a = val[u];
				for (int j = 1; u != v; ++j) {
					u = stack[j];
					a = op(a, val[u]);
				}
				out.push_back(op(a, b));
			}
		}
		return true;
	}
	void check([[maybe_unused]] int v) const {
		assert(0 <= v && v < int(initial.size()));
		assert(events.size() < std::size_t(std::numeric_limits<int>::max()));
	}

  public:
	OfflineDynamicTreePath(std::vector<S> values, std::vector<Edge> links) : initial(std::move(values)), edges(std::move(links)) {
		assert(initial.size() < std::size_t(std::numeric_limits<int>::max()));
		assert(initial.empty() ? edges.empty() : edges.size() == initial.size() - 1);
	}
	void reserve(int q) {
		assert(q >= 0);
		events.reserve(q);
		updates.reserve(q / 2);
	}
	void relink(int u, int v, int w, int x) {
		check(u), check(v), check(w), check(x);
		assert(u != v && w != x);
		events.push_back({u, v, w, x});
	}
	void set(int u, S key) {
		check(u);
		events.push_back({u, -1, -1, 0});
		updates.push_back(std::move(key));
	}
	int query_prod(int u, int v) {
		check(u), check(v);
		events.push_back({u, v, -1, 0});
		return queries++;
	}
	std::vector<S> solve() const {
		std::vector<S> out;
		if (!queries) return out;
		out.reserve(queries);
		if (initial.size() <= (1u << 27)) {
			Layout core(int(initial.size()), edges);
			if (core.strip(events)) {
				rope(core, out);
				return out;
			}
		}
		if (direct(out)) return out;
		out.clear();
		LinkCutTree<S, op, e, commutative> tree(initial);
		tree.build_forest(edges);
		auto ptr = updates.begin();
		for (auto [u, v, w, x] : events) {
			if (w >= 0) {
				tree.cut(u, v);
				tree.link(w, x);
			} else if (v < 0) tree.set(u, *ptr++);
			else out.push_back(tree.prod(u, v));
		}
		return out;
	}
};

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC pop_options
#endif
#endif
