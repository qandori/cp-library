#line 1 "test/offline_dynamic_tree_path_composite.test.cpp"
#define PROBLEM "https://judge.yosupo.jp/problem/dynamic_tree_vertex_set_path_composite"
#line 1 "tree/offline_dynamic_tree_path.hpp"



#line 1 "components/assert.hpp"



#include <cassert>
#ifndef assert
// oj-bundle may omit a repeated <cassert>.
#include <assert.h>
#endif


#line 1 "components/path_rope.hpp"



#include <algorithm>
#line 6 "components/path_rope.hpp"
#include <cstddef>
#include <limits>
#include <type_traits>
#include <utility>
#include <vector>

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC push_options
#pragma GCC optimize("O3")
#endif
namespace path_rope_detail {
template <class S, auto op, bool commutative>
class Rope {
	static constexpr int width = commutative ? 32 : 16, tolerance = 4;
	static constexpr int capacity = (tolerance + 1) * std::numeric_limits<unsigned>::digits;
	struct Node {
		int up = 0, height = 0, ch[2]{};
		S prod[commutative ? 1 : 2];
	};
	std::vector<Node> a;
	std::vector<S> values;
	std::vector<int> pos, leaf;
	int ends[2], root;
	static int id(int h) { return h >> 1; }
	int height(int h) const { return a[id(h)].height; }
	const S &prod(int h) const { return a[id(h)].prod[commutative ? 0 : h & 1]; }
	int child(int h, int side) const {
		int flip = h & 1;
		return a[id(h)].ch[side ^ flip] ^ flip;
	}
	int alloc() {
		int i = int(a.size());
		if constexpr (std::is_default_constructible_v<S>) a.emplace_back();
		else if constexpr (commutative) a.push_back({0, 0, {}, {values[0]}});
		else a.push_back({0, 0, {}, {values[0], values[0]}});
		return i;
	}
	void pull(int x) {
		auto &z = a[x];
		z.prod[0] = op(prod(z.ch[0]), prod(z.ch[1]));
		if constexpr (!commutative) z.prod[1] = op(prod(z.ch[1] ^ 1), prod(z.ch[0] ^ 1));
	}
	S segment(int l, int r) const {
		S v = values[l];
		if (l < r) {
			for (int i = l + 1; i <= r; ++i) v = op(v, values[i]);
		} else {
			for (int i = l - 1; i >= r; --i) v = op(v, values[i]);
		}
		return v;
	}
	void scan(int x) {
		auto &z = a[x];
		z.prod[0] = segment(z.ch[0], z.ch[1]);
		if constexpr (!commutative) z.prod[1] = segment(z.ch[1], z.ch[0]);
	}
	int block(int x, int l, int r) {
		a[x].ch[0] = l;
		a[x].ch[1] = r;
		a[x].height = 0;
		std::fill(leaf.begin() + l, leaf.begin() + r + 1, x);
		scan(x);
		return x << 1;
	}
	[[gnu::always_inline]] int pair(int x, int l, int r) {
		auto &z = a[x];
		z.ch[0] = l;
		z.ch[1] = r;
		a[id(l)].up = 4 * x + (l & 1);
		a[id(r)].up = 4 * x + 2 + (r & 1);
		z.height = std::max(height(l), height(r)) + 1;
		pull(x);
		return x << 1;
	}
	int balance(int x, int l, int r) {
		if (height(l) > height(r) + tolerance) {
			int left = child(l, 0), right = child(l, 1);
			if (height(left) >= height(right)) return pair(id(l), left, pair(x, right, r));
			int p = child(right, 0), q = child(right, 1);
			return pair(id(right), pair(id(l), left, p), pair(x, q, r));
		}
		if (height(r) > height(l) + tolerance) {
			int left = child(r, 0), right = child(r, 1);
			if (height(right) >= height(left)) return pair(id(r), pair(x, l, left), right);
			int p = child(left, 0), q = child(left, 1);
			return pair(id(left), pair(x, l, p), pair(id(r), q, right));
		}
		return pair(x, l, r);
	}
	int join_long(int x, int l, int r) {
		if (height(l) > height(r) + tolerance) {
			int p = child(l, 0), q = child(l, 1);
			return balance(id(l), p, join(x, q, r));
		}
		if (height(r) > height(l) + tolerance) {
			int p = child(r, 0), q = child(r, 1);
			return balance(id(r), join(x, l, p), q);
		}
		return pair(x, l, r);
	}
	[[gnu::always_inline]] int join(int x, int l, int r) {
		if (unsigned(height(l) - height(r) + tolerance) <= 2 * tolerance) return pair(x, l, r);
		return join_long(x, l, r);
	}
	int build(int l, int r) {
		int x = alloc();
		if (r - l <= width) return block(x, l, r - 1);
		int m = (l + r) >> 1;
		int u = build(l, m), v = build(m, r);
		return pair(x, u, v);
	}
	template <bool right>
	S partial(int i, int p, int *begin, int *end) const {
		int dir = (p ^ (p >> 1)) & 1;
		int order[capacity], count = 0;
		while (begin != end) {
			int s = *--end, side = (s >> 1) & 1;
			order[count] = a[s >> 2].ch[side ^ 1] ^ side ^ int(right);
			count += side == dir;
			dir ^= s & 1;
		}
		int k = a[leaf[i]].ch[dir ^ 1];
		S sum = right ? segment(k, i) : segment(i, k);
		while (count) {
			const S &w = prod(order[--count]);
			if constexpr (right) sum = op(w, sum);
			else sum = op(sum, w);
		}
		return sum;
	}

  public:
	Rope(const std::vector<S> &v, const std::vector<int> &order) : pos(v.size()), leaf(order.size()) {
		assert(!order.empty() && order.size() <= (1u << 27));
		int n = int(order.size());
		a.reserve(2 * n);
		values.reserve(n);
		for (int i = 0; i < n; ++i) {
			pos[order[i]] = i;
			values.push_back(v[order[i]]);
		}
		ends[0] = order.front();
		ends[1] = order.back();
		alloc();
		root = build(0, n);
	}
#if defined(__GNUC__) || defined(__clang__)
	void prefetch_vertex(int v) const { __builtin_prefetch(&pos[v]); }
	void prefetch_block(int v) const {
		__builtin_prefetch(&leaf[pos[v]]);
		if constexpr (!std::is_same_v<S, bool>) __builtin_prefetch(&values[pos[v]]);
	}
#endif
	void set(int v, S s) {
		int i = pos[v], x = leaf[i];
		values[i] = s;
		scan(x);
		while ((x = a[x].up >> 2)) pull(x);
	}
	void relink(int u, int v, int w, int t) {
		if ((u == w && v == t) || (u == t && v == w)) return;
		int i = pos[u], j = pos[v], x = leaf[i], y = leaf[j];
		int l, r, before, sep, path;
		if (x == y) {
			int b = a[x].ch[0], m = std::max(i, j), z = a[x].ch[1];
			before = i > j;
			path = a[x].up;
			l = block(x, b, m - 1);
			r = block(alloc(), m, z);
			sep = alloc();
		} else {
			int p = a[x].up, q = a[y].up;
			while ((p >> 2) != (q >> 2)) {
				if (a[p >> 2].height <= a[q >> 2].height) p = a[p >> 2].up;
				else q = a[q >> 2].up;
			}
			sep = p >> 2;
			l = a[sep].ch[0];
			r = a[sep].ch[1];
			before = (p >> 1) & 1;
			path = a[sep].up;
		}
		int piece[2] = {l, r}, flip = 0;
		while (path) {
			int c = path >> 2;
			flip ^= path & 1;
			int side = (path >> 1) & 1, in = side ^ flip ^ 1;
			int sibling = a[c].ch[side ^ 1];
			int part = piece[in] ^ flip;
			path = a[c].up;
			piece[in] = (side ? join(c, sibling, part) : join(c, part, sibling)) ^ flip;
		}
		l = piece[flip] ^ flip;
		r = piece[flip ^ 1] ^ flip;
		before ^= flip;
		if (ends[0] == w || ends[0] == t) {
			l ^= 1;
			ends[0] = before ? v : u;
		}
		if (ends[1] == w || ends[1] == t) {
			r ^= 1;
			ends[1] = before ? u : v;
		}
		root = join(sep, l, r);
		a[id(root)].up = 0;
	}
	S prod(int u, int v) const {
		int i = pos[u], j = pos[v], x = leaf[i], y = leaf[j];
		if (x == y) return segment(i, j);
		if (u == ends[0] && v == ends[1]) return prod(root);
		if (u == ends[1] && v == ends[0]) return prod(root ^ 1);
		int l[capacity], r[capacity], *s = l, *t = r;
		int p = a[x].up, q = a[y].up;
		while (p && q) {
			*s++ = p;
			*t++ = q;
			const auto &pu = a[p >> 2], &qu = a[q >> 2];
#if defined(__GNUC__) || defined(__clang__)
			__builtin_prefetch(&a[id(pu.ch[((p >> 1) & 1) ^ 1])]);
			__builtin_prefetch(&a[id(qu.ch[((q >> 1) & 1) ^ 1])]);
#endif
			p = pu.up;
			q = qu.up;
		}
		while (p) { *s++ = p; p = a[p >> 2].up; }
		while (q) { *t++ = q; q = a[q >> 2].up; }
		do { p = *--s; q = *--t; } while (p == q);
		return op(partial<false>(i, p, l, s), partial<true>(j, q, r, t));
	}
};
}

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC pop_options
#endif

#line 1 "tree/link_cut_tree.hpp"



#line 1 "components/link_cut_tree_core.hpp"



