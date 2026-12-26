#ifndef PATH_ROPE_HPP
#define PATH_ROPE_HPP

#include <algorithm>
#include "assert.hpp"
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
#endif
