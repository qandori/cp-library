#ifndef OFFLINE_DYNAMIC_FOREST_SUM_HPP
#define OFFLINE_DYNAMIC_FOREST_SUM_HPP

#include "../components/assert.hpp"
#include <algorithm>
#include <cstddef>
#include <limits>
#include <type_traits>
#include <utility>
#include <vector>

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC push_options
#pragma GCC optimize("O3")
#endif

template <class T, bool lazy = false>
class OfflineDynamicForestSum {
	enum Type { Link, Cut, Side, AddSide, Add, Shift, Sum };
	struct Event { int u, v; Type type; };
	std::vector<Event> events;
	std::vector<T> values, updates;
	int queries = 0;
	struct Empty {};
	struct Node {
		int parent = -1, size = 1, time = 0;
		T sum{};
		[[no_unique_address]] std::conditional_t<lazy, T, Empty> extra{};
		void apply(T delta) {
			if constexpr (lazy) {
				sum += delta * size;
				extra += delta;
			}
		}
	};
	struct Cursor {
		int x, size = 0;
		T sum{};
		[[no_unique_address]] std::conditional_t<lazy, T, Empty> above{};
	};
	struct Forest {
		Node *v;
		int *owner;
		long long budget;
		template<int effect = 0>
		[[gnu::always_inline]] int balance(int x, T &path, T delta = {}, int size_delta = 0) {
			for (;;) {
				auto &a = v[x];
				int y = a.parent;
				if (y < 0 || a.size < v[y].size - (v[y].size >> (lazy ? 3 : 2))) {
					if constexpr (lazy) path += a.extra;
					if constexpr (effect == 1) a.sum += delta;
					if constexpr (effect == -1) {
						a.size -= size_delta;
						a.sum -= delta;
						if constexpr (lazy) a.sum -= path * size_delta;
					}
					if (y < 0) return x;
					x = y;
					continue;
				}
				promote(x, y);
			}
		}
		[[gnu::always_inline]] void promote(int x, int y) {
			auto &a = v[x];
			auto &b = v[y];
			if constexpr (lazy) a.apply(b.extra);
			b.size -= a.size;
			b.sum -= a.sum;
			a.parent = b.parent;
			if (a.time > b.time) {
				a.size += b.size;
				a.sum += b.sum;
				if constexpr (lazy) b.apply(-a.extra);
				b.parent = x;
				std::swap(a.time, b.time);
				owner[a.time] = x;
				owner[b.time] = y;
			}
		}
		[[gnu::noinline]] void expose(int x) {
			root(x);
			while (v[x].parent >= 0) promote(x, v[x].parent);
		}
		int root(int x) {
			T path{};
			return balance(x, path);
		}
		[[gnu::always_inline]] void detach(int t) {
			auto &a = v[owner[t]];
			T path{};
			balance<-1>(a.parent, path, a.sum, a.size);
			if constexpr (lazy) a.apply(path);
			a.parent = -1;
			a.time = 0;
		}
		Cursor start(int x, int &r) requires (lazy) {
			Cursor c{x};
			r = x;
			while (v[r].parent >= 0) {
				r = v[r].parent;
				c.above += v[r].extra;
				--budget;
			}
			return c;
		}
		void ascend(Cursor &a, int x) {
			--budget;
			a.x = x;
			auto &p = v[x];
			if constexpr (lazy) {
				a.above -= p.extra;
				a.sum += p.extra * a.size;
			}
			p.sum += a.sum;
			p.size += a.size;
		}
		[[gnu::always_inline]] void connect(int u, int w, int t, Type type, std::vector<T> &out, const T *&data) {
			if (budget <= 0) [[unlikely]] {
				expose(u);
				expose(w);
			}
			int r = 0;
			Cursor a{u};
			int direction = type == Side ? 1 : 0;
			if constexpr (lazy) {
				a = start(u, r);
				if (type == Side) out.push_back(v[r].sum);
				if (type == AddSide) {
					T delta = *data++;
					v[r].apply(delta);
					if (u != r) a.above += delta;
				}
			}
			Cursor b{w};
			if constexpr (lazy) b = start(w, r);
			auto seek = [&](Cursor &p) {
				while (v[p.x].time >= t) {
					p.x = v[p.x].parent;
					if constexpr (lazy) p.above -= v[p.x].extra;
					--budget;
				}
			};
			seek(a);
			seek(b);
			for (;;) {
				if (v[a.x].size > v[b.x].size) {
					std::swap(a, b);
					direction = -direction;
				}
				auto &x = v[a.x], &y = v[b.x];
				int parent = x.parent;
				a.size -= x.size;
				a.sum -= x.sum;
				T change = x.sum;
				if constexpr (lazy) {
					auto diff = a.above - b.above;
					change += diff * x.size;
					x.apply(diff - y.extra);
				}
				x.parent = b.x;
				owner[t] = a.x;
				std::swap(t, x.time);
				y.size += x.size;
				y.sum += change;
				b.size += x.size;
				b.sum += change;
				if (parent < 0) {
					while (v[b.x].parent >= 0) ascend(b, v[b.x].parent);
					if constexpr (!lazy) {
						if (direction) {
							T result = direction > 0 ? T{} : v[b.x].sum;
							result -= direction > 0 ? a.sum : b.sum;
							out.push_back(result);
						}
					}
					return;
				}
				ascend(a, parent);
				while (v[a.x].time >= t) ascend(a, v[a.x].parent);
				while (v[b.x].time >= t) ascend(b, v[b.x].parent);
			}
		}
		void add(int x, T delta) {
			T path{};
			balance<1>(x, path, delta);
		}
	};
	void check([[maybe_unused]] int u) const {
		assert(0 <= u && u < int(values.size()));
		assert(events.size() < std::size_t(std::numeric_limits<int>::max() - 2));
	}
	void edge(int u, int v, Type type) {
		check(u);
		check(v);
		assert(u != v);
		events.push_back({u, v, type});
	}