#line 5 "components/link_cut_tree_core.hpp"
#include <concepts>
#line 7 "components/link_cut_tree_core.hpp"
#include <cstdint>
#line 9 "components/link_cut_tree_core.hpp"
#include <span>
#line 13 "components/link_cut_tree_core.hpp"

namespace link_cut_tree_detail {

template <class S, auto op, auto e, bool commutative = false, bool directional = false>
class Tree {
	static constexpr bool scalar = commutative && std::is_arithmetic_v<S> && !directional;
	struct Empty {};
	struct EmptyReverse {};
	using Back = std::conditional_t<commutative && !directional, Empty, S>;
	using Reverse = std::conditional_t<directional, S, EmptyReverse>;
	struct Node {
		int ch[2] = {}, parent = 0;
		std::uint32_t count : 31 = 1;
		std::uint32_t rev : 1 = 0;
		S value, prod;
		[[no_unique_address]] Back back;
		[[no_unique_address]] Reverse value_reverse;
		static Back make_back(const S &v) {
			if constexpr (commutative && !directional) return {};
			else return v;
		}
		static Reverse make_reverse(const S &v) {
			if constexpr (directional) return v;
			else return {};
		}

		explicit Node(const S &v) : value(v), prod(v), back(make_back(v)), value_reverse(make_reverse(v)) {}
	};
	std::vector<Node> t;
	void init(int n) {
		assert(0 <= n && n < std::numeric_limits<int>::max());
		t.reserve(std::size_t(n) + 1);
		t.emplace_back(e());
		t[0].count = 0;
	}
	int node(int v) const {
		assert(0 <= v && v < size());
		return v + 1;
	}
	bool is_root(int x) const { return t[x].parent <= 0; }
	void pull(int x) {
		auto &v = t[x];
		int l = v.ch[0], r = v.ch[1];
		v.count = t[l].count + t[r].count + 1;
		if constexpr (scalar) v.prod = op(op(t[l].prod, v.value), t[r].prod);
		else {
			v.prod = l ? op(t[l].prod, v.value) : v.value;
			if (r) v.prod = op(std::move(v.prod), t[r].prod);
		}
		if constexpr (!commutative || directional) {
			if constexpr (directional) v.back = r ? op(t[r].back, v.value_reverse) : v.value_reverse;
			else v.back = r ? op(t[r].back, v.value) : v.value;
			if (l) v.back = op(std::move(v.back), t[l].back);
		}
	}
	void flip(int x) {
		if constexpr (!scalar) if (!x) return;
		std::swap(t[x].ch[0], t[x].ch[1]);
		if constexpr (!commutative || directional) std::ranges::swap(t[x].prod, t[x].back);
		if constexpr (directional) std::ranges::swap(t[x].value, t[x].value_reverse);
		t[x].rev ^= 1;
	}
	void push(int x) {
		if (!t[x].rev) return;
		flip(t[x].ch[0]);
		flip(t[x].ch[1]);
		t[x].rev = 0;
	}
	void rotate(int x) {
		int p = t[x].parent, g = t[p].parent;
		int d = t[p].ch[1] == x, c = t[x].ch[d ^ 1];
		if (g > 0) t[g].ch[t[g].ch[1] == p] = x;
		t[x].parent = g;
		t[p].ch[d] = c;
		t[c].parent = p;
		t[x].ch[d ^ 1] = p;
		t[p].parent = x;
		pull(p);
	}
	void splay(int x) {
		if (is_root(x)) {
			push(x);
			return;
		}
		do {
			int p = t[x].parent, g = t[p].parent;
			bool top = is_root(p);
			if (!top) push(g);
			push(p);
			push(x);
			if (!top) rotate((t[p].ch[0] == x) == (t[g].ch[0] == p) ? p : x);
			rotate(x);
		} while (!is_root(x));
	}

	int access(int x) {
		splay(x);
		if (t[x].ch[1]) t[t[x].ch[1]].parent = -x;
		t[x].ch[1] = 0;
		int last = x;
		while (t[x].parent) {
			int p = -t[x].parent;
			splay(p);
			if (t[p].ch[1]) t[t[p].ch[1]].parent = -p;
			t[p].ch[1] = x;
			t[x].parent = p;
			rotate(x);
			last = p;
		}
		return last;
	}
	void reroot(int x) {
		access(x);
		flip(x);
	}
	int expose(int u, int v) {
		u = node(u), v = node(v);
		reroot(u);
		access(v);
		assert(u == v || t[u].parent != 0);
		return v;
	}

  public:
	explicit Tree(int n = 0) {
		init(n);
		for (int repeat_index = 0; repeat_index < n; ++repeat_index) t.emplace_back(t[0].value);
	}
	explicit Tree(const std::vector<S> &values) {
		assert(values.size() < std::size_t(std::numeric_limits<int>::max()));
		init(static_cast<int>(values.size()));
		for (const S &v : values) t.emplace_back(v);
	}
	int size() const { return t.empty() ? 0 : static_cast<int>(t.size()) - 1; }
	void build_forest(std::span<const std::pair<int, int>> edges) requires (!directional) {
		assert(edges.size() < std::size_t(size()) || (edges.empty() && size() == 0));
		std::vector<int> degree(size()), neighbors(size()), parent(size(), -1), order;
		order.reserve(size());
		for (auto [u, v] : edges) {
			assert(0 <= u && u < size() && 0 <= v && v < size() && u != v);
			++degree[u], ++degree[v];
			neighbors[u] ^= v, neighbors[v] ^= u;
		}
		for (int v = 0; v < size(); ++v) if (degree[v] <= 1) order.push_back(v);
		for (std::size_t i = 0; i < order.size(); ++i) {
			int v = order[i];
			if (!degree[v]) continue;
			int p = neighbors[v];
			parent[v] = p;
			degree[v] = 0;
			neighbors[p] ^= v;
			if (--degree[p] == 1) order.push_back(p);
		}
		assert(order.size() == std::size_t(size()));
		for (int v = 0; v < size(); ++v) {
			auto &x = t[v + 1];
			x.ch[0] = x.ch[1] = 0;
			x.parent = -parent[v] - 1;
			x.count = 1, x.rev = 0;
			x.prod = x.value;
			if constexpr (!commutative) x.back = x.value;
		}
	}
	S get(int v) const requires (!directional) { return t[node(v)].value; }
	void set(int v, S value) requires (!directional) {
		int x = node(v);
		splay(x);
		t[x].value = std::move(value);
	}
	std::pair<S, S> get(int v) requires (directional) {
		int x = node(v);
		access(x);
		return {t[x].value, t[x].value_reverse};
	}
	void set(int v, S value, S reverse) requires (directional) {
		int x = node(v);
		access(x);
		t[x].value = std::move(value);
		t[x].value_reverse = std::move(reverse);
	}
	void make_root(int v) { reroot(node(v)); }
	int root(int v) {
		int x = node(v);
		access(x);
		push(x);
		while (t[x].ch[0]) push(x = t[x].ch[0]);
		splay(x);
		return x - 1;
	}
	bool same(int u, int v) {
		u = node(u), v = node(v);
		if (u == v) return true;
		access(u);
		access(v);
		return t[u].parent != 0;
	}
	bool link(int u, int v) {
		u = node(u), v = node(v);
		if (u == v) return false;
		reroot(u);
		access(v);
		if (t[u].parent) return false;
		t[u].parent = -v;
		return true;
	}
	bool cut(int u, int v) {
		u = node(u), v = node(v);
		if (u == v) return false;
		reroot(u);
		access(v);
		if (t[v].ch[0] != u || t[u].ch[1]) return false;
		t[v].ch[0] = t[u].parent = 0;
		return true;
	}
	S prod(int u, int v) {
		int x = expose(u, v), l = t[x].ch[0];
		return l ? op(t[l].prod, t[x].value) : t[x].value;
	}
	int path_size(int u, int v) {
		int x = expose(u, v);
		return t[t[x].ch[0]].count + 1;
	}
	int distance(int u, int v) { return path_size(u, v) - 1; }
	int jump(int u, int v, int k) {
		int x = expose(u, v);
		if (k < 0 || k > int(t[t[x].ch[0]].count)) return -1;
		for (;;) {
			push(x);
			int l = t[x].ch[0], count = t[l].count;
			if (k == count) break;
			if (k < count) x = l;
			else k -= count + 1, x = t[x].ch[1];
		}
		splay(x);
		return x - 1;
	}
	int lca(int r, int u, int v) {
		r = node(r), u = node(u), v = node(v);
		reroot(r);
		access(u);
		assert(r == u || t[r].parent != 0);
		int w = access(v);
		assert(u == v || t[u].parent != 0);
		return w - 1;
	}
};

}


#line 5 "tree/link_cut_tree.hpp"

template <class S, auto op, auto e, bool commutative = false>
class LinkCutTree : public link_cut_tree_detail::Tree<S, op, e, commutative, false> {
	using Base = link_cut_tree_detail::Tree<S, op, e, commutative, false>;

  public:
	explicit LinkCutTree(int n = 0) : Base(n) {}
	explicit LinkCutTree(const std::vector<S> &values) : Base(values) {}
};


#line 8 "tree/offline_dynamic_tree_path.hpp"
#include <bit>
#line 13 "tree/offline_dynamic_tree_path.hpp"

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

#line 1 "components/fast_io_queries.hpp"



#line 1 "components/fast_io_residue_input.hpp"


#line 1 "components/fast_io_bulk.hpp"



#line 1 "components/compiler_features.hpp"



