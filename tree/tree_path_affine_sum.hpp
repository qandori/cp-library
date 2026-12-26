#ifndef TREE_PATH_AFFINE_SUM_HPP
#define TREE_PATH_AFFINE_SUM_HPP

#include "../components/weighted_heavy_paths.hpp"
#include "../components/aligned_allocator.hpp"
#include <algorithm>
#include <limits>
#include <span>
#include <utility>
#include <vector>

template<class T> class TreePathAffineSum {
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

#endif