  public:
	explicit OfflineDynamicForestSum(std::vector<T> a) : values(std::move(a)) {
		assert(values.size() <= std::size_t(std::numeric_limits<int>::max()));
	}
	void reserve(int n) {
		assert(n >= 0);
		events.reserve(n);
		updates.reserve(n / 5);
	}
	void link(int u, int v) { edge(u, v, Link); }
	void cut(int u, int v) { edge(u, v, Cut); }
	void add(int v, T x) {
		check(v);
		events.push_back({v, 0, Add});
		updates.push_back(x);
	}
	void add_component(int v, T x) requires (lazy) {
		check(v);
		events.push_back({v, 0, Shift});
		updates.push_back(x);
	}
	int query_sum(int v) {
		check(v);
		events.push_back({v, 0, Sum});
		return queries++;
	}
	int query_subtree_sum(int p, int v) {
		edge(v, p, Side);
		return queries++;
	}
	void add_subtree(int p, int v, T x) requires (lazy) {
		edge(v, p, AddSide);
		updates.push_back(x);
	}
	std::vector<T> solve() const {
		if (!queries) return {};
		int n = int(values.size()), q = int(events.size());
		std::vector<int> end(q + 1), head(n), last(n, q + 1);
		for (int i = 1; i <= q; ++i) {
			auto &e = events[i - 1];
			if (e.type <= AddSide) end[i] = std::exchange(head[std::min(e.u, e.v)], i);
		}
		for (int k = 0; k < n; ++k) {
#if defined(__GNUC__) || defined(__clang__)
			if (k < n - 8 && head[k + 8]) __builtin_prefetch(&events[head[k + 8] - 1]);
#endif
			for (int i = head[k]; i;) {
				auto &e = events[i - 1];
				int j = end[i];
				end[i] = std::exchange(last[e.u ^ e.v ^ k], e.type == Link ? q + 1 : i);
				i = j;
			}
		}
		std::vector<int> owner(q + 2);
		int first = 1;
		std::vector<int> group(n, -1);
		auto find = [](std::vector<int> &dsu, int x) {
			while (dsu[x] >= 0) {
				int p = dsu[x];
				if (dsu[p] < 0) return p;
				x = dsu[x] = dsu[p];
			}
			return x;
		};
		while (first <= q && events[first - 1].type == Link) {
			if (end[first] <= q) owner[end[first]] = -1;
			else {
				auto &e = events[first - 1];
				int x = find(group, e.u), y = find(group, e.v);
				if (group[x] < group[y]) std::swap(x, y);
				group[y] += group[x];
				group[x] = y;
			}
			++first;
		}
		std::vector<Node> nodes;
		nodes.reserve(n);
		for (int i = 0; i < n; ++i) if (group[i] < 0) {
			last[i] = int(nodes.size());
			nodes.emplace_back();
			nodes.back().size = -group[i];
		}
		for (int i = 0; i < n; ++i) {
			head[i] = last[find(group, i)];
			nodes[head[i]].sum += values[i];
		}
		std::vector<Event> local;
		local.reserve(q - first + 1);
		for (int i = first; i <= q; ++i) {
			const auto &e = events[i - 1];
			local.push_back({head[e.u], head[e.v], e.type});
		}
		std::fill_n(group.begin(), nodes.size(), -1);
		for (int i = q; i >= first; --i) if (owner[i] < 0) {
			auto &e = local[i - first];
			int x = find(group, e.u), y = find(group, e.v);
			if (nodes[x].size > nodes[y].size) std::swap(x, y);
			owner[i] = x;
			group[x] = y;
			nodes[x].parent = y;
			nodes[x].time = i;
			nodes[y].size += nodes[x].size;
			nodes[y].sum += nodes[x].sum;
		}
		std::vector<T> out;
		out.reserve(queries);
		Forest tree{nodes.data(), owner.data(), 16LL * q};
		const T *data = updates.data();
		for (int i = first; i <= q; ++i) {
			const auto &e = local[i - first];
#if defined(__GNUC__) || defined(__clang__)
			if (i <= q - 5) {
				auto &f = local[i + 5 - first];
				__builtin_prefetch(&nodes[f.u], 1);
				__builtin_prefetch(&nodes[f.v], 1);
				__builtin_prefetch(&nodes[owner[i + 5]], 1);
			}
#endif
			int x = e.u;
			if (e.type <= AddSide) {
				if (e.type != Link) tree.detach(i);
				if (e.type != Cut) tree.connect(x, e.v, end[i], e.type, out, data);
			} else if (e.type == Add) tree.add(x, *data++);
			else if (e.type == Sum) out.push_back(nodes[tree.root(x)].sum);
			else if constexpr (lazy) nodes[tree.root(x)].apply(*data++);
		}
		return out;
	}
};

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC pop_options
#endif
#endif