#if defined(__x86_64__) || defined(__i386__)
#define CP_X86 1
#else
#define CP_X86 0
#endif
#if CP_X86 && defined(__GNUC__) && !defined(__clang__)
#define CP_GCC_X86 1
#else
#define CP_GCC_X86 0
#endif
#if CP_X86 && (defined(__GNUC__) || defined(__clang__))
#define CP_GNU_X86 1
#else
#define CP_GNU_X86 0
#endif
#if CP_GCC_X86 && defined(__linux__) && defined(__x86_64__)
#define CP_GCC_LINUX64 1
#else
#define CP_GCC_LINUX64 0
#endif


#line 5 "components/fast_io_bulk.hpp"

#line 1 "components/fast_io_output.hpp"



#line 1 "components/fast_io.hpp"



#line 5 "components/fast_io.hpp"
#include <array>
#line 8 "components/fast_io.hpp"
#include <charconv>
#line 11 "components/fast_io.hpp"
#include <cstdio>
#include <cstring>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#line 18 "components/fast_io.hpp"
#if defined(__unix__) || defined(__APPLE__)
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

namespace fast_io_detail { struct BulkInput; struct BulkOutput; }

class FastInput {
	using byte = unsigned char;
	friend struct fast_io_detail::BulkInput;
	static constexpr std::size_t cap = 1 << 16;
	FILE *file = nullptr;
	std::unique_ptr<char[]> buf;
	const char *current = "", *end = current;
	std::string scratch;
	char local[64];
	void *map = nullptr;
	std::size_t mapped = 0;
	bool refill() {
		if (!file) return false;
		auto n = std::fread(buf.get(), 1, cap, file);
		current = buf.get();
		end = current + n;
		return n;
	}
	bool skip() {
		do {
			while (current != end && byte(*current) <= ' ') ++current;
			if (current != end) return true;
		} while (refill());
		return false;
	}
	static const char *scan(const char *p, const char *end) {
		while (end - p >= 8) {
			std::uint64_t x;
			std::memcpy(&x, p, 8);
			const auto mask = (x - 0x2121212121212121ULL) & ~x & 0x8080808080808080ULL;
			if (mask) {
				if constexpr (std::endian::native == std::endian::little) return p + std::countr_zero(mask) / 8;
				break;
			}
			p += 8;
		}
		while (p != end && byte(*p) > ' ') ++p;
		return p;
	}
public:
	explicit FastInput(FILE *input = stdin) {
#if defined(__unix__) || defined(__APPLE__)
		struct stat st;
		int fd = fileno(input);
		auto offset = ftello(input);
		if (fd >= 0 && offset >= 0 && !fstat(fd, &st) && S_ISREG(st.st_mode) && st.st_size > offset) {
			auto n = st.st_size - offset;
			if (n <= 16384) {
				if (n > off_t(sizeof local)) buf.reset(new char[n]);
				char *p = buf ? buf.get() : local;
				if (pread(fd, p, n, offset) == n) {
					current = p;
					end = p + n;
					return;
				}
			}
			mapped = st.st_size;
			map = mmap(nullptr, mapped, PROT_READ, MAP_PRIVATE, fd, 0);
			if (map != MAP_FAILED) {
				current = static_cast<const char *>(map) + offset;
				end = current + n;
				return;
			}
			map = nullptr;
		}
#endif
		file = input;
		buf.reset(new char[cap]);
	}
	explicit FastInput(std::string_view input) : current(input.empty() ? "" : input.data()), end(current + input.size()) {}
	FastInput(const FastInput &) = delete;
	FastInput &operator=(const FastInput &) = delete;
	~FastInput() {
#if defined(__unix__) || defined(__APPLE__)
		if (map) munmap(map, mapped);
#endif
	}
	std::string_view token() {
		if (!skip()) return {};
		const char *begin = current;
		current = scan(current, end);
		if (current != end || !file) return {begin, std::size_t(current - begin)};
		scratch.assign(begin, end);
		while (refill()) {
			current = scan(current, end);
			scratch.append(buf.get(), current - buf.get());
			if (current != end) break;
		}
		return scratch;
	}
	template <class T>
	bool read(T &value) {
		if constexpr (std::is_integral_v<T> && !std::is_same_v<T, bool>) {
			if (!skip()) return false;
			if constexpr (std::is_unsigned_v<T> && sizeof(T) == 4 && std::endian::native == std::endian::little) {
				if (end - current >= 11) {
					std::uint64_t x;
					std::memcpy(&x, current, 8);
					if (!(((x + 0x4646464646464646ULL) | (x - 0x3030303030303030ULL)) & 0x8080808080808080ULL)) {
						x &= 0x0f0f0f0f0f0f0f0fULL;
						x = (x * 10 + (x >> 8)) & 0x00ff00ff00ff00ffULL;
						x = (x * 100 + (x >> 16)) & 0x0000ffff0000ffffULL;
						std::uint64_t v = std::uint32_t(x * 10000 + (x >> 32));
						int n = 8;
						for (; n < 10 && byte(current[n]) - unsigned('0') < 10; ++n)
							v = v * 10 + (current[n] - '0');
						if (byte(current[n]) <= ' ' && v <= 0xffffffffULL) {
							current += n;
							value = T(v);
							return true;
						}
					}
				}
			}
			T v{};
			auto result = std::from_chars(current, end, v);
			if (result.ec == std::errc{} && (result.ptr != end ? byte(*result.ptr) <= ' ' : !file)) {
				current = result.ptr;
				value = v;
				return true;
			}
		}
		auto s = token();
		if (s.empty()) return false;
		if constexpr (std::is_same_v<T, bool>) {
			assert(s == "0" || s == "1");
			value = s[0] == '1';
		} else if constexpr (std::is_integral_v<T>) {
			auto result = std::from_chars(s.data(), s.data() + s.size(), value);
			assert(result.ec == std::errc{} && result.ptr == s.data() + s.size());
			(void)result;
		} else value = T(s);
		return true;
	}
};

class FastOutput {
	friend struct fast_io_detail::BulkOutput;
	inline static constexpr auto quads = [] {
		std::array<std::array<char, 4>, 10000> table{};
		for (int i = 0; i < 10000; ++i)
			table[i] = {char('0' + i / 1000), char('0' + i / 100 % 10), char('0' + i / 10 % 10), char('0' + i % 10)};
		return table;
	}();
	FILE *file;
	char local[128], *data = local;
	std::unique_ptr<char[]> heap;
	std::size_t cap = sizeof local, length = 0;
	char *reserve(std::size_t n) {
		if (n > cap - length) [[unlikely]] {
			if ((heap || n > 65536 - length) && !flush()) throw std::runtime_error("output failed");
			if (!heap || n > cap) {
				auto size = std::max(n, heap ? 2 * cap : std::size_t(65536) << (n > 65536));
				heap.reset(new char[size]);
				cap = size;
				if (length) std::memcpy(heap.get(), local, length);
				data = heap.get();
			}
		}
		return data + length;
	}

public:
	explicit FastOutput(FILE *output = stdout) : file(output) {}
	FastOutput(const FastOutput &) = delete;
	FastOutput &operator=(const FastOutput &) = delete;
	~FastOutput() { flush(); }
	bool flush() {
		std::size_t offset = 0;
		while (offset < length) {
			auto n = std::fwrite(data + offset, 1, length - offset, file);
			if (!n) {
				std::memmove(data, data + offset, length - offset);
				length -= offset;
				return false;
			}
			offset += n;
		}
		length = 0;
		return std::fflush(file) == 0;
	}
	void write(char c) { *reserve(1) = c; ++length; }
	void write(__uint128_t value) {
		if (value <= UINT64_MAX) return write(std::uint64_t(value));
		write(value / 10000);
		write(std::string_view(quads[value % 10000].data(), 4));
	}
	void write(__int128_t value) {
		__uint128_t mag = __uint128_t(value);
		if (value < 0) write('-'), mag = 0 - mag;
		write(mag);
	}
	void write(std::string_view s) {
		char *out = reserve(s.size());
		if (!s.empty()) std::memcpy(out, s.data(), s.size());
		length += s.size();
	}
	template <class T> requires std::is_integral_v<T>
	void write(T value) {
		char *out = reserve(32);
		if constexpr (std::is_same_v<T, bool>) *out = '0' + value, ++length;
		else if constexpr (std::is_unsigned_v<T> && sizeof(T) == 4) {
			char *p = out;
			if (value >= 100000000) {
				auto high = value / 100000000, low = value % 100000000;
				p = std::to_chars(p, p + 2, high).ptr;
				std::memcpy(p, quads[low / 10000].data(), 4);
				std::memcpy(p + 4, quads[low % 10000].data(), 4);
				p += 8;
			} else if (value >= 10000) {
				p = std::to_chars(p, p + 4, value / 10000).ptr;
				std::memcpy(p, quads[value % 10000].data(), 4);
				p += 4;
			} else p = std::to_chars(p, p + 4, value).ptr;
			length += p - out;
		} else length += std::to_chars(out, out + 32, value).ptr - out;
	}
	template <class T> requires requires(const T &value, char *out) { value.decimal_capacity(); value.to_chars(out); }
	void write(const T &value) {
		char *out = reserve(value.decimal_capacity());
		length += value.to_chars(out) - out;
	}
	template <class T>
	void println(const T &value) { write(value); write('\n'); }
};


#line 7 "components/fast_io_output.hpp"

