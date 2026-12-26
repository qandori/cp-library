#line 1 "test/tree_path_affine_sum_fixed_root.test.cpp"
#define PROBLEM "https://judge.yosupo.jp/problem/point_set_tree_path_composite_sum_fixed_root"
#line 1 "test/fixtures/tree_path_affine_sum_verify.hpp"



#line 1 "tree/tree_path_affine_sum.hpp"



#line 1 "components/weighted_heavy_paths.hpp"



#line 1 "components/assert.hpp"



#include <cassert>
#ifndef assert
// oj-bundle may omit a repeated <cassert>.
#include <assert.h>
#endif


#line 5 "components/weighted_heavy_paths.hpp"
#include <algorithm>
#include <array>
#include <bit>
#include <limits>
#include <span>
#include <type_traits>
#include <utility>
#include <vector>

namespace weighted_heavy_paths_detail {
template<bool ordered> struct HeavyPaths {
	struct Links { int parent = 0, edge = 0, degree = 0, size = 1; };
	struct Indexed : Links { int heavy = -1; };
	struct Ordered { int parent = 0, edge = 0, size = 1, heavy = -1; };
	using Vertex = std::conditional_t<ordered, Ordered, Indexed>;
	std::vector<Vertex> vertices;
	std::vector<int> order;
	int clusters;

	template<class Edge>
	HeavyPaths(int n, std::span<const Edge> edges) : clusters(n) {
		assert(0 <= n && n <= std::numeric_limits<int>::max() / 2);
		assert(int(edges.size()) == std::max(0, n - 1));
		if (!n) return;
		vertices.resize(n), order.resize(n);
		std::vector<Links> temp(ordered ? n : 0);
		auto& work = [&]() -> auto& {
			if constexpr (ordered) return temp;
			else return vertices;
		}();
		for (int i = 0; i < n - 1; ++i) {
#if defined(__GNUC__) || defined(__clang__)
			if (ordered && i + 10 < n - 1) {
				__builtin_prefetch(&work[edges[i + 10].u], 1);
				__builtin_prefetch(&work[edges[i + 10].v], 1);
			}
#endif
			int u = edges[i].u, v = edges[i].v;
			assert(0 <= u && u < n && 0 <= v && v < n && u != v);
			auto& x = work[u];
			auto& y = work[v];
			x.parent ^= v, y.parent ^= u;
			x.edge ^= i, y.edge ^= i;
			++x.degree, ++y.degree;
		}
		int end = 0;
		for (int v = 1; v < n; ++v) if (work[v].degree == 1) order[end++] = v;
		for (int i = 0; i < n - 1; ++i) {
			assert(i < end);
#if defined(__GNUC__) || defined(__clang__)
			if (ordered && i + 8 < end) __builtin_prefetch(&work[order[i + 8]], 1);
#endif
			int v = order[i];
			auto& x = work[v];
			auto& p = work[x.parent];
			p.parent ^= v, p.edge ^= x.edge;
			p.size += x.size;
			if constexpr (ordered) {
				order[end] = x.parent;
				end += (--p.degree == 1) & (x.parent != 0);
				vertices[i] = {x.parent, x.edge, x.size, -1};
				x.degree = i;
			} else {
				if (p.heavy == -1 || vertices[p.heavy].size < x.size) p.heavy = v;
				if (--p.degree == 1 && x.parent != 0) order[end++] = x.parent;
			}
		}
		order[end] = 0;
		if constexpr (ordered) {
			work[0].degree = n - 1;
			vertices[n - 1] = {-1, -1, n, -1};
			for (int i = 0; i < n - 1; ++i) {
				auto& x = vertices[i];
				x.parent = work[x.parent].degree;
				auto& p = vertices[x.parent];
				if (x.size * 2 > p.size) {
					p.heavy = i;
					++clusters;
				}
			}
		} else {
			vertices[0].parent = vertices[0].edge = -1;
			for (auto& x : vertices) {
				if (x.heavy != -1 && vertices[x.heavy].size * 2 <= x.size) x.heavy = -1;
				clusters += x.heavy != -1;
			}
		}
	}
	bool is_head(int v) const {
		int p = vertices[v].parent;
		return p == -1 || vertices[p].heavy != v;
	}
	template<class Leaf, class Join>
	auto fold(int head, Leaf leaf, Join join) const {
		using Value = decltype(leaf(head));
		struct Item { Value value; int level; };
		std::array<Item, std::numeric_limits<unsigned>::digits + 1> stack;
		stack[0] = {leaf(head), 0};
		int s = 1;
		auto merge = [&] {
			--s;
			stack[s - 1].value = join(stack[s - 1].value, stack[s].value);
		};
		auto center = [&](int v) {
			const auto& x = vertices[v];
			return unsigned(x.size + (x.heavy == -1 ? 0 : vertices[x.heavy].size));
		};
		unsigned last = center(head);
		for (int v = vertices[head].heavy; v != -1; v = vertices[v].heavy) {
			unsigned position = center(v);
			int level = std::bit_width(last ^ position);
			while (s > 1 && stack[s - 1].level < level) merge();
			stack[s++] = {leaf(v), level};
			last = position;
		}
		while (s > 1) merge();
		return stack[0].value;
	}
};
using Layout = HeavyPaths<false>;
using OrderedLayout = HeavyPaths<true>;
}


