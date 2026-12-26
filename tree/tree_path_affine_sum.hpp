#ifndef TREE_PATH_AFFINE_SUM_HPP
#define TREE_PATH_AFFINE_SUM_HPP

#include "../components/weighted_heavy_paths.hpp"
#include "../components/aligned_allocator.hpp"
#include <algorithm>
#include <limits>
#include <span>
#include <utility>
#include <vector>

template<class T, bool fixed_root = false> class TreePathAffineSum {
  public:
	struct Edge { int u, v; T a, b; };

  private:
	struct Path { T a, up, down; };
	struct Node { Path path; int parent; };
	struct Vertex { int leaf; T value; };
	struct EdgeInfo { int leaf; T size, other, b; };
	std::vector<Node, AlignedAllocator<Node, std::max<std::size_t>(64, alignof(Node))>> nodes_;
	std::vector<Vertex> vertices_;
	std::vector<EdgeInfo> edges_;
	int root_ = -1;

	static Path join(const Path& high, const Path& low) {
		return {high.a * low.a, high.up + high.a * low.up, low.down + low.a * high.down};
	}
	void build(std::span<const T> values, std::span<const Edge> edges) {
		assert(values.size() <= std::size_t(std::numeric_limits<int>::max() / 2));
		int n = int(values.size());
		weighted_heavy_paths_detail::Layout tree(n, edges);
		vertices_.reserve(n);
		for (const auto& x : values) vertices_.push_back({-1, x});
		edges_.resize(edges.size());
		nodes_.resize(tree.clusters);
		int lo = 0, hi = tree.clusters;
		struct Fragment { int child; Path path; };
		auto leaf = [&](int v) {
			const auto& x = tree.vertices[v];
			T h = vertices_[v].value;
			if (!v) return Fragment{~v, {T(1), h, h}};
			const auto& e = edges[x.edge];
			T size(x.size), other(n - x.size);
			edges_[x.edge] = {-1, size, other, e.b};
			return Fragment{~v, {e.a, e.a * h + size * e.b, h + other * e.b}};
		};
		auto place = [&](const Fragment& part, int index) {
			nodes_[index].path = part.path;
			if (part.child < 0) {
				int v = ~part.child;
				vertices_[v] = {index, values[v]};
				if (v) edges_[tree.vertices[v].edge].leaf = index;
			} else {
				nodes_[part.child].parent = nodes_[part.child + 1].parent = index;
			}
		};
		auto merge = [&](const Fragment& a, const Fragment& b) {
			int index = lo;
			place(a, lo++), place(b, lo++);
			return Fragment{index, join(a.path, b.path)};
		};
		for (int head : tree.order) if (tree.is_head(head)) {
			auto top = tree.vertices[head].heavy == -1 ? leaf(head) : tree.fold(head, leaf, merge);
			place(top, --hi);
			int p = tree.vertices[head].parent;
			nodes_[hi].parent = -2 - p;
			if (p != -1) vertices_[p].value += top.path.up;
		}
		assert(lo == hi);
		root_ = n ? hi : -1;
		for (int i = hi + 1; i < tree.clusters; ++i) {
			int& p = nodes_[i].parent;
			p = -2 - vertices_[-2 - p].leaf;
		}
	}
	void add(int i, T change) {
		while (true) {
			T diff[2]{change, change * nodes_[i].path.a};
			while (true) {
				auto& x = nodes_[i];
				x.path.up += diff[1];
				x.path.down += diff[0];
				int p = x.parent;
				if (p < 0) {
					if (p == -1) return;
					i = -2 - p;
					change = diff[1];
					break;
				}
				diff[i & 1] *= nodes_[i ^ 1].path.a;
				i = p;
			}
		}
	}
	template<class Record>
	void prefetch(const Record& record, int levels) const {
		assert(levels >= 0);
#if defined(__GNUC__) || defined(__clang__)
		if (!levels) {
			__builtin_prefetch(&record);
			return;
		}
		int i = record.leaf;
		for (int d = 0; d < levels; ++d) {
			__builtin_prefetch(&nodes_[i]);
			if (d + 1 == levels) break;
			int p = nodes_[i].parent;
			if (p == -1) break;
			i = p < 0 ? -2 - p : p;
		}
#else
		(void)record, (void)levels;
#endif
	}

  public:
	TreePathAffineSum() = default;
	TreePathAffineSum(std::span<const T> values, std::span<const Edge> edges) { build(values, edges); }
	int size() const { return int(vertices_.size()); }
	bool empty() const { return vertices_.empty(); }
	void set_vertex(int v, T value) {
		assert(0 <= v && v < size());
		auto& x = vertices_[v];
		add(x.leaf, value - std::exchange(x.value, value));
	}
	void set_edge(int e, T a, T b) {
		assert(0 <= e && e < int(edges_.size()));
		auto& edge = edges_[e];
		int i = edge.leaf;
		T h = nodes_[i].path.down - edge.other * edge.b;
		edge.b = b;
		Path cur{a, a * h + b * edge.size, h + b * edge.other};
		while (true) {
			auto& x = nodes_[i];
			int p = x.parent;
			if (p < 0) {
				T delta = cur.up - x.path.up;
				x.path = cur;
				if (p != -1) add(-2 - p, delta);
				return;
			}
			x.path = cur;
			cur = join(nodes_[i & ~1].path, nodes_[i | 1].path);
			i = p;
		}
	}
	T all_prod() const { return empty() ? T(0) : nodes_[root_].path.up; }
	T sum_from(int root) const {
		assert(0 <= root && root < size());
		int i = vertices_[root].leaf;
		T ans(0), carry(1);
		while (true) {
			T factor[2]{carry, carry * nodes_[i].path.a};
			ans += carry * nodes_[i].path.down;
			while (true) {
				const auto& x = nodes_[i];
				int p = x.parent;
				if (p < 0) {
					if (p == -1) return ans;
					ans -= factor[1] * x.path.up;
					carry = factor[1];
					i = -2 - p;
					break;
				}
				const auto& y = nodes_[i ^ 1].path;
				T& f = factor[i & 1];
				ans += f * (i & 1 ? y.down : y.up);
				f *= y.a;
				i = p;
			}
		}
	}
	void prefetch_vertex(int v, int levels = 1) const {
		assert(0 <= v && v < size());
		prefetch(vertices_[v], levels);
	}
	void prefetch_edge(int e, int levels = 1) const {
		assert(0 <= e && e < int(edges_.size()));
		prefetch(edges_[e], levels);
	}
};