namespace fast_io_detail {
struct BulkOutput {
	static char *small(char *out, std::uint32_t value) {
		unsigned n = 1 + (value >= 10) + (value >= 100) + (value >= 1000);
		if constexpr (std::endian::native == std::endian::little) {
			std::uint32_t word;
			std::memcpy(&word, FastOutput::quads[value].data(), 4);
			word >>= (4 - n) * 8;
			std::memcpy(out, &word, 4);
		} else std::memcpy(out, FastOutput::quads[value].data() + 4 - n, n);
		return out + n;
	}
	static char *number(char *out, std::uint32_t value) {
		if (value >= 100000000) {
			out = small(out, value / 100000000);
			value %= 100000000;
			std::memcpy(out, FastOutput::quads[value / 10000].data(), 4);
			std::memcpy(out + 4, FastOutput::quads[value % 10000].data(), 4);
			return out + 8;
		}
		if (value >= 10000) {
			out = small(out, value / 10000);
			std::memcpy(out, FastOutput::quads[value % 10000].data(), 4);
			return out + 4;
		}
		return small(out, value);
	}
	template<std::size_t Fields, class Read>
#if defined(__GNUC__) || defined(__clang__)
	[[gnu::noinline]]
#endif
	static void records(FastOutput &out, std::size_t count, Read read) {
		constexpr auto bytes = 11 * Fields;
		constexpr auto block = std::max<std::size_t>(1, (1 << 16) / bytes);
		for (std::size_t base = 0; base < count;) {
			const auto n = std::min(count - base, block);
			char *begin = out.reserve(n * bytes), *p = begin;
			for (std::size_t i = 0; i < n; ++i) {
				auto values = read(base + i);
				for (std::size_t j = 0; j < Fields; ++j) {
					p = number(p, std::uint32_t(values[j]));
					*p++ = j + 1 == Fields ? '\n' : ' ';
				}
			}
			out.length += p - begin;
			base += n;
		}
	}
	static void write(FastOutput &out, std::string_view text) {
		if (text.size() <= (1 << 16)) return out.write(text);
		if (out.length && !out.flush()) throw std::runtime_error("output failed");
		std::size_t done = 0;
		while (done < text.size()) {
			const auto written = std::fwrite(text.data() + done, 1, text.size() - done, out.file);
			if (!written) throw std::runtime_error("output failed");
			done += written;
		}
	}
};

}

template<std::size_t Fields, class Read>
void write_unsigned_records(FastOutput &output, std::size_t count, Read read) {
	static_assert(Fields > 0 && Fields <= std::numeric_limits<std::size_t>::max() / 11);
	fast_io_detail::BulkOutput::records<Fields>(output, count, std::move(read));
}


#line 10 "components/fast_io_bulk.hpp"

#if CP_GCC_LINUX64
#include <immintrin.h>
#pragma GCC push_options
_Pragma("GCC target(\"avx2\")")
#pragma GCC optimize("O3")
namespace fast_io_detail {
struct BulkInput {
	alignas(32) static inline constexpr auto rows = [] {
		std::array<std::array<unsigned char, 16>, 11> r{};
		for (int n = 0; n <= 10; ++n)
			for (int i = 0; i < 16; ++i) r[n][i] = i < 16 - n ? 128 : i - (16 - n);
		return r;
	}();
	static constexpr std::size_t kChunk = 1 << 17, kCapacity = kChunk / 4 + 66;

	static unsigned separators(__m256i bytes) {
		return unsigned(_mm256_movemask_epi8(_mm256_cmpeq_epi8(_mm256_max_epu8(bytes, _mm256_set1_epi8(' ')), _mm256_set1_epi8(' '))));
	}

	template <bool Signed = false>
	[[gnu::always_inline]] static __m256i two(const char *&p, __m256i &invalid, unsigned *signs = nullptr) {
		const auto bytes = _mm256_loadu_si256(reinterpret_cast<const __m256i *>(p));
		const unsigned sep = separators(bytes), a = std::countr_zero(sep), b = std::countr_zero(sep & (sep - 1));
		unsigned n0 = 0, n1 = 0;
		if constexpr (Signed) {
			if (a < 1 || a > 11 || b <= a + 1 || b - a - 1 > 11) [[unlikely]] {
				invalid = _mm256_set1_epi32(-1);
				p += std::min(b + 1, 32u);
				*signs = 0;
				return _mm256_setzero_si256();
			}
			n0 = p[0] == '-', n1 = p[a + 1] == '-';
			*signs = n0 | (n1 << 1);
		}
		if (a < n0 + 1 || a - n0 > 10 || b <= a + n1 + 1 || b - a - n1 - 1 > 10) [[unlikely]] {
			invalid = _mm256_set1_epi32(-1);
			p += std::min(b + 1, 32u);
			return _mm256_setzero_si256();
		}
		auto window = bytes;
		if constexpr (Signed) window = _mm256_set_m128i(_mm_loadu_si128(reinterpret_cast<const __m128i *>(p + a + 1 + n1)), _mm_loadu_si128(reinterpret_cast<const __m128i *>(p + n0)));
		else window = _mm256_inserti128_si256(bytes, _mm_loadu_si128(reinterpret_cast<const __m128i *>(p + a + 1)), 1);
		const auto control = _mm256_set_m128i(_mm_loadu_si128(reinterpret_cast<const __m128i *>(rows[b - a - n1 - 1].data())),
			_mm_loadu_si128(reinterpret_cast<const __m128i *>(rows[a - n0].data())));
		const auto digits = _mm256_shuffle_epi8(_mm256_sub_epi8(window, _mm256_set1_epi8('0')), control);
		invalid = _mm256_or_si256(invalid, _mm256_subs_epu8(digits, _mm256_set1_epi8(9)));
		p += b + 1;
		return _mm256_madd_epi16(_mm256_maddubs_epi16(digits, _mm256_set1_epi16(0x010a)), _mm256_set1_epi32(0x00010064));
	}

	template <bool Signed = false>
	static std::uint32_t one(const char *&p, bool &bad) {
		bool negative = false;
		if constexpr (Signed) negative = *p == '-', p += negative;
		const auto bytes = _mm_loadu_si128(reinterpret_cast<const __m128i *>(p));
		const auto spaces = _mm_cmpeq_epi8(_mm_max_epu8(bytes, _mm_set1_epi8(' ')), _mm_set1_epi8(' '));
		const unsigned n = std::countr_zero(unsigned(_mm_movemask_epi8(spaces)) | 0x10000u);
		if (n < 1 || n > 10) [[unlikely]] {
			bad = true;
			p += std::min(n + 1, 16u);
			return 0;
		}
		const auto digits = _mm_shuffle_epi8(_mm_sub_epi8(bytes, _mm_set1_epi8('0')),
			_mm_loadu_si128(reinterpret_cast<const __m128i *>(rows[n].data())));
		const auto invalid = _mm_subs_epu8(digits, _mm_set1_epi8(9));
		bad |= !_mm_testz_si128(invalid, invalid);
		const auto groups = _mm_madd_epi16(_mm_maddubs_epi16(digits, _mm_set1_epi16(0x010a)), _mm_set1_epi32(0x00010064));
		const auto halves = _mm_madd_epi16(_mm_packus_epi32(groups, groups), _mm_set1_epi32(0x00012710));
		const std::uint64_t value = std::uint64_t(unsigned(_mm_cvtsi128_si32(halves))) * 100000000 + unsigned(_mm_extract_epi32(halves, 1));
		if constexpr (Signed) bad |= value > 2147483647ULL + negative;
		else bad |= value > 0xffffffffULL;
		p += n + 1;
		return negative ? 0u - std::uint32_t(value) : std::uint32_t(value);
	}

	static const char *after_separator(const char *p) {
		const unsigned mask = separators(_mm256_loadu_si256(reinterpret_cast<const __m256i *>(p)));
		return mask ? p + std::countr_zero(mask) + 1 : nullptr;
	}

	template <bool Signed = false>
	static std::size_t lockstep(const char *(&streams)[4], const char *const (&end)[4], unsigned *const (&out)[4], __m256i &invalid) {
		const char *p[4] = {streams[0], streams[1], streams[2], streams[3]};
		std::size_t done = 0;
		for (;;) {
			std::ptrdiff_t left = end[0] - p[0];
			for (int k = 1; k < 4; ++k) left = std::min(left, end[k] - p[k]);
			const auto steps = std::min(left / 33, std::ptrdiff_t((kCapacity - done) / 2));
			if (steps <= 0) break;
			for (auto j = steps; j; --j, done += 2) {
				unsigned signs0 = 0, signs1 = 0, signs2 = 0, signs3 = 0;
				const auto g0 = two<Signed>(p[0], invalid, &signs0), g1 = two<Signed>(p[1], invalid, &signs1), g2 = two<Signed>(p[2], invalid, &signs2), g3 = two<Signed>(p[3], invalid, &signs3);
				const auto k = _mm256_set1_epi32(0x00012710);
				const auto h01 = _mm256_castsi256_ps(_mm256_madd_epi16(_mm256_packus_epi32(g0, g1), k));
				const auto h23 = _mm256_castsi256_ps(_mm256_madd_epi16(_mm256_packus_epi32(g2, g3), k));
				const auto high = _mm256_castps_si256(_mm256_shuffle_ps(h01, h23, 0x88));
				const auto low = _mm256_castps_si256(_mm256_shuffle_ps(h01, h23, 0xdd));
				auto max_high = _mm256_set1_epi32(42), max_low = _mm256_set1_epi32(94967295);
				auto signs = _mm256_setzero_si256();
				if constexpr (Signed) {
					signs = _mm256_setr_epi32(signs0 & 1, signs1 & 1, signs2 & 1, signs3 & 1, signs0 >> 1, signs1 >> 1, signs2 >> 1, signs3 >> 1);
					max_high = _mm256_set1_epi32(21), max_low = _mm256_add_epi32(_mm256_set1_epi32(47483647), signs);
				}
				const auto overflow = _mm256_or_si256(_mm256_cmpgt_epi32(high, max_high),
					_mm256_and_si256(_mm256_cmpeq_epi32(high, max_high), _mm256_cmpgt_epi32(low, max_low)));
				invalid = _mm256_or_si256(invalid, overflow);
				auto value = _mm256_add_epi32(_mm256_mullo_epi32(high, _mm256_set1_epi32(100000000)), low);
				if constexpr (Signed) {
					const auto mask = _mm256_sub_epi32(_mm256_setzero_si256(), signs);
					value = _mm256_sub_epi32(_mm256_xor_si256(value, mask), mask);
				}
				const auto q = _mm256_permutevar8x32_epi32(value, _mm256_setr_epi32(0, 4, 1, 5, 2, 6, 3, 7));
				const auto q01 = _mm256_castsi256_si128(q), q23 = _mm256_extracti128_si256(q, 1);
				_mm_storel_epi64(reinterpret_cast<__m128i *>(out[0] + done), q01);
				_mm_storeh_pd(reinterpret_cast<double *>(out[1] + done), _mm_castsi128_pd(q01));
				_mm_storel_epi64(reinterpret_cast<__m128i *>(out[2] + done), q23);
				_mm_storeh_pd(reinterpret_cast<double *>(out[3] + done), _mm_castsi128_pd(q23));
			}
		}
		for (int k = 0; k < 4; ++k) streams[k] = p[k];
		return done;
	}