#line 1 "components/aligned_allocator.hpp"



#include <cstddef>
#line 6 "components/aligned_allocator.hpp"
#include <new>

template<class T, std::size_t Alignment = 64> struct AlignedAllocator {
	static_assert(Alignment >= alignof(T) && !(Alignment & (Alignment - 1)));
	using value_type = T;
	template<class U> struct rebind { using other = AlignedAllocator<U, Alignment>; };
	AlignedAllocator() = default;
	template<class U> AlignedAllocator(const AlignedAllocator<U, Alignment> &) {}
	T *allocate(std::size_t n) {
		if (n > std::numeric_limits<std::size_t>::max() / sizeof(T)) throw std::bad_array_new_length();
		return static_cast<T *>(::operator new(n * sizeof(T), std::align_val_t(Alignment)));
	}
	void deallocate(T *p, std::size_t) { ::operator delete(p, std::align_val_t(Alignment)); }
	template<class U> bool operator==(const AlignedAllocator<U, Alignment> &) const { return true; }
};


#line 11 "tree/tree_path_affine_sum.hpp"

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


#line 1 "math/mint.hpp"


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


#line 1 "components/fast_io_queries.hpp"



#line 1 "components/fast_io_residue_input.hpp"


#line 1 "components/fast_io_bulk.hpp"



#line 5 "components/fast_io_bulk.hpp"

#line 1 "components/fast_io_output.hpp"



#line 1 "components/fast_io.hpp"



#line 8 "components/fast_io.hpp"
#include <charconv>
#line 10 "components/fast_io.hpp"
#include <cstdint>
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

#line 10 "test/fixtures/tree_path_affine_sum_verify.hpp"

template<bool fixed_root>
int verify_tree_path_affine_sum() {
	FastInput input;
	FastOutput output;
	int n = 0, q = 0;
	input.read(n), input.read(q);
	using Tree = TreePathAffineSum<mint, fixed_root>;
	std::vector<mint> values;
	std::vector<typename Tree::Edge> edges;
	values.reserve(n), edges.reserve(n - 1);
	read_unsigned_records<1>(input, n, [&](unsigned x) { values.push_back(mint::raw(x)); });
	read_unsigned_records<4>(input, n - 1, [&](unsigned u, unsigned v, unsigned a, unsigned b) {
		edges.push_back({int(u), int(v), mint::raw(a), mint::raw(b)});
	});
	Tree tree(values, edges);
	struct Query { unsigned type, i, x, y, root; };
	std::array<Query, 2048> queries;
	constexpr unsigned fields = fixed_root ? 3 : 4;
	while (q) {
		int count = std::min(int(queries.size()), q), pos = 0;
		read_unsigned_queries<fields, fields + 1>(input, count, [](unsigned type) { return fields + type; },
			[&](const unsigned* x) {
				queries[pos++] = {x[0], x[1], x[2], x[0] ? x[3] : 0, fixed_root ? 0 : x[3 + x[0]]};
			});
		for (int k = 0; k < count; ++k) {
			auto prefetch = [&](int i, int levels) {
				if (i >= count) return;
				const auto& g = queries[i];
				if (g.type) tree.prefetch_edge(g.i, levels);
				else tree.prefetch_vertex(g.i, levels);
				if constexpr (!fixed_root) tree.prefetch_vertex(g.root, levels);
			};
			prefetch(k + 12, 0);
			prefetch(k + 8, 1);
			prefetch(k + 4, 2);
			prefetch(k + 2, 4);
			const auto& g = queries[k];
			if (g.type) tree.set_edge(g.i, mint::raw(g.x), mint::raw(g.y));
			else tree.set_vertex(g.i, mint::raw(g.x));
			if constexpr (fixed_root) output.println(tree.all_prod().val());
			else output.println(tree.sum_from(g.root).val());
		}
		q -= count;
	}
	return 0;
}


#line 3 "test/tree_path_affine_sum_fixed_root.test.cpp"

int main() { return verify_tree_path_affine_sum<true>(); }