template<class T> class TreePathAffineSum<T, true> {
  public:
	using Edge = typename TreePathAffineSum<T>::Edge;

  private:
	struct Node { T a, sum, right; int next; };
	struct EdgeInfo { int leaf; T size, b; };
	std::vector<Node, AlignedAllocator<Node, std::max<std::size_t>(64, alignof(Node))>> nodes_;
	std::vector<int> parent_, index_;
	std::vector<EdgeInfo> edges_;
	T total_ = T(0);
	int n_ = 0;

	void build(std::span<const T> values, std::span<const Edge> edges) {
		assert(values.size() <= std::size_t(std::numeric_limits<int>::max() / 2));
		n_ = int(values.size());
		weighted_heavy_paths_detail::OrderedLayout tree(n_, edges);
		nodes_.resize(tree.clusters);
		edges_.resize(edges.size());
		parent_.resize(tree.clusters);
		index_.resize(n_);
		for (int i = 0; i < n_; ++i) {
			int v = tree.order[i];
			auto& x = nodes_[i];
			index_[v] = i;
			x.sum = T(0);
#if defined(__GNUC__) || defined(__clang__)
			if (i + 12 < n_ - 1) {
				int e = tree.vertices[i + 12].edge;
				__builtin_prefetch(&edges[e]);
				__builtin_prefetch(&edges_[e], 1);
			}
#endif
			if (i + 1 == n_) {
				x.a = T(1);
				x.right = T(0);
				break;
			}
			const auto& info = tree.vertices[i];
			const auto& e = edges[info.edge];
			T size(info.size);
			x.a = e.a;
			x.right = size * e.b;
			edges_[info.edge] = {i, size, e.b};
		}
		struct Fragment { int id; T a, sum; };
		auto leaf = [&](int i) {
			auto& x = nodes_[i];
			T offset = x.right;
			x.right = values[tree.order[i]];
			x.sum += x.right;
			return Fragment{i, x.a, x.a * x.sum + offset};
		};
		int pos = n_;
		auto merge = [&](const Fragment& p, const Fragment& q) {
			int i = pos++;
			auto& x = nodes_[i];
			x.a = p.a;
			x.sum = q.sum;
			x.right = q.a;
			parent_[p.id] = i;
			parent_[q.id] = i | std::numeric_limits<int>::min();
			nodes_[p.id].next = ~i;
			nodes_[q.id].next = i;
			return Fragment{i, p.a * q.a, p.sum + p.a * q.sum};
		};
		for (int i = 0; i < n_; ++i) if (tree.is_head(i)) {
			auto top = tree.vertices[i].heavy == -1 ? leaf(i) : tree.fold(i, leaf, merge);
			int p = tree.vertices[i].parent;
			parent_[top.id] = -1;
			nodes_[top.id].next = p;
			if (p == -1) total_ = top.sum;
			else nodes_[p].sum += top.sum;
		}
		assert(pos == tree.clusters);
		while (pos) {
			auto& x = nodes_[--pos];
			if (x.next < -1) x.next = nodes_[~x.next].next;
		}
	}
	void add(int i, T diff) {
		while (i >= 0) {
			auto& x = nodes_[i];
			x.sum += diff;
			diff = x.a * diff;
			i = x.next;
		}
		total_ += diff;
	}

  public:
	TreePathAffineSum() = default;
	TreePathAffineSum(std::span<const T> values, std::span<const Edge> edges) { build(values, edges); }
	int size() const { return n_; }
	bool empty() const { return !n_; }
	void set_vertex(int v, T value) {
		assert(0 <= v && v < size());
		int i = index_[v];
		add(i, value - std::exchange(nodes_[i].right, value));
	}
	void set_edge(int e, T a, T b) {
		assert(0 <= e && e < int(edges_.size()));
		auto& edge = edges_[e];
		int i = edge.leaf;
		auto& x = nodes_[i];
		T diff = (a - x.a) * x.sum + (b - edge.b) * edge.size;
		x.a = a;
		edge.b = b;
		for (;;) {
			int p = parent_[i];
			if (p == -1) break;
			bool right = p < 0;
			i = p & std::numeric_limits<int>::max();
			auto& y = nodes_[i];
			T other = right ? y.a : y.right;
			T change = right ? diff : a - y.a;
			T scale = right ? other : y.sum;
			T rest = right ? T(0) : diff;
			y.sum += right ? diff : T(0);
			y.right = right ? a : y.right;
			y.a = right ? y.a : a;
			diff = change * scale + rest;
			a *= other;
		}
		add(nodes_[i].next, diff);
	}
	T all_prod() const { return total_; }
	void prefetch_vertex(int v, int levels = 1) const {
		assert(0 <= v && v < size() && levels >= 0);
#if defined(__GNUC__) || defined(__clang__)
		if (!levels) {
			__builtin_prefetch(&index_[v]);
			return;
		}
		v = index_[v];
		for (int i = 0; v >= 0 && i < levels; ++i) {
			__builtin_prefetch(&nodes_[v]);
			if (i + 1 < levels) v = nodes_[v].next;
		}
#else
		(void)v, (void)levels;
#endif
	}
	void prefetch_edge(int e, int levels = 1) const {
		assert(0 <= e && e < int(edges_.size()) && levels >= 0);
#if defined(__GNUC__) || defined(__clang__)
		if (!levels) {
			__builtin_prefetch(&edges_[e]);
			return;
		}
		int v = edges_[e].leaf;
		for (int i = 0; i < levels && v >= 0; ++i) {
			__builtin_prefetch(&nodes_[v]);
			__builtin_prefetch(&parent_[v]);
			if (i + 1 == levels) break;
			int p = parent_[v];
			v = p == -1 ? nodes_[v].next : (p & std::numeric_limits<int>::max());
		}
#else
		(void)e, (void)levels;
#endif
	}
};

#endif