	template <bool Signed = false, class Emit>
	static std::size_t chunk_blocks(const char *&p, const char *limit, std::size_t count, unsigned *const (&out)[4], Emit &&emit) {
		const auto bytes = std::min({kChunk, 2 * (count - 32), std::size_t(limit - p) - 64}) & ~std::size_t(3);
		const std::size_t stream = bytes / 4;
		const char *p1 = after_separator(p + stream), *p2 = after_separator(p + 2 * stream);
		const char *p3 = after_separator(p + 3 * stream), *last = after_separator(p + bytes);
		if (!p1 || !p2 || !p3 || !last) return 0;
		const char *s[4] = {p, p1, p2, p3}, *const end[4] = {p1, p2, p3, last};
		auto invalid = _mm256_setzero_si256();
		const auto done = lockstep<Signed>(s, end, out, invalid);
		bool bad = !_mm256_testz_si256(invalid, invalid);
		std::size_t n[4];
		for (int k = 0; k < 4; ++k) {
			n[k] = done;
			while (s[k] < end[k] && n[k] < kCapacity) out[k][n[k]++] = one<Signed>(s[k], bad);
			bad |= s[k] != end[k];
		}
		const auto parsed = n[0] + n[1] + n[2] + n[3];
		if (bad || parsed > count) return 0;
		for (int k = 0; k < 4; ++k) emit(out[k], n[k]);
		p = last;
		return parsed;
	}

	static std::size_t chunk(const char *&p, const char *limit, unsigned *dst, std::size_t count, unsigned *scratch) {
		unsigned *const out[4] = {dst, scratch, scratch + kCapacity, scratch + 2 * kCapacity};
		bool first = true;
		unsigned *next = dst;
		return chunk_blocks(p, limit, count, out, [&](const unsigned *values, std::size_t n) {
			if (!first) std::memcpy(next, values, n * sizeof(unsigned));
			first = false;
			next += n;
		});
	}

	template <bool Signed = false, class Emit>
	static void read_blocks(FastInput &in, std::size_t count, Emit emit) {
		std::unique_ptr<unsigned[]> scratch;
		std::size_t done = 0;
		bool chunks = true;
		while (done < count) {
			const char *p = in.current;
			while (p != in.end && static_cast<unsigned char>(*p) <= ' ') ++p;
			while (chunks && count - done >= 1024 && in.end - p >= 1088) {
				const auto stride = std::min(kCapacity, count / 4 * 2 + 66);
				if (!scratch) scratch = std::make_unique_for_overwrite<unsigned[]>(4 * stride);
				unsigned *const out[4] = {scratch.get(), scratch.get() + stride, scratch.get() + 2 * stride, scratch.get() + 3 * stride};
				const auto parsed = chunk_blocks<Signed>(p, in.end, count - done, out, emit);
				if (!parsed) {
					chunks = false;
					break;
				}
				done += parsed;
			}
			unsigned tail[64];
			std::size_t used = 0;
			while (!Signed && done + 2 <= count && in.end - p >= 32) {
				const char *next = p;
				auto invalid = _mm256_setzero_si256();
				const auto groups = two(next, invalid);
				if (!_mm256_testz_si256(invalid, invalid)) break;
				const auto halves = _mm256_madd_epi16(_mm256_packus_epi32(groups, groups), _mm256_set1_epi32(0x00012710));
				const unsigned h0 = _mm256_extract_epi32(halves, 0), l0 = _mm256_extract_epi32(halves, 1);
				const unsigned h1 = _mm256_extract_epi32(halves, 4), l1 = _mm256_extract_epi32(halves, 5);
				if (h0 > 42 || (h0 == 42 && l0 > 94967295) || h1 > 42 || (h1 == 42 && l1 > 94967295)) break;
				tail[used++] = h0 * 100000000 + l0;
				tail[used++] = h1 * 100000000 + l1;
				if (used == 64) {
					emit(tail, used);
					used = 0;
				}
				done += 2;
				p = next;
			}
			if (used) emit(tail, used);
			in.current = p;
			if (done < count) {
				std::conditional_t<Signed, std::int32_t, unsigned> value = 0;
				in.read(value);
				emit(reinterpret_cast<unsigned *>(&value), 1);
				++done;
			}
		}
	}

	static void read(FastInput &in, unsigned *out, std::size_t count) {
		read_blocks(in, count, [&](const unsigned *values, std::size_t n) {
			std::memcpy(out, values, n * sizeof(unsigned));
			out += n;
		});
	}

};
}
#pragma GCC pop_options
#endif


namespace fast_io_detail {
#if CP_GCC_LINUX64
inline bool bulk_available() {
#if defined(__AVX2__)
	return true;
#else
	return __builtin_cpu_supports("avx2");
#endif
}
#endif
template <class Emit, class T, std::size_t... I>
void emit_record(Emit &emit, const T *values, std::index_sequence<I...>) {
	emit(values[I]...);
}
}

template <class Emit>
void read_unsigned_blocks(FastInput &input, std::size_t count, Emit emit) {
#if CP_GCC_LINUX64
	if (fast_io_detail::bulk_available()) {
		fast_io_detail::BulkInput::read_blocks(input, count, emit);
		return;
	}
#endif
	std::uint32_t values[64];
	while (count) {
		const auto n = std::min<std::size_t>(count, 64);
		for (std::size_t i = 0; i < n; ++i) input.read(values[i]);
		emit(values, n);
		count -= n;
	}
}

inline void read_unsigned(FastInput &input, std::span<std::uint32_t> out) {
	read_unsigned_blocks(input, out.size(), [&](const std::uint32_t *values, std::size_t count) {
		std::memcpy(out.data(), values, count * sizeof(std::uint32_t));
		out = out.subspan(count);
	});
}

template <std::size_t Fields, class Emit>
void read_unsigned_records(FastInput &input, std::size_t count, Emit emit) {
	static_assert(Fields > 0);
	if (count > std::numeric_limits<std::size_t>::max() / Fields) throw std::length_error("input size");
	std::array<std::uint32_t, Fields> pending;
	std::size_t used = 0;
	constexpr auto indices = std::make_index_sequence<Fields>();
	read_unsigned_blocks(input, count * Fields, [&](const std::uint32_t *values, std::size_t n) {
		std::size_t i = 0;
		if (used) {
			while (used < Fields && i < n) pending[used++] = values[i++];
			if (used == Fields) {
				fast_io_detail::emit_record(emit, pending.data(), indices);
				used = 0;
			}
		}
		for (; i < n && n - i >= Fields; i += Fields) fast_io_detail::emit_record(emit, values + i, indices);
		while (i < n) pending[used++] = values[i++];
	});
}

template <class Emit>
void read_signed_blocks(FastInput &input, std::size_t count, Emit emit) {
#if CP_GCC_LINUX64
	if (fast_io_detail::bulk_available()) {
		fast_io_detail::BulkInput::read_blocks<true>(input, count, [&](const unsigned *values, std::size_t n) {
			emit(reinterpret_cast<const std::int32_t *>(values), n);
		});
		return;
	}
#endif
	std::int32_t values[64];
	while (count) {
		const auto n = std::min<std::size_t>(count, 64);
		for (std::size_t i = 0; i < n; ++i) input.read(values[i]);
		emit(values, n);
		count -= n;
	}
}

template <std::size_t Fields, class Emit>
void read_signed_records(FastInput &input, std::size_t count, Emit emit) {
	static_assert(Fields > 0);
	if (count > std::numeric_limits<std::size_t>::max() / Fields) throw std::length_error("input size");
	std::array<std::int32_t, Fields> pending;
	std::size_t used = 0;
	constexpr auto indices = std::make_index_sequence<Fields>();
	read_signed_blocks(input, count * Fields, [&](const std::int32_t *values, std::size_t n) {
		std::size_t i = 0;
		if (used) {
			while (used < Fields && i < n) pending[used++] = values[i++];
			if (used == Fields) {
				fast_io_detail::emit_record(emit, pending.data(), indices);
				used = 0;
			}
		}
		for (; i < n && n - i >= Fields; i += Fields) fast_io_detail::emit_record(emit, values + i, indices);
		while (i < n) pending[used++] = values[i++];
	});
}


#line 4 "components/fast_io_residue_input.hpp"
#include <optional>
namespace fast_io_detail {
#if CP_GCC_LINUX64
#pragma GCC push_options
_Pragma("GCC target(\"avx2\")")
#pragma GCC optimize("O3")
struct ResidueParser {
	struct alignas(32) Shuffle {
		std::array<signed char, 32> first, second;
	};
	static constexpr auto slot = [](unsigned mask) { return mask * 3718277101u >> 24; };
	static inline constexpr auto table = [] {
		struct {
			Shuffle controls[256];
			std::uint64_t keys[256];
		} t{};
		for (auto &key : t.keys) key = ~std::uint64_t(0);
		for (int i = 0; i < 81; ++i) {
			Shuffle row;
			row.first.fill(-1);
			row.second.fill(-1);
			std::uint64_t mask = 0;
			int start = 0, code = i;
			for (int j = 0; j < 4; ++j, code /= 3) {
				const int n = 7 + code % 3;
				auto &v = j % 2 ? row.second : row.first;
				for (int k = 0; k < n; ++k) v[16 * (1 + j / 2) - n + k] = start + k - 8 * j;
				mask |= 1ULL << (start + n);
				start += n + 1;
			}
			const auto index = slot(unsigned(mask >> 8));
			assert(t.keys[index] == ~std::uint64_t(0));
			t.keys[index] = mask;
			t.controls[index] = row;
		}
		return t;
	}();
	static __m256i load(const char *p) { return _mm256_loadu_si256(reinterpret_cast<const __m256i *>(p)); }
	static __m256i digits(const char *p) { return _mm256_sub_epi8(load(p), _mm256_set1_epi8('0')); }
	static unsigned separators(__m256i values) { return _mm256_movemask_epi8(values); }
	static __m256i groups(__m256i bytes, const std::array<signed char, 32> &row) {
		const auto order = _mm256_load_si256(reinterpret_cast<const __m256i *>(row.data()));
		const auto v = _mm256_shuffle_epi8(bytes, order);
		return _mm256_madd_epi16(_mm256_maddubs_epi16(v, _mm256_set1_epi16(0x010a)), _mm256_set1_epi32(0x00010064));
	}
	static __m256 halves(__m256i a, __m256i b, const Shuffle &row) {
		const auto pairs = _mm256_packus_epi32(groups(a, row.first), groups(b, row.second));
		return _mm256_castsi256_ps(_mm256_madd_epi16(pairs, _mm256_set1_epi32(0x00012710)));
	}
	static __m256i join(__m256 x, __m256 y) {
		const auto high = _mm256_castps_si256(_mm256_shuffle_ps(x, y, 0x88));
		const auto low = _mm256_castps_si256(_mm256_shuffle_ps(x, y, 0xdd));
		const auto values = _mm256_add_epi32(_mm256_mullo_epi32(high, _mm256_set1_epi32(100000000)), low);
		return _mm256_permute4x64_epi64(values, 0xd8);
	}
	static bool nine(const char *p, unsigned *out) {
		const auto a = digits(p), b = digits(p + 8), c = digits(p + 40), d = digits(p + 48);
		constexpr unsigned m0 = (1u << 9) | (1u << 19) | (1u << 29), m1 = (m0 >> 8) | (1u << 31);
		constexpr auto &row = table.controls[slot(m1)];
		const auto bad = (separators(a) ^ m0) | (separators(b) ^ m1) | (separators(c) ^ m0) | (separators(d) ^ m1);
		if (bad) return false;
		_mm256_storeu_si256(reinterpret_cast<__m256i *>(out), join(halves(a, b, row), halves(c, d, row)));
		return true;
	}
	static bool one(const char *p, unsigned *out) {
		const auto bytes = digits(p);
		if (separators(bytes) != 0xaaaaaaaa) return false;
		const auto values = _mm256_and_si256(bytes, _mm256_set1_epi16(15));
		_mm256_storeu_si256(reinterpret_cast<__m256i *>(out), _mm256_cvtepu16_epi32(_mm256_castsi256_si128(values)));
		_mm256_storeu_si256(reinterpret_cast<__m256i *>(out + 8), _mm256_cvtepu16_epi32(_mm256_extracti128_si256(values, 1)));
		return true;
	}
#if defined(__AVX512VBMI__) && defined(__AVX512VL__) && defined(__AVX512BW__) && defined(__BMI2__)
	static constexpr int batch = 6;
	static constexpr auto slot_six = [](std::uint64_t mask) { return mask * 11727473301560882149ULL >> 56; };
	struct alignas(64) Entry {
		unsigned char order[56];
		std::uint64_t key;
	};
	static inline constexpr auto table_six = [] {
		std::array<Entry, 256> a{};
		for (auto &entry : a) entry.key = ~std::uint64_t(0);
		for (int i = 0; i < 729; ++i) {
			Entry row{};
			int at = 0;
			for (int j = 0, z = i; j < 6; ++j, z /= 3) {
				const int n = 7 + z % 3;
				for (int k = 0; k < 8; ++k) row.order[8 * j + k] = n + k < 8 ? at + n : at + n + k - 8;
				row.order[48 + j] = n == 9 ? at : at + n;
				at += n;
				row.key |= 1ULL << at++;
			}
			auto &entry = a[slot_six(row.key)];
			if (entry.key == ~std::uint64_t(0) || entry.key < row.key) entry = row;
		}
		return a;
	}();
#if defined(__AVX512VBMI2__)
	static bool mixed(const char *p, const char *limit, std::size_t count) {
		int short_fields = 0;
		constexpr int sample = 16;
		const auto gap = std::min<std::size_t>((limit - p - 64) / (sample - 1), count / sample * 4);
		for (int i = 0; i < sample; ++i) {
			const auto x = _mm512_cmplt_epi8_mask(_mm512_loadu_si512(p + gap * i), _mm512_set1_epi8('0'));
			short_fields += std::popcount((x >> 10) & ~(x | (x >> 1)));
		}
		return short_fields >= 4;
	}
	[[gnu::always_inline]] static __m512i varied_six(__m512i bytes, std::uint64_t spaces, std::uint64_t &mismatch) {
		static constexpr auto layout = [] {
			struct alignas(64) Layout { signed char index[64], last[64], prev[64], shift[64]; };
			Layout t{};
			for (int i = 0; i < 64; ++i) {
				const int j = i < 48 ? i / 8 : i % 6;
				t.index[i] = i;
				t.last[i] = j;
				t.prev[i] = j - 1;
				t.shift[i] = i < 48 ? i % 8 - 8 : i < 54 ? -9 : -2;
			}
			return t;
		}();
		const auto ends = _mm512_mask_compress_epi8(_mm512_set1_epi8(-1), spaces, _mm512_load_si512(layout.index));
		const auto last = _mm512_permutexvar_epi8(_mm512_load_si512(layout.last), ends);
		const auto prev = _mm512_permutexvar_epi8(_mm512_load_si512(layout.prev), ends);
		const auto order = _mm512_add_epi8(last, _mm512_load_si512(layout.shift));
		mismatch |= _mm512_cmpgt_epu8_mask(_mm512_sub_epi8(order, prev), _mm512_set1_epi8(8)) & (63ULL << 54);
		return _mm512_maskz_permutexvar_epi8(_mm512_cmpgt_epi8_mask(order, prev), order, _mm512_sub_epi8(bytes, _mm512_set1_epi8('0')));
	}
#endif
	template <bool Flexible>
	[[gnu::always_inline]] static __m256i six(const char *&p, std::uint64_t &mismatch) {
		const auto bytes = _mm512_loadu_si512(p);
		const auto spaces = _mm512_cmplt_epi8_mask(bytes, _mm512_set1_epi8('0'));
		const auto end = _pdep_u64(32, spaces);
		const auto mask = (end ^ (end - 1)) & spaces;
		const auto &entry = table_six[slot_six(mask)];
		p += std::countr_zero(end) + 1;
		__m512i z;
#if defined(__AVX512VBMI2__)
		if (Flexible || entry.key != mask) [[unlikely]] z = varied_six(bytes, spaces, mismatch);
		else
#else
		mismatch |= entry.key ^ mask;
#endif
			z = _mm512_permutexvar_epi8(_mm512_load_si512(&entry), _mm512_subs_epu8(bytes, _mm512_set1_epi8('0')));
		const auto pairs = _mm512_maddubs_epi16(z, _mm512_set1_epi16(0x010a));
		const auto groups = _mm512_madd_epi16(pairs, _mm512_set1_epi32(0x00010064));
		const auto low = _mm256_madd_epi16(_mm512_cvtepi32_epi16(groups), _mm256_set1_epi32(0x00012710));
		const auto high = _mm256_cvtepu8_epi32(_mm512_extracti32x4_epi32(z, 3));
		return _mm256_add_epi32(low, _mm256_mullo_epi32(high, _mm256_set1_epi32(100000000)));
	}
	template <bool Flexible>
	[[gnu::always_inline]] static bool decode(const char *&s, const char *&t, unsigned *x, unsigned *y) {
		std::uint64_t mismatch = 0;
		const auto u = six<Flexible>(s, mismatch), v = six<Flexible>(t, mismatch);
		if (mismatch) return false;
		_mm256_mask_storeu_epi32(x, 63, u);
		_mm256_mask_storeu_epi32(y, 63, v);
		return true;
	}
#else
	static constexpr int batch = 4;
	[[gnu::always_inline]] static __m256 four(const char *&p, std::uint64_t &mismatch) {
		const auto a = digits(p), b = digits(p + 8);
		const unsigned high = separators(b);
		const auto mask = separators(a) | (std::uint64_t(high) << 8);
		const auto i = slot(high);
		mismatch |= table.keys[i] ^ mask;
		p = p + 40 - std::countl_zero(high);
		return halves(a, b, table.controls[i]);
	}
	template <bool Flexible>
	[[gnu::always_inline]] static bool decode(const char *&s, const char *&t, unsigned *x, unsigned *y) {
		std::uint64_t mismatch = 0;
		const auto v = join(four(s, mismatch), four(t, mismatch));
		if (mismatch) return false;
		_mm_storeu_si128(reinterpret_cast<__m128i *>(x), _mm256_castsi256_si128(v));
		_mm_storeu_si128(reinterpret_cast<__m128i *>(y), _mm256_extracti128_si256(v, 1));
		return true;
	}
#endif
	static constexpr std::size_t min_count = batch == 6 ? 256 : 1024;
	static bool enough(std::size_t count, std::ptrdiff_t bytes) {
		return count >= min_count && bytes >= (batch == 6 ? 384 : 1088);
	}
	template <bool Flexible>
	[[gnu::always_inline]] static bool pair(const char *&a, const char *&b, unsigned *x, unsigned *y, unsigned &fails) {
		const char *s = a, *t = b;
		if (!decode<Flexible>(s, t, x, y)) [[unlikely]] {
			if (!fails) return false;
			--fails;
			bool bad = false;
			for (int k = 0; k < batch; ++k) {
				x[k] = BulkInput::one(a, bad);
				y[k] = BulkInput::one(b, bad);
			}
			return !bad;
		}
		a = s;
		b = t;
		return true;
	}
	template <bool Flexible>
	[[gnu::noinline]] static void varied(const char *&p, const char *limit, unsigned *&out, std::size_t &count) {
		constexpr std::size_t stream = 32768;
		alignas(32) unsigned scratch[3][stream / 2 + 32];
		while (enough(count, limit - p)) {
			const auto cap = Flexible || batch == 4 ? (count - 64) / 2 : 2 * (count - 64);
			const auto len = std::min({stream, cap, std::size_t(limit - p - 128) / 4});
			const char *cur[4] = {p}, *end[4];
			unsigned *dst[4] = {out, scratch[0], scratch[1], scratch[2]};
			for (int i = 0; i < 4; ++i) {
				end[i] = BulkInput::after_separator(p + (i + 1) * len);
				if (!end[i]) return;
				if (i != 3) cur[i + 1] = end[i];
			}
			unsigned done = 0, fails = len / 512 + 4;
			for (;;) {
				auto left = end[0] - cur[0];
				for (int i = 1; i < 4; ++i) left = std::min(left, end[i] - cur[i]);
				if (left < 11 * batch) break;
				for (auto steps = left / (11 * batch); steps; --steps, done += batch) {
					if (!pair<Flexible>(cur[0], cur[1], dst[0] + done, dst[1] + done, fails)) return;
					if (!pair<Flexible>(cur[2], cur[3], dst[2] + done, dst[3] + done, fails)) return;
				}
			}
			bool bad = false;
			unsigned total = 0;
			for (int i = 0; i < 4; ++i) {
				unsigned n = done;
				while (cur[i] < end[i] && !bad) dst[i][n++] = BulkInput::one(cur[i], bad);
				if (bad || cur[i] != end[i] || total + n > count) return;
				if (i) std::memcpy(out + total, dst[i], n * sizeof(unsigned));
				total += n;
			}
			count -= total;
			out += total;
			p = end[3];
		}
	}
	static std::size_t read(const char *&p, const char *limit, unsigned *out, std::size_t count) {
		while (p != limit && static_cast<unsigned char>(*p) <= ' ') ++p;
		while (count >= 8 && limit - p >= 80 && nine(p, out)) p += 80, out += 8, count -= 8;
		while (count >= 16 && limit - p >= 32 && one(p, out)) p += 32, out += 16, count -= 16;
		if (enough(count, limit - p)) {
#if defined(__AVX512VBMI__) && defined(__AVX512VL__) && defined(__AVX512BW__) && defined(__BMI2__) && defined(__AVX512VBMI2__)
			if (mixed(p, limit, count)) varied<true>(p, limit, out, count);
			else
#endif
				varied<false>(p, limit, out, count);
		}
		return count;
	}
};
#pragma GCC pop_options

class ResidueInput {
	friend struct U64Parser;
	friend struct QueryParser;
	friend struct SmallInput;
	std::optional<FastInput> fallback;
	const char *p = "", *end = p;
	void *mapping = MAP_FAILED;
	std::size_t size = 0, discarded = 0;

public:
	explicit ResidueInput(FILE *file = stdin, std::size_t populate_limit = 1u << 24) {
		struct stat st;
		const auto offset = ftello(file);
		const int fd = fileno(file);
		if (__builtin_cpu_supports("avx2") && fd >= 0 && offset >= 0 && !fstat(fd, &st) && S_ISREG(st.st_mode) && st.st_size > offset) {
			size = st.st_size;
			const int flags = offset == 0 && size <= populate_limit ? MAP_PRIVATE | MAP_POPULATE : MAP_PRIVATE;
			mapping = mmap(nullptr, size, PROT_READ, flags, fd, 0);
			if (mapping != MAP_FAILED) {
				p = static_cast<const char *>(mapping) + offset;
				end = static_cast<const char *>(mapping) + size;
				return;
			}
		}
		fallback.emplace(file);
	}
	void discard_read_pages() {
		if (mapping == MAP_FAILED) return;
		long page = sysconf(_SC_PAGESIZE);
		if (page <= 0) return;
		auto *base = static_cast<char *>(mapping);
		const auto done = std::size_t((p - base) / page * page);
		if (done > discarded) {
			if (!discarded) static_cast<void>(madvise(base, size, MADV_SEQUENTIAL));
			static_cast<void>(madvise(base + discarded, done - discarded, MADV_DONTNEED));
			discarded = done;
		}
	}
	~ResidueInput() {
		if (mapping != MAP_FAILED) munmap(mapping, size);
	}
	template<class T>
	bool read(T &value) {
		if (fallback) return fallback->read(value);
		while (p != end && static_cast<unsigned char>(*p) <= ' ') ++p;
		auto r = std::from_chars(p, end, value);
		p = r.ptr;
		return r.ec == std::errc{};
	}
	friend void read_unsigned(ResidueInput &input, std::span<unsigned> values) {
		if (!input.fallback) {
			const auto left = ResidueParser::read(input.p, input.end, values.data(), values.size());
			values = values.last(left);
			if (left < ResidueParser::min_count) {
				for (auto &v : values) input.read(v);
				return;
			}
			input.fallback.emplace(std::string_view(input.p, input.end - input.p));
		}
		::read_unsigned(*input.fallback, values);
	}
};
#else
using ResidueInput = FastInput;
#endif
}

#line 5 "components/fast_io_queries.hpp"

template<unsigned Min, unsigned Max, class Arity, class Emit>
void read_unsigned_queries(FastInput &in, std::size_t count, Arity arity, Emit emit) {
	static_assert(Min > 0 && Min <= Max);
	if (count > std::numeric_limits<std::size_t>::max() / Min) throw std::length_error("input size");
	std::uint32_t pending[Max]{};
	unsigned used = 0;
	while (count >= 256 && count * Min > used) {
		read_unsigned_blocks(in, Min * count - used, [&](const std::uint32_t *p, std::size_t n) {
			if (used) {
				unsigned fields = arity(pending[0]);
				while (n && used < fields) {
					pending[used++] = *p++;
					--n;
				}
				if (used < fields) return;
				emit(pending);
				used = 0;
				--count;
			}
			while (n >= Max) {
				unsigned fields = arity(*p);
				emit(p);
				p += fields;
				n -= fields;
				--count;
			}
			while (n && n >= arity(*p)) {
				unsigned fields = arity(*p);
				emit(p);
				p += fields;
				n -= fields;
				--count;
			}
			while (n) { pending[used++] = *p++; --n; }
		});
	}
	while (count--) {
		if (!used) in.read(pending[used++]);
		unsigned fields = arity(pending[0]);
		while (used < fields) in.read(pending[used++]);
		emit(pending);
		used = 0;
	}
}

#if CP_GCC_LINUX64 && defined(__AVX2__)
namespace fast_io_detail {
struct QueryParser {
	struct alignas(32) Row { unsigned char index[32]; };
	static inline constexpr auto rows = [] {
		std::array<Row, 22 * 16> table{};
		for (int n = 1; n <= 21; ++n) for (int m = 1; m <= 11; ++m) {
			auto &row = table[16 * n + m].index;
			for (auto &x : row) x = 128;
			for (int j = 2; j < m; ++j) row[16 - m + j] = j;
			int offset = m == 3 ? 4 : 5;
			for (int j = m + 1; j < n; ++j) row[32 - n + j] = j - offset;
		}
		return table;
	}();
	template<class Arity, class Emit>
	static void read(ResidueInput &in, std::size_t count, Arity arity, Emit emit) {
		if (in.fallback) return read_unsigned_queries<1, 3>(*in.fallback, count, arity, emit);
		unsigned record[3]{};
		const char *p = in.p;
		while (p != in.end && static_cast<unsigned char>(*p) <= ' ') ++p;
		auto raw = in.end - p >= 32 ? _mm256_loadu_si256(reinterpret_cast<const __m256i *>(p)) : _mm256_setzero_si256();
		bool filled = false;
		std::array<unsigned, 3> last{};
		while (count && in.end - p >= 64) {
			unsigned lines = _mm256_movemask_epi8(_mm256_cmpeq_epi8(raw, _mm256_set1_epi8('\n')));
			unsigned spaces = _mm256_movemask_epi8(_mm256_cmpeq_epi8(raw, _mm256_set1_epi8(' ')));
			unsigned n = std::countr_zero(lines), m = std::countr_zero(lines | (spaces & ~3u));
			if (n > 21 || m > 11) [[unlikely]] break;
			record[0] = p[0] - '0';
			auto second = _mm_loadu_si128(reinterpret_cast<const __m128i *>(p + 5));
			if (m == 3) [[unlikely]] second = _mm_loadu_si128(reinterpret_cast<const __m128i *>(p + 4));
			auto row = _mm256_load_si256(reinterpret_cast<const __m256i *>(rows[n * 16 + m].index));
			auto bytes = _mm256_inserti128_si256(raw, second, 1);
			auto digits = _mm256_shuffle_epi8(_mm256_sub_epi8(bytes, _mm256_set1_epi8('0')), row);
			auto groups = _mm256_madd_epi16(_mm256_maddubs_epi16(digits, _mm256_set1_epi16(0x010a)), _mm256_set1_epi32(0x00010064));
			auto packed = _mm_packus_epi32(_mm256_castsi256_si128(groups), _mm256_extracti128_si256(groups, 1));
			auto halves = _mm_madd_epi16(packed, _mm_set1_epi32(0x00012710));
			auto pair = _mm_add_epi32(_mm_mullo_epi32(halves, _mm_set1_epi32(100000000)), _mm_srli_epi64(halves, 32));
			_mm_storel_epi64(reinterpret_cast<__m128i *>(record + 1), _mm_shuffle_epi32(pair, 0x88));
			p += n + 1;
			raw = _mm256_loadu_si256(reinterpret_cast<const __m256i *>(p));
			if (filled) emit(last.data());
			last = {record[0], record[1], record[2]};
			filled = true;
			--count;
		}
		if (filled) emit(last.data());
		in.p = p;
		while (count--) {
			in.read(record[0]);
			unsigned fields = arity(record[0]);
			for (unsigned i = 1; i < fields; ++i) in.read(record[i]);
			emit(record);
		}
	}
};

template<class Arity, class Emit>
void read_short_queries(ResidueInput &in, std::size_t count, Arity arity, Emit emit) {
	QueryParser::read(in, count, arity, emit);
}
}
#else
namespace fast_io_detail {
template<class Arity, class Emit>
void read_short_queries(ResidueInput &in, std::size_t count, Arity arity, Emit emit) {
	for (std::uint32_t record[3]{}; count; --count) {
		in.read(record[0]);
		unsigned fields = arity(record[0]);
		for (unsigned i = 1; i < fields; ++i) in.read(record[i]);
		emit(record);
	}
}
}
#endif

#line 1 "math/mint.hpp"


#line 5 "math/mint.hpp"
#include <istream>
#include <ostream>
#line 8 "math/mint.hpp"

namespace mint_detail {
template <class I>
constexpr bool mint_integral = std::is_integral_v<I>
#if defined(__SIZEOF_INT128__)
							   || std::is_same_v<I, __int128> || std::is_same_v<I, unsigned __int128>
#endif
	;
struct [[gnu::warn_unused]] Mint {
	using mint = Mint;
	unsigned v = 0;
	[[nodiscard]] static constexpr unsigned mod() { return 998244353; }
	[[nodiscard]] static unsigned reduce(unsigned long long x) {
		return (x + (unsigned long long)(unsigned(x) * 998244351u) * mod()) >> 32;
	}
	Mint() = default;
	template <class I, std::enable_if_t<mint_integral<I>, int> = 0>
	Mint(I x) {
		long long r = x % (long long)mod();
		if (r < 0) r += mod();
		v = reduce((unsigned long long)r * 932051910);
	}
	[[nodiscard]] static Mint raw(unsigned x) {
		return word(reduce((unsigned long long)x * 932051910));
	}
	[[nodiscard]] static Mint word(unsigned x) {
		Mint a;
		a.v = x;
		return a;
	}
	[[nodiscard]] unsigned val() const {
		unsigned r = reduce(v);
		return r < mod() ? r : r - mod();
	}
	friend std::istream &operator>>(std::istream &is, Mint &x) {
		long long value;
		if (is >> value) x = Mint(value);
		return is;
	}
	friend std::ostream &operator<<(std::ostream &os, const Mint &x) {
		return os << x.val();
	}
	Mint &operator+=(Mint b) {
		v += b.v;
		if (v >= 2 * mod()) v -= 2 * mod();
		return *this;
	}
	Mint &operator-=(Mint b) {
		v -= b.v;
		if (v >> 31) v += 2 * mod();
		return *this;
	}
	Mint &operator*=(Mint b) {
		v = reduce((unsigned long long)v * b.v);
		return *this;
	}
	Mint &operator/=(Mint b) { return *this *= b.inv(); }
	Mint &operator++() { return *this += 1; }
	Mint &operator--() { return *this -= 1; }
	Mint operator++(int) {
		Mint a = *this;
		++*this;
		return a;
	}
	Mint operator--(int) {
		Mint a = *this;
		--*this;
		return a;
	}
	[[nodiscard]] Mint operator+() const { return *this; }
	[[nodiscard]] Mint operator-() const { return word(v ? 2 * mod() - v : 0); }
	[[nodiscard]] Mint operator+(Mint b) const { return Mint(*this) += b; }
	[[nodiscard]] Mint operator-(Mint b) const { return Mint(*this) -= b; }
	[[nodiscard]] Mint operator*(Mint b) const { return Mint(*this) *= b; }
	[[nodiscard]] Mint operator/(Mint b) const { return Mint(*this) /= b; }
	[[nodiscard]] bool operator==(Mint b) const { return (v < mod() ? v : v - mod()) == (b.v < mod() ? b.v : b.v - mod()); }
	[[nodiscard]] bool operator!=(Mint b) const { return !(*this == b); }
	template <class I, std::enable_if_t<mint_integral<I>, int> = 0>
	[[nodiscard]] friend Mint operator+(I a, Mint b) { return Mint(a) + b; }
	template <class I, std::enable_if_t<mint_integral<I>, int> = 0>
	[[nodiscard]] friend Mint operator-(I a, Mint b) { return Mint(a) - b; }
	template <class I, std::enable_if_t<mint_integral<I>, int> = 0>
	[[nodiscard]] friend Mint operator*(I a, Mint b) { return Mint(a) * b; }
	template <class I, std::enable_if_t<mint_integral<I>, int> = 0>
	[[nodiscard]] friend Mint operator/(I a, Mint b) { return Mint(a) / b; }
	template <class I, std::enable_if_t<mint_integral<I>, int> = 0>
	[[nodiscard]] friend bool operator==(I a, Mint b) { return Mint(a) == b; }
	template <class I, std::enable_if_t<mint_integral<I>, int> = 0>
	[[nodiscard]] friend bool operator!=(I a, Mint b) { return Mint(a) != b; }
	[[nodiscard]] Mint pow(long long n) const {
		if (!n) return 1;
		unsigned long long k = n;
		Mint r(1), a = *this;
		if (n < 0) a = inv(), k = -k;
		for (; k > 1; k >>= 1, a *= a)
			if (k & 1) r *= a;
		return r * a;
	}
#if CP_GCC_X86
	[[gnu::optimize("O3")]]
#endif
	[[nodiscard, gnu::noinline]] Mint inv() const {
		assert(*this != Mint(0));
		Mint a2 = *this * *this, a3 = a2 * *this;
		Mint a7 = a3 * a3 * *this;
		Mint a31 = a7;
		for (int i = 0; i < 2; ++i) a31 *= a31;
		a31 *= a3;
		Mint r = a7;
		for (int i = 0; i < 3; ++i) r *= r;
		r *= a3;
		r *= r;
		for (int j = 0; j < 4; ++j) {
			for (int i = 0; i < 5; ++i) r *= r;
			r *= a31;
		}
		for (int i = 0; i < 3; ++i) r *= r;
		return r * a7;
	}
};
} // namespace mint_detail

using mint = mint_detail::Mint;
using fps_mint = mint;


#line 9 "test/offline_dynamic_tree_path_composite.test.cpp"

using S = std::array<mint, 2>;
S op(const S &a, const S &b) { return {a[0] * b[0], a[1] * b[0] + b[1]}; }
S e() { return {1, 0}; }

int main() {
	FastInput input;
	FastOutput output;
	int n = 0, q = 0;
	input.read(n);
	input.read(q);
	std::vector<S> values;
	values.reserve(n);
	read_unsigned_records<2>(input, n, [&](unsigned x, unsigned y) { values.push_back({mint::raw(x), mint::raw(y)}); });
	std::vector<std::pair<int, int>> edges;
	edges.reserve(n - 1);
	read_unsigned_records<2>(input, n - 1, [&](unsigned u, unsigned v) { edges.emplace_back(u, v); });
	OfflineDynamicTreePath<S, op, e> tree(std::move(values), std::move(edges));
	tree.reserve(q);
	std::vector<mint> init;
	init.reserve(q);
	read_unsigned_queries<4, 5>(input, q, [](unsigned t) { return t == 0 ? 5u : 4u; }, [&](const std::uint32_t *p) {
		if (p[0] == 0) tree.relink(p[1], p[2], p[3], p[4]);
		else if (p[0] == 1) tree.set(p[1], {mint::raw(p[2]), mint::raw(p[3])});
		else {
			tree.query_prod(p[1], p[2]);
			init.push_back(mint::raw(p[3]));
		}
	});
	int k = 0;
	for (auto f : tree.solve()) output.println((f[0] * init[k++] + f[1]).val());
}
