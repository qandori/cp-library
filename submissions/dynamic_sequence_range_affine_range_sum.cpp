#line 1 "test/lazy_reversible_treap_affine.test.cpp"
#define PROBLEM "https://judge.yosupo.jp/problem/dynamic_sequence_range_affine_range_sum"
#line 1 "data_structure/affine_sum_treap.hpp"



#line 1 "components/block_treap.hpp"



#line 1 "components/assert.hpp"



#include <cassert>
#ifndef assert
// oj-bundle may omit a repeated <cassert>.
#include <assert.h>
#endif


#line 1 "components/splitmix64.hpp"



#include <cstdint>

inline std::uint64_t splitmix64(std::uint64_t x) {
	x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
	x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
	return x ^ (x >> 31);
}
class SplitMix64 {
	std::uint64_t state;

  public:
	explicit SplitMix64(std::uint64_t seed = 0) : state(seed) {}
	std::uint64_t operator()() { return splitmix64(state += 0x9e3779b97f4a7c15ULL); }
};


#line 6 "components/block_treap.hpp"
#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#line 11 "components/block_treap.hpp"
#include <type_traits>
#include <utility>
#include <vector>

#if defined(__GNUC__) && !defined(__clang__) && (defined(__x86_64__) || defined(__i386__))
#pragma GCC push_options
#pragma GCC optimize("O3")
#endif

namespace reversible_treap_detail {

struct EmptyPool {
	void reserve(std::size_t) {}
	void clear() {}
	std::size_t bytes() const { return 0; }
};

template<class S, auto op, auto e, class F, auto mapping, bool ordered = false>
struct Block {
	using Pool = EmptyPool;
	static constexpr int capacity = ordered ? 256 : 96;
	std::array<S, capacity + capacity / 4> values{};
	int n = 0;
	S sum = e();
	std::size_t bytes() const { return 0; }
	int size() const { return n; }
	S all_prod() const { return sum; }
	S prod(Pool &, int l, int r) const {
		S result = e();
		for (int i = l; i < r; ++i) result = op(result, values[i]);
		return result;
	}
	void build(Pool &pool, const S *p, int count) {
		n = count;
		std::copy_n(p, n, values.begin());
		sum = prod(pool, 0, n);
	}
	void split(Pool &pool, int p, Block &other) {
		other.build(pool, values.data() + p, n - p);
		n = p;
		sum = prod(pool, 0, n);
	}
	void append(Pool &, Block &other) {
		std::copy_n(other.values.begin(), other.n, values.begin() + n);
		n += other.n;
		sum = op(sum, other.sum);
	}
	void insert(Pool &pool, int p, S x) {
		std::move_backward(values.begin() + p, values.begin() + n, values.begin() + n + 1);
		values[p] = x;
		++n;
		if constexpr (ordered) sum = prod(pool, 0, n);
		else sum = op(sum, x);
	}
	S erase(Pool &pool, int p) {
		S x = values[p];
		std::move(values.begin() + p + 1, values.begin() + n, values.begin() + p);
		--n;
		sum = prod(pool, 0, n);
		return x;
	}
	void set(Pool &pool, int p, S x) {
		values[p] = x;
		sum = prod(pool, 0, n);
	}
	void apply(Pool &, int l, int r, const F &f) {
		S result = e();
		for (int i = 0; i < l; ++i) result = op(result, values[i]);
		for (int i = l; i < r; ++i) {
			values[i] = mapping(f, values[i], 1);
			result = op(result, values[i]);
		}
		for (int i = r; i < n; ++i) result = op(result, values[i]);
		sum = result;
	}
	void reverse(Pool &pool, int l, int r) {
		std::reverse(values.begin() + l, values.begin() + r);
		if constexpr (ordered) sum = prod(pool, 0, n);
	}
	S backward() const {
		S a = e(), b = e(), c = e(), d = e();
		int h = n / 4;
		for (int i = h - 1; i >= 0; --i) {
			a = op(a, values[3 * h + i]);
			b = op(b, values[2 * h + i]);
			c = op(c, values[h + i]);
			d = op(d, values[i]);
		}
		S x = e();
		for (int i = n - 1; i >= 4 * h; --i) x = op(x, values[i]);
		return op(x, op(op(a, b), op(c, d)));
	}
	void collect(Pool &, std::vector<S> &out) const { out.insert(out.end(), values.begin(), values.begin() + n); }
};

template<class S, auto op, auto e, class F, auto mapping, auto composition, auto id, class Leaf, bool ordered = false>
class BlockTreap {
	static constexpr int capacity = Leaf::capacity;
	static constexpr int minimum = capacity / 4;
	struct Empty {};
	struct Item { S value, product; };
	struct Side {
		std::array<Item, capacity + 1> data{};
		int n = 0;
		Side() { data[0].product = e(); }
		bool empty() const { return !n; }
		int size() const { return n; }
		void clear() { n = 0; }
		Item &operator[](int i) { return data[i + 1]; }
		Item &back() { return data[n]; }
		const Item &back() const { return data[n]; }
		void push_back(Item item) { data[++n] = item; }
		void pop_back() { --n; }
		void resize(int size) { n = size; }
	};
	using Buffers = std::array<Side, 2>;
	[[no_unique_address]] std::conditional_t<ordered, Buffers, Empty> sides;
	bool buffered = ordered;
	struct Node {
		int left = 0, right = 0;
		std::uint32_t count : 31 = 0;
		std::uint32_t pending : 1 = 0;
		std::uint32_t priority = 0;
		S sum = e();
		[[no_unique_address]] std::conditional_t<ordered, S, Empty> back{};
		F lazy = id();
	};
	std::vector<Node> nodes{Node{}};
	std::vector<Leaf> leaves;
	[[no_unique_address]] typename Leaf::Pool pool;
	SplitMix64 rng;
	int root = 0, free_branch = 0, free_leaf = 0;
	std::size_t extra = 0;
	static int index(int x) { return x < 0 ? -x : x; }
	int count(int x) const { return nodes[index(x)].count; }
	S sum(int x) const {
		if constexpr (ordered) if (x < 0) return nodes[-x].back;
		return nodes[index(x)].sum;
	}
	Leaf &leaf(int i) { return leaves[nodes[i].right]; }
	int branch() {
		int i = free_branch;
		if (i) free_branch = nodes[i].left;
		else { i = int(nodes.size()); nodes.emplace_back(); }
		nodes[i].priority = std::uint32_t(rng()) | 1;
		return i;
	}
	int make() {
		int i = free_leaf;
		if (i) {
			free_leaf = nodes[i].left;
			nodes[i].left = 0;
		} else {
			i = int(nodes.size());
			nodes.emplace_back();
			nodes[i].right = int(leaves.size());
			leaves.emplace_back();
		}
		return i;
	}
	void release(int i) {
		nodes[i].left = free_leaf;
		free_leaf = i;
	}
	void refresh(int i) {
		auto &v = nodes[i];
		v.count = leaf(i).size();
		v.sum = leaf(i).all_prod();
		if constexpr (ordered) v.back = leaf(i).backward();
		v.pending = 0;
	}
	void pull(int i, int a, int b) {
		auto &v = nodes[i];
		v.left = a;
		v.right = b;
		v.count = count(a) + count(b);
		v.sum = op(sum(a), sum(b));
		if constexpr (ordered) v.back = op(sum(-b), sum(-a));
		v.pending = 0;
	}
	void act(int x, const F &f) {
		auto &v = nodes[index(x)];
		v.sum = mapping(f, v.sum, v.count);
		if constexpr (ordered) v.back = mapping(f, v.back, v.count);
		v.lazy = v.pending ? composition(f, v.lazy) : f;
		v.pending = 1;
	}
	std::pair<int, int> children(int x) {
		auto &v = nodes[index(x)];
		int a = v.left, b = v.right;
		if (v.pending) {
			act(a, v.lazy);
			act(b, v.lazy);
			v.pending = 0;
		}
		return x < 0 ? std::pair{-b, -a} : std::pair{a, b};
	}
	void push(int i) {
		auto &v = nodes[i];
		if (v.pending) {
			extra -= leaf(i).bytes();
			leaf(i).apply(pool, 0, v.count, v.lazy);
			extra += leaf(i).bytes();
			v.pending = 0;
		}
	}
	void reverse_leaf(int i, int l, int r) {
		extra -= leaf(i).bytes();
		leaf(i).reverse(pool, l, r);
		if constexpr (ordered) refresh(i);
		extra += leaf(i).bytes();
	}
	int expose(int x) {
		int i = index(x);
		push(i);
		if (x < 0) reverse_leaf(i, 0, count(i));
		return i;
	}
	int merge(int a, int b, int i) {
		auto p = nodes[i].priority, pa = nodes[index(a)].priority, pb = nodes[index(b)].priority;
		if (p >= pa && p >= pb) {
			pull(i, a, b);
			return i;
		}
		if (pa > pb) {
			auto [l, r] = children(a);
			pull(index(a), l, merge(r, b, i));
			return index(a);
		}
		auto [l, r] = children(b);
		pull(index(b), merge(a, l, i), r);
		return index(b);
	}
	int join(int a, int b) {
		if (!a || !b) return a ? a : b;
		return merge(a, b, branch());
	}
	struct Cut { int left, middle, right, offset; };
	Cut cut(int x, int p) {
		int i = index(x);
		if (!nodes[i].left) return {0, expose(x), 0, p};
		auto [a, b] = children(x);
		int n = count(a);
		if (p < n) {
			auto c = cut(a, p);
			if (c.right) {
				pull(i, c.right, b);
				c.right = i;
			} else {
				nodes[i].left = free_branch;
				free_branch = i;
				c.right = b;
			}
			return c;
		}
		auto c = cut(b, p - n);
		if (c.left) {
			pull(i, a, c.left);
			c.left = i;
		} else {
			nodes[i].left = free_branch;
			free_branch = i;
			c.left = a;
		}
		return c;
	}
	void divide(int i, int p, int j) {
		extra -= leaf(i).bytes() + leaf(j).bytes();
		leaf(i).split(pool, p, leaf(j));
		extra += leaf(i).bytes() + leaf(j).bytes();
		refresh(i);
		refresh(j);
	}
	int combine(int a, int b) {
		if (!a || !b || (count(a) >= minimum && count(b) >= minimum)) return join(a, b);
		auto x = cut(a, count(a) - 1), y = cut(b, 0);
		int l = x.middle, r = y.middle;
		extra -= leaf(l).bytes() + leaf(r).bytes();
		leaf(l).append(pool, leaf(r));
		extra += leaf(l).bytes() + leaf(r).bytes();
		int n = leaf(l).size();
		if (n > capacity) {
			divide(l, n / 2, r);
			return join(join(x.left, l), join(r, y.right));
		}
		refresh(l);
		release(r);
		return join(join(x.left, l), y.right);
	}
	std::pair<int, int> split(int x, int p) {
		if (!p) return {0, x};
		if (p == count(x)) return {x, 0};
		auto [a, i, b, k] = cut(x, p);
		if (!k) return {a, join(i, b)};
		int j = make();
		divide(i, k, j);
		return {combine(a, i), combine(j, b)};
	}
	template<bool insert>
	int edit(int x, int p, S &value) {
		int i = index(x);
		if (!nodes[i].left) {
			expose(x);
			extra -= leaf(i).bytes();
			if constexpr (insert) leaf(i).insert(pool, p, value);
			else value = leaf(i).erase(pool, p);
			extra += leaf(i).bytes();
			refresh(i);
			int n = count(i);
			if (!n) { release(i); return 0; }
			if (n <= capacity) return i;
			int j = make();
			divide(i, n / 2, j);
			return join(i, j);
		}
		auto [a, b] = children(x);
		int n = count(a);
		if (p < n) a = edit<insert>(a, p, value);
		else b = edit<insert>(b, p - n, value);
		if constexpr (!insert) {
			if (count(a) < minimum || count(b) < minimum) {
				nodes[i].left = free_branch;
				free_branch = i;
				return combine(a, b);
			}
		}
		return merge(a, b, i);
	}
	S fold(int x, int l, int r) {
		for (;;) {
			int i = index(x), n = count(i);
			if (!l && r == n) return sum(x);
			if (!nodes[i].left) {
				push(i);
				if (x > 0) return leaf(i).prod(pool, l, r);
				if constexpr (ordered) {
					S result = e();
					for (int k = n - l; k > n - r; --k) result = op(result, leaf(i).values[k - 1]);
					return result;
				} else return leaf(i).prod(pool, n - r, n - l);
			}
			auto [a, b] = children(x);
			int m = count(a);
			if (r <= m) { x = a; continue; }
			if (m <= l) { x = b; l -= m; r -= m; continue; }
			return op(fold(a, l, m), fold(b, 0, r - m));
		}
	}
	template<bool assign, class T>
	void update(int x, int l, int r, const T &f) {
		int i = index(x), n = count(i);
		if constexpr (!assign) {
			if (!l && r == n) { act(x, f); return; }
		}
		if (!nodes[i].left) {
			push(i);
			if (x < 0) { std::swap(l, r); l = n - l; r = n - r; }
			extra -= leaf(i).bytes();
			if constexpr (assign) leaf(i).set(pool, l, f);
			else leaf(i).apply(pool, l, r, f);
			extra += leaf(i).bytes();
			refresh(i);
			return;
		}
		auto [a, b] = children(x);
		int m = count(a);
		if (l < m) update<assign>(a, l, std::min(m, r), f);
		if (m < r) update<assign>(b, std::max(0, l - m), r - m, f);
		if constexpr (ordered) {
			if (x < 0) { std::swap(a, b); a = -a; b = -b; }
			nodes[i].back = op(sum(-b), sum(-a));
		}
		nodes[i].sum = op(sum(a), sum(b));
	}
	int flip(int x, int l, int r) {
		int i = index(x), n = count(i);
		if (!l && r == n) return -x;
		if (!nodes[i].left) {
			if (x < 0) { std::swap(l, r); l = n - l; r = n - r; }
			if constexpr (ordered) push(i);
			reverse_leaf(i, l, r);
			return x;
		}
		auto [a, b] = split(x, l);
		auto [c, d] = split(b, r - l);
		return combine(combine(a, -c), d);
	}
	void collect(int x, std::vector<S> &out) {
		if (!nodes[index(x)].left) {
			int i = expose(x);
			extra -= leaf(i).bytes();
			leaf(i).collect(pool, out);
			extra += leaf(i).bytes();
			if (x < 0) reverse_leaf(i, 0, count(i));
			return;
		}
		auto [a, b] = children(x);
		collect(a, out);
		collect(b, out);
	}
	static Item make_item(bool right, S value, S product) {
		if constexpr (std::has_unique_object_representations_v<S> && sizeof(S) == sizeof(std::uint64_t)) {
			auto x = std::bit_cast<std::uint64_t>(value);
			auto y = std::bit_cast<std::uint64_t>(product);
			return {value, op(std::bit_cast<S>(right ? y : x), std::bit_cast<S>(right ? x : y))};
		}
		return {value, op(right ? product : value, right ? value : product)};
	}
	[[gnu::always_inline]] void buffer_push(bool right, S value) {
		auto &v = sides[right];
		v.push_back(make_item(right, value, v.back().product));
	}
	[[gnu::noinline]] void drain(bool right) {
		auto &v = sides[right];
		if (v.empty()) return;
		int x = make();
		auto &b = leaf(x);
		b.n = int(v.size());
		b.sum = v.back().product;
		for (int j = 0; j < b.n; ++j) b.values[right ? j : b.n - 1 - j] = v[j].value;
		v.clear();
		refresh(x);
		root = right ? combine(root, x) : combine(x, root);
	}
	[[gnu::noinline]] void refill(bool right) {
		if (root) {
			auto [a, x, b, p] = cut(root, right ? count(root) - 1 : 0);
			root = right ? a : b;
			auto &v = leaf(x);
			for (int j = 0; j < v.n; ++j) buffer_push(right, v.values[right ? j : v.n - 1 - j]);
			release(x);
		} else {
			auto &src = sides[!right];
			int n = int(src.size()), h = (n + 1) / 2;
			for (int j = h - 1; j >= 0; --j) buffer_push(right, src[j].value);
			for (int j = h; j < n; ++j)
				src[j - h] = make_item(!right, src[j].value, j == h ? e() : src[j - h - 1].product);
			src.resize(n - h);
		}
	}
	void materialize() {
		if constexpr (ordered) if (buffered) {
			drain(false);
			drain(true);
			buffered = false;
		}
	}
	void insert_inner(int p, S value) {
		if (!root) root = make();
		root = edit<true>(root, p, value);
	}
	S erase_inner(int p) {
		S value = e();
		root = edit<false>(root, p, value);
		return value;
	}
	void bounds(int l, int r) const { assert(0 <= l && l <= r && r <= size()); (void)l; (void)r; }

public:
	enum class End { front, back };
	[[gnu::always_inline]] void push(End where, S value) {
		assert(size() < (1 << 30) - 1);
		bool right = where == End::back;
		if constexpr (!ordered) return insert_inner(right ? size() : 0, value);
		else {
			if (!buffered) [[unlikely]] return insert_inner(right ? size() : 0, value);
			if (sides[right].size() == capacity) [[unlikely]] drain(right);
			buffer_push(right, value);
		}
	}
	[[gnu::always_inline]] S pop(End where) {
		assert(!empty());
		bool right = where == End::back;
		if constexpr (ordered) if (buffered) {
			auto &v = sides[right];
			if (v.empty()) [[unlikely]] refill(right);
			S value = v.back().value;
			v.pop_back();
			return value;
		}
		return erase_inner(right ? size() - 1 : 0);
	}
	using value_type = S;
	using action_type = F;
	explicit BlockTreap(std::uint64_t seed = 0) : rng(seed) {}
	explicit BlockTreap(const std::vector<S> &values, std::uint64_t seed = 0) : BlockTreap(seed) { assign(values); }
	BlockTreap(const BlockTreap &other) : sides(other.sides), buffered(other.buffered), nodes(other.nodes), leaves(other.leaves), pool(other.pool),
		rng(other.rng), root(other.root), free_branch(other.free_branch), free_leaf(other.free_leaf) {
		for (const auto &v : leaves) extra += v.bytes();
	}
	BlockTreap &operator=(const BlockTreap &other) {
		if (this != &other) { BlockTreap copy(other); swap(copy); }
		return *this;
	}
	BlockTreap(BlockTreap &&other) : BlockTreap() { swap(other); }
	BlockTreap &operator=(BlockTreap &&other) {
		if (this != &other) { BlockTreap moved(std::move(other)); swap(moved); }
		return *this;
	}
	void swap(BlockTreap &other) noexcept {
		if constexpr (ordered) sides.swap(other.sides);
		std::swap(buffered, other.buffered);
		nodes.swap(other.nodes);
		leaves.swap(other.leaves);
		std::swap(pool, other.pool);
		std::swap(rng, other.rng);
		std::swap(root, other.root);
		std::swap(free_branch, other.free_branch);
		std::swap(free_leaf, other.free_leaf);
		std::swap(extra, other.extra);
	}
	int size() const {
		if constexpr (ordered) return int(sides[0].size() + sides[1].size()) + count(root);
		else return count(root);
	}
	bool empty() const { return !size(); }
	void reserve(std::size_t n) {
		assert(n < (std::size_t(1) << 30));
		std::size_t blocks = n / minimum + 2;
		nodes.reserve(2 * blocks + 1);
		leaves.reserve(blocks);
		pool.reserve(n);
	}
	std::size_t memory_usage() const {
		return nodes.capacity() * sizeof(Node) + leaves.capacity() * sizeof(Leaf) + pool.bytes() + extra;
	}
	void clear() {
		if constexpr (ordered) { sides[0].clear(); sides[1].clear(); buffered = true; }
		nodes.erase(nodes.begin() + 1, nodes.end());
		leaves.clear();
		pool.clear();
		root = free_branch = free_leaf = 0;
		extra = 0;
	}
	void assign(const std::vector<S> &values) {
		clear();
		int n = int(values.size());
		if (!n) return;
		buffered = false;
		reserve(values.size());
		std::vector<int> path;
		int blocks = (n - 1) / (capacity * 3 / 4) + 1;
		auto finish = [&](int i) {
			pull(i, nodes[i].left, root);
			root = i;
		};
		for (int h = 0, l = 0; h < blocks; ++h) {
			int r = int(std::int64_t(n) * (h + 1) / blocks);
			int x = make();
			leaf(x).build(pool, values.data() + l, r - l);
			extra += leaf(x).bytes();
			refresh(x);
			if (root) {
				int i = branch();
				while (!path.empty() && nodes[path.back()].priority <= nodes[i].priority) {
					finish(path.back());
					path.pop_back();
				}
				nodes[i].left = root;
				path.push_back(i);
			}
			root = x;
			l = r;
		}
		while (!path.empty()) { finish(path.back()); path.pop_back(); }
	}
	void insert(int p, S value) {
		bounds(p, p);
		assert(size() < (1 << 30) - 1);
		if constexpr (ordered) if (buffered) {
			if (!p || p == size()) return push(p ? End::back : End::front, value);
			materialize();
		}
		insert_inner(p, value);
	}
	S erase(int p) {
		bounds(p, p + 1);
		if constexpr (ordered) if (buffered) {
			if (!p || p + 1 == size()) return pop(p ? End::back : End::front);
			materialize();
		}
		return erase_inner(p);
	}
	S get(int p) { return prod(p, p + 1); }
	void set(int p, S value) { bounds(p, p + 1); materialize(); update<true>(root, p, p + 1, value); }
	S prod(int l, int r) { bounds(l, r); materialize(); return l == r ? e() : fold(root, l, r); }
	template<class X>
	[[gnu::always_inline]] X eval(X x) const requires std::is_invocable_r_v<X, const S &, X &> {
		if constexpr (ordered) if (buffered) {
			x = sides[0].back().product(x);
			if (root) x = sum(root)(x);
			return sides[1].back().product(x);
		}
		return sum(root)(x);
	}
	[[gnu::always_inline]] S all_prod() const {
		S result = sum(root);
		if constexpr (ordered) {
			if (buffered) {
				result = sides[0].back().product;
				if (root) result = op(result, sum(root));
				result = op(result, sides[1].back().product);
			}
		}
		return result;
	}
	void apply(int p, const F &f) { apply(p, p + 1, f); }
	void apply(int l, int r, const F &f) { bounds(l, r); materialize(); if (l != r) update<false>(root, l, r, f); }
	void reverse(int l, int r) { bounds(l, r); materialize(); if (r - l > 1) root = flip(root, l, r); }
	void rotate(int l, int m, int r) {
		bounds(l, m); bounds(m, r);
		if (l == m || m == r) return;
		reverse(l, m);
		reverse(m, r);
		reverse(l, r);
	}
	void move(int l, int r, int p) {
		bounds(l, r);
		assert(0 <= p && p <= size() - (r - l));
		if (p < l) rotate(p, l, r);
		else if (l < p) rotate(l, r, p + r - l);
	}
	std::vector<S> to_vector() {
		materialize();
		std::vector<S> out;
		out.reserve(size());
		if (root) collect(root, out);
		return out;
	}
};
}

template <class S, auto op, auto e, class F, auto mapping, auto composition, auto id, bool commutative = false>
class LazyReversibleTreap;

namespace reversible_treap_detail {
template<class S, auto op, auto e, class F, auto mapping, auto composition, auto id>
struct Storage {
	using Leaf = Block<S, op, e, F, mapping>;
	static constexpr bool packed = !std::is_same_v<S, bool> && std::is_trivially_copyable_v<S>
		&& std::is_default_constructible_v<S> && sizeof(S) <= 8;
};
template<class S, auto op, auto e, class F, auto mapping, auto composition, auto id, bool commutative>
using Packed = BlockTreap<S, op, e, F, mapping, composition, id,
	std::conditional_t<commutative, typename Storage<S, op, e, F, mapping, composition, id>::Leaf,
		Block<S, op, e, F, mapping, true>>, !commutative>;
}

template<class S, auto op, auto e, class F, auto mapping, auto composition, auto id, bool commutative>
	requires reversible_treap_detail::Storage<S, op, e, F, mapping, composition, id>::packed
class LazyReversibleTreap<S, op, e, F, mapping, composition, id, commutative>
	: public reversible_treap_detail::Packed<S, op, e, F, mapping, composition, id, commutative> {
	using Base = reversible_treap_detail::Packed<S, op, e, F, mapping, composition, id, commutative>;
public:
	using Base::Base;
	void swap(LazyReversibleTreap &other) noexcept { Base::swap(other); }
};

#if defined(__GNUC__) && !defined(__clang__) && (defined(__x86_64__) || defined(__i386__))
#pragma GCC pop_options
#endif

#line 1 "components/affine_treap_block.hpp"



#line 1 "components/range_affine.hpp"



#line 5 "components/range_affine.hpp"

namespace range_affine_detail {
template<class Mint>
struct Affine {
	Mint a, b;
	static constexpr unsigned modulus = [] {
		if constexpr (requires { std::integral_constant<unsigned, Mint::mod()>{}; }) return unsigned(Mint::mod());
		else return 0U;
	}();
	static constexpr bool supported = modulus >= 3 && modulus < (1U << 30) && (modulus & 1)
		&& std::is_constructible_v<Mint, unsigned> && requires(Mint value) { unsigned(value.val()); };
	static auto product(const Mint &x, const Mint &y) {
		if constexpr (std::is_unsigned_v<Mint> && sizeof(Mint) < sizeof(unsigned)) return unsigned(x) * y;
		else return x * y;
	}
	static Mint mapping(Affine f, Mint x) { return Mint(product(f.a, x) + f.b); }
	static Affine composition(Affine f, Affine g) { return {Mint(product(f.a, g.a)), Mint(product(f.a, g.b) + f.b)}; }
	static Affine id() { return {Mint(1), Mint(0)}; }
};
}


#line 1 "components/range_affine_sum_simd.hpp"



#line 12 "components/range_affine_sum_simd.hpp"
#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
#include <immintrin.h>
#endif

namespace range_affine_sum_detail {
inline bool simd_available() {
#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
	return __builtin_cpu_supports("avx2");
#else
	return false;
#endif
}

template<unsigned Mod>
class SimdTree {
	static_assert(Mod >= 3 && Mod < (1U << 30) && (Mod & 1));
	static constexpr unsigned clean = 1U << 31;
	static constexpr unsigned inverse = [] {
		unsigned x = Mod;
		for (int i = 0; i < 5; ++i) x *= 2 - Mod * x;
		return 0U - x;
	}();
	static constexpr unsigned one = (std::uint64_t(1) << 32) % Mod;
	static constexpr unsigned square = std::uint64_t(one) * one % Mod;
	struct alignas(64) Leaf { std::array<unsigned, 16> sums{}; };
	struct alignas(64) Branch {
		std::array<unsigned, 16> sums{}, multiplier{}, translation{};
		Branch() { multiplier.fill(clean | one); }
	};
	std::vector<Leaf> leaves;
	std::vector<Branch> branches;
	std::array<std::size_t, 9> offsets{};
	unsigned level = 0, total_ = 0;
	static unsigned reduce(std::uint64_t x) {
		return (x + std::uint64_t(unsigned(x) * inverse) * Mod) >> 32;
	}
	static unsigned plus(unsigned a, unsigned b) {
		unsigned sum = a + b;
		return sum < 2 * Mod ? sum : sum - 2 * Mod;
	}
	static unsigned minus(unsigned a, unsigned b) {
		return a >= b ? a - b : a + 2 * Mod - b;
	}
	static unsigned mapped(unsigned a, unsigned b, unsigned sum, unsigned length) {
		return plus(reduce(std::uint64_t(a) * sum), reduce(std::uint64_t(b) * length));
	}
#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
public:
	using Vec = __m256i;
	struct Factor { Vec multiplier, inverse_product; };
	[[gnu::target("avx2"), gnu::always_inline]] static inline Factor factor(unsigned a) {
		return {_mm256_set1_epi32(int(a)), _mm256_set1_epi32(int(a * inverse))};
	}
	[[gnu::target("avx2"), gnu::always_inline]] static inline Vec multiply(Vec x, const Factor &a) {
		Vec odd = _mm256_srli_epi64(x, 32), modulus = _mm256_set1_epi32(int(Mod));
		Vec lo = _mm256_mul_epu32(x, a.multiplier), hi = _mm256_mul_epu32(odd, _mm256_srli_epi64(a.multiplier, 32));
		lo = _mm256_add_epi64(lo, _mm256_mul_epu32(_mm256_mul_epu32(x, a.inverse_product), modulus));
		hi = _mm256_add_epi64(hi, _mm256_mul_epu32(_mm256_mul_epu32(odd, _mm256_srli_epi64(a.inverse_product, 32)), modulus));
		return _mm256_blend_epi32(_mm256_srli_epi64(lo, 32), hi, 0xaa);
	}
	[[gnu::target("avx2"), gnu::always_inline]] static inline Vec add(Vec a, Vec b) {
		Vec sum = _mm256_add_epi32(a, b);
		return _mm256_min_epu32(sum, _mm256_sub_epi32(sum, _mm256_set1_epi32(int(2 * Mod))));
	}
private:
	[[gnu::target("avx2"), gnu::always_inline]] static inline Vec selection(int first, int last) {
		Vec index = _mm256_setr_epi32(0, 1, 2, 3, 4, 5, 6, 7);
		return _mm256_and_si256(_mm256_cmpgt_epi32(index, _mm256_set1_epi32(first - 1)),
			_mm256_cmpgt_epi32(_mm256_set1_epi32(last), index));
	}
	[[gnu::target("avx2"), gnu::always_inline]] static inline unsigned horizontal(Vec x) {
		Vec sum = _mm256_add_epi64(_mm256_cvtepu32_epi64(_mm256_castsi256_si128(x)),
			_mm256_cvtepu32_epi64(_mm256_extracti128_si256(x, 1)));
		__m128i half = _mm_add_epi64(_mm256_castsi256_si128(sum), _mm256_extracti128_si256(sum, 1));
		return (std::uint64_t(_mm_cvtsi128_si64(half)) + std::uint64_t(_mm_extract_epi64(half, 1))) % Mod;
	}
	[[gnu::target("avx2"), gnu::always_inline]] static inline unsigned fold(const unsigned *sums, int first, int last) {
		if (last <= 8) return horizontal(_mm256_and_si256(selection(first, last), _mm256_load_si256(reinterpret_cast<const Vec *>(sums))));
		if (first >= 8) return horizontal(_mm256_and_si256(selection(first - 8, last - 8), _mm256_load_si256(reinterpret_cast<const Vec *>(sums + 8))));
		Vec a = _mm256_and_si256(selection(first, last), _mm256_load_si256(reinterpret_cast<const Vec *>(sums)));
		Vec b = _mm256_and_si256(selection(first - 8, last - 8), _mm256_load_si256(reinterpret_cast<const Vec *>(sums + 8)));
		return horizontal(_mm256_add_epi32(a, b));
	}
	template<bool Tags, bool Carried = false>
	[[gnu::target("avx2"), gnu::always_inline]] static inline unsigned transform(unsigned *sums, unsigned *multipliers, unsigned *translations,
		int first, int last, unsigned a, unsigned b, unsigned length, unsigned incoming_a = one, unsigned incoming_b = 0) {
		if constexpr (Carried) {
			b = plus(reduce(std::uint64_t(a) * incoming_b), b);
			a = reduce(std::uint64_t(a) * incoming_a);
		}
		Factor scale = factor(a);
		Vec offset = _mm256_set1_epi32(int(reduce(std::uint64_t(b) * length)));
		Vec translation = _mm256_set1_epi32(int(b)), value_mask = _mm256_set1_epi32(int(clean - 1));
		Factor before = factor(incoming_a);
		Vec old_offset = _mm256_set1_epi32(int(reduce(std::uint64_t(incoming_b) * length)));
		Vec old_translation = _mm256_set1_epi32(int(incoming_b));
		Vec previous = _mm256_setzero_si256();
		for (int i = Carried ? 0 : first & ~7; i < (Carried ? 16 : last); i += 8) {
			Vec mask = selection(first - i, last - i);
			auto *p = reinterpret_cast<Vec *>(sums + i);
			Vec old = _mm256_load_si256(p);
			previous = _mm256_add_epi32(previous, _mm256_and_si256(mask, old));
			Factor selected = scale;
			Vec selected_offset = offset, selected_translation = translation;
			if constexpr (Carried) {
				selected = {_mm256_blendv_epi8(before.multiplier, scale.multiplier, mask),
					_mm256_blendv_epi8(before.inverse_product, scale.inverse_product, mask)};
				selected_offset = _mm256_blendv_epi8(old_offset, offset, mask);
				selected_translation = _mm256_blendv_epi8(old_translation, translation, mask);
			}
			Vec next = add(multiply(old, selected), selected_offset);
			_mm256_store_si256(p, Carried ? next : _mm256_blendv_epi8(old, next, mask));
			if constexpr (Tags) {
				auto *m = reinterpret_cast<Vec *>(multipliers + i), *t = reinterpret_cast<Vec *>(translations + i);
				Vec old_m = _mm256_load_si256(m), old_t = _mm256_load_si256(t);
				Vec next_m = multiply(_mm256_and_si256(old_m, value_mask), selected);
				Vec next_t = add(multiply(old_t, selected), selected_translation);
				_mm256_store_si256(m, Carried ? next_m : _mm256_blendv_epi8(old_m, next_m, mask));
				_mm256_store_si256(t, Carried ? next_t : _mm256_blendv_epi8(old_t, next_t, mask));
			}
		}
		unsigned old = horizontal(previous);
		if constexpr (Carried) return mapped(minus(a, incoming_a), minus(b, incoming_b), old, unsigned(last - first) * length);
		else return minus(mapped(a, b, old, unsigned(last - first) * length), old);
	}
#else
	static unsigned fold(const unsigned *sums, int first, int last) {
		unsigned sum = 0;
		for (int i = first; i < last; ++i) sum = plus(sum, sums[i]);
		return sum;
	}
	template<bool Tags, bool Carried = false>
	static unsigned transform(unsigned *sums, unsigned *multipliers, unsigned *translations,
		int first, int last, unsigned a, unsigned b, unsigned length, unsigned incoming_a = one, unsigned incoming_b = 0) {
		unsigned delta = 0;
		unsigned after_a = reduce(std::uint64_t(a) * incoming_a), after_b = plus(reduce(std::uint64_t(a) * incoming_b), b);
		for (int i = Carried ? 0 : first; i < (Carried ? 16 : last); ++i) {
			unsigned scale = a, shift = b;
			if constexpr (Carried) scale = first <= i && i < last ? after_a : incoming_a, shift = first <= i && i < last ? after_b : incoming_b;
			unsigned next = mapped(scale, shift, sums[i], length);
			if constexpr (Carried) { if (first <= i && i < last) delta = plus(delta, minus(next, mapped(incoming_a, incoming_b, sums[i], length))); }
			else delta = plus(delta, minus(next, sums[i]));
			sums[i] = next;
			if constexpr (Tags) {
				multipliers[i] = reduce(std::uint64_t(scale) * (multipliers[i] & (clean - 1)));
				translations[i] = plus(reduce(std::uint64_t(scale) * translations[i]), shift);
			}
		}
		return delta;
	}
#endif
	template<bool Carried = false>
#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
	[[gnu::target("avx2")]]
#endif
	unsigned apply_slots(unsigned depth, std::size_t block, int first, int last, unsigned a, unsigned b,
		unsigned incoming_a = one, unsigned incoming_b = 0) {
		if (!depth) return transform<false, Carried>(leaves[block].sums.data(), nullptr, nullptr, first, last, a, b, 1, incoming_a, incoming_b);
		auto &node = branches[offsets[depth] + block];
		return transform<true, Carried>(node.sums.data(), node.multiplier.data(), node.translation.data(),
			first, last, a, b, unsigned(1) << (4 * depth), incoming_a, incoming_b);
	}
#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
	[[gnu::target("avx2")]]
#endif
	unsigned update(unsigned depth, std::size_t block, unsigned l, unsigned r, unsigned a, unsigned b,
		unsigned incoming_a = clean | one, unsigned incoming_b = 0) {
		if (!depth) return incoming_a & clean ? apply_slots<>(0, block, int(l), int(r), a, b)
			: apply_slots<true>(0, block, int(l), int(r), a, b, incoming_a, incoming_b);
		unsigned shift = 4 * depth, length = unsigned(1) << shift;
		int first = int(l >> shift), last = int(r >> shift);
		auto &node = branches[offsets[depth] + block];
		unsigned delta = 0;
		int full_first = first + bool(l & (length - 1));
		full_first = std::min(full_first, last);
		if (!(incoming_a & clean)) delta = apply_slots<true>(depth, block, full_first, last, a, b, incoming_a, incoming_b);
		else if (full_first < last) delta = apply_slots<>(depth, block, full_first, last, a, b);
		auto partial = [&](int slot, unsigned left, unsigned right) {
			unsigned change = update(depth - 1, block * 16 + unsigned(slot), left, right, a, b, node.multiplier[slot], node.translation[slot]);
			node.multiplier[slot] = clean | one;
			node.translation[slot] = 0;
			node.sums[slot] = plus(node.sums[slot], change);
			return change;
		};
		if (l & (length - 1)) {
			unsigned change = partial(first, l & (length - 1),
				first == int((r - 1) >> shift) ? ((r - 1) & (length - 1)) + 1 : length);
			delta = plus(delta, change);
			if (first == int((r - 1) >> shift)) return delta;
		}
		if (r & (length - 1)) {
			delta = plus(delta, partial(last, 0, r & (length - 1)));
		}
		return delta;
	}
#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
	[[gnu::target("avx2")]]
#endif
	unsigned query(unsigned depth, std::size_t block, unsigned l, unsigned r) const {
		if (!depth) return fold(leaves[block].sums.data(), int(l), int(r));
		unsigned shift = 4 * depth, length = unsigned(1) << shift;
		int first = int(l >> shift), last = int(r >> shift);
		const auto &node = branches[offsets[depth] + block];
		unsigned sum = 0;
		auto partial = [&](int slot, unsigned left, unsigned right) {
			unsigned value = query(depth - 1, block * 16 + unsigned(slot), left, right);
			return node.multiplier[slot] & clean ? value
				: mapped(node.multiplier[slot], node.translation[slot], value, right - left);
		};
		if (l & (length - 1)) {
			if (first == int((r - 1) >> shift)) return partial(first, l & (length - 1), ((r - 1) & (length - 1)) + 1);
			sum = partial(first++, l & (length - 1), length);
		}
		if (r & (length - 1)) sum = plus(sum, partial(last, 0, r & (length - 1)));
		if (first < last) sum = plus(sum, fold(node.sums.data(), first, last));
		return sum;
	}
	void extract(unsigned depth, std::size_t block, unsigned *output, unsigned n, unsigned a, unsigned b) const {
		if (!depth) {
			for (unsigned i = 0; i < n; ++i) output[i] = plus(reduce(std::uint64_t(a) * leaves[block].sums[i]), b);
			return;
		}
		auto &node = branches[offsets[depth] + block];
		unsigned length = unsigned(1) << (4 * depth);
		for (unsigned i = 0; n; ++i) {
			unsigned scale = a, shift = b;
			if (!(node.multiplier[i] & clean)) {
				scale = reduce(std::uint64_t(a) * node.multiplier[i]);
				shift = plus(reduce(std::uint64_t(a) * node.translation[i]), b);
			}
			unsigned take = std::min(n, length);
			extract(depth - 1, block * 16 + i, output, take, scale, shift);
			n -= take;
			output += take;
		}
	}
public:
	void copy_to(unsigned *output, unsigned n) const { extract(level, 0, output, n, one, 0); }
	std::size_t bytes() const { return leaves.capacity() * sizeof(Leaf) + branches.capacity() * sizeof(Branch); }
#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
	[[gnu::target("avx2")]]
#endif
	void build(const std::vector<unsigned> &values) {
		leaves.clear(); branches.clear(); offsets.fill(0); level = total_ = 0;
		if (values.empty()) return;
		unsigned base = std::bit_ceil(unsigned(values.size()));
		level = (std::bit_width(base) - 1) / 4;
		if (base == (unsigned(1) << (4 * level)) && level) --level;
		unsigned active = base >> (4 * level);
		std::size_t count = (std::size_t(base) + 15) / 16;
		leaves.resize(count);
		for (std::size_t i = 0; i < values.size(); ++i) leaves[i >> 4].sums[i & 15] = values[i];
		std::size_t total = 0;
		for (unsigned d = 1; d <= level; ++d) {
			count = (count + 15) / 16;
			offsets[d] = total;
			total += count;
		}
		branches.resize(total);
		for (unsigned d = 1; d <= level; ++d) {
			std::size_t children = d == 1 ? leaves.size() : offsets[d] - offsets[d - 1];
			for (std::size_t i = 0; i < children; ++i) {
				unsigned sum = d == 1 ? fold(leaves[i].sums.data(), 0, 16)
					: fold(branches[offsets[d - 1] + i].sums.data(), 0, 16);
				branches[offsets[d] + (i >> 4)].sums[i & 15] = sum;
			}
		}
		total_ = level ? fold(branches[offsets[level]].sums.data(), 0, int(active)) : fold(leaves[0].sums.data(), 0, int(active));
	}
#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
	[[gnu::target("avx2")]]
#endif
	void apply(unsigned l, unsigned r, unsigned a, unsigned b) {
		if (l == r || (a == 1 && !b)) return;
		a = reduce(std::uint64_t(a) * square);
		b = reduce(std::uint64_t(b) * square);
		total_ = plus(total_, update(level, 0, l, r, a, b));
	}
#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
	[[gnu::target("avx2")]]
#endif
	unsigned prod(unsigned l, unsigned r) const {
		return l == r ? 0 : query(level, 0, l, r);
	}
	unsigned all_prod() const { return total_; }
	void swap(SimdTree &other) noexcept {
		leaves.swap(other.leaves); branches.swap(other.branches); offsets.swap(other.offsets);
		std::swap(level, other.level); std::swap(total_, other.total_);
	}
};
}


#line 11 "components/affine_treap_block.hpp"
#include <cstring>
#include <optional>
#line 15 "components/affine_treap_block.hpp"

#if defined(__AVX2__) && defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC push_options
#pragma GCC optimize("O3")
#endif
namespace reversible_treap_detail {

template<class T, int Width, int Limit, bool compact = false>
class AffineBlock {
	using U = unsigned;
	using Wide = std::uint64_t;
	using Vec = __m256i;
	using Action = range_affine_detail::Affine<T>;
	static constexpr bool modular = !std::is_same_v<T, Wide>;
	using Word = std::conditional_t<modular, U, Wide>;
	static constexpr U mod = modular ? Action::modulus : 3;
	static constexpr U inverse = [] {
		U x = mod;
		for (int i = 0; i < 5; ++i) x *= 2 - mod * x;
		return 0U - x;
	}();
	static constexpr Word missing = ~Word(0);
	static constexpr Word one = modular ? (Wide(1) << 32) % mod : 1;
	static_assert(Width >= 12 && Limit >= Width);
	static constexpr int minimum = Width / 6;
	struct Transform { Word a, b; };
	using Cell = std::conditional_t<compact, U, Word>;
	using Cells = std::array<Cell, 2 * Width + 16>;
	struct alignas(64) AlignedCells : Cells {};
	using Buffer = std::conditional_t<modular, AlignedCells, Cells>;
	using Tree = range_affine_sum_detail::SimdTree<mod>;
public:
	static constexpr int capacity = Limit;
	struct Pool {
		std::vector<Buffer> blocks;
		std::vector<int> free;
		std::vector<Word> cached;
		int acquire() {
			if (free.empty()) {
				blocks.emplace_back();
				if constexpr (compact) cached.push_back(missing);
				return int(blocks.size()) - 1;
			}
			int i = free.back();
			if constexpr (compact) cached[i] = missing;
			free.pop_back();
			return i;
		}
		void clear() { blocks.clear(); free.clear(); cached.clear(); }
		void reserve(std::size_t n) {
			blocks.reserve(2 * n / Width + 4);
			if constexpr (compact) cached.reserve(2 * n / Width + 4);
		}
		std::size_t bytes() const {
			return blocks.capacity() * sizeof(Buffer) + free.capacity() * sizeof(int) + cached.capacity() * sizeof(Word);
		}
	};

private:
	std::vector<U> pos, tag;
	std::vector<Word> sums, scale, shift;
	int count = 0, streak = 0;
	Word all = 0;
	bool applied = false, indexed = false, deferred = false;
	Tree cache;

	static Word encode(T x) {
		if constexpr (modular) return U(x.val());
		else return x;
	}
	static T decode(Word x) {
		if constexpr (modular) {
			if (x >= mod) x -= mod;
			return T(x);
		}
		else return x;
	}
	static Word reduce(Wide x) {
		if constexpr (modular) return x % mod;
		else return x;
	}
	static Word add(Word a, Word b) {
		Word x = a + b;
		if constexpr (modular) return x < 2 * mod ? x : x - 2 * mod;
		else return x;
	}
	static Word sub(Word a, Word b) {
		if constexpr (modular) return add(a, 2 * mod - b);
		else return a - b;
	}
	static Word multiply(Word a, Word b) {
		Wide x = Wide(a) * b;
		if constexpr (modular) return (x + Wide(U(x) * inverse) * mod) >> 32;
		else return x;
	}
	static Word scaled(Word x) { return reduce(Wide(x) * one); }
	static Transform compose(Transform f, Transform g) {
		return {multiply(f.a, g.a), add(multiply(f.a, g.b), f.b)};
	}
	static Vec load(const void *x) { return _mm256_loadu_si256(reinterpret_cast<const Vec *>(x)); }
	static void store(void *x, Vec v) { _mm256_storeu_si256(reinterpret_cast<Vec *>(x), v); }
	static Vec mask(int n) {
		return _mm256_cmpgt_epi32(_mm256_set1_epi32(n), _mm256_setr_epi32(0, 1, 2, 3, 4, 5, 6, 7));
	}
	static Vec accumulate(Vec x, Vec y) {
		return _mm256_add_epi64(_mm256_add_epi64(x, _mm256_and_si256(y, _mm256_set1_epi64x(0xffffffff))), _mm256_srli_epi64(y, 32));
	}
	static Wide horizontal(Vec x) {
		auto half = _mm_add_epi64(_mm256_castsi256_si128(x), _mm256_extracti128_si256(x, 1));
		return Wide(_mm_cvtsi128_si64(half)) + _mm_extract_epi64(half, 1);
	}
	template<class V>
	static Wide total(const V *p, int n) {
		if constexpr (sizeof(V) == 4) {
			Vec s = _mm256_setzero_si256();
			int i = 0;
#pragma GCC unroll 2
			for (; i + 16 <= n; i += 16) s = accumulate(s, _mm256_add_epi32(load(p + i), load(p + i + 8)));
			if (i + 8 <= n) { s = accumulate(s, load(p + i)); i += 8; }
			return horizontal(accumulate(s, _mm256_and_si256(mask(n - i), load(p + i))));
		} else {
			Word s = 0;
			for (int i = 0; i < n; ++i) s += p[i];
			return s;
		}
	}
	template<class V>
	static Word sum(const V *p, int n) { return reduce(total(p, n)); }
	static Vec translation_bias(Word b) { return _mm256_set1_epi32(U((Wide(b) << 32) / mod) + 1); }
	static Vec broadcast(Vec x, const typename Tree::Factor &a, Vec b = _mm256_setzero_si256()) {
		Vec odd = _mm256_srli_epi64(x, 32), m = _mm256_set1_epi32(mod);
		Vec z = _mm256_add_epi32(_mm256_mullo_epi32(x, a.inverse_product), b);
		auto half = [&](Vec v, Vec q) {
			return _mm256_add_epi64(_mm256_mul_epu32(v, a.multiplier), _mm256_mul_epu32(q, m));
		};
		return _mm256_blend_epi32(_mm256_srli_epi64(half(x, z), 32), half(odd, _mm256_srli_epi64(z, 32)), 0xaa);
	}
	static Vec mapped_sum(Vec x, Vec n, Vec a, Vec b) {
		auto half = [&](Vec u, Vec v) {
			Vec p = _mm256_add_epi64(_mm256_mul_epu32(u, a), _mm256_mul_epu32(v, b));
			Vec q = _mm256_mul_epu32(p, _mm256_set1_epi32(inverse));
			return _mm256_add_epi64(p, _mm256_mul_epu32(q, _mm256_set1_epi32(mod)));
		};
		Vec lo = half(x, n);
		Vec hi = half(_mm256_srli_epi64(x, 32), _mm256_shuffle_epi32(n, 0xf5));
		return _mm256_blend_epi32(_mm256_shuffle_epi32(lo, 0xf5), hi, 0xaa);
	}
	template<bool tail = false>
	static void transform(Cell *p, int n, Transform f) {
		if constexpr (modular) {
			auto m = Tree::factor(f.a);
			Vec b = translation_bias(f.b);
			int i = 0;
#pragma GCC unroll 4
			for (; i + (tail ? 1 : 8) <= n; i += 8) store(p + i, broadcast(load(p + i), m, b));
			if (!tail && i < n) {
				Vec v = load(p + i);
				store(p + i, _mm256_blendv_epi8(v, broadcast(v, m, b), mask(n - i)));
			}
		} else {
			for (int i = 0; i < n; ++i) p[i] = f.a * p[i] + f.b;
		}
	}
	template<bool subtract = false, class V>
	static void invert(V *p, int n, U offset = 0) {
		constexpr int lanes = 32 / sizeof(V);
		auto map = [&](Vec x) {
			if constexpr (sizeof(V) == 4) {
				Vec y = _mm256_permutevar8x32_epi32(x, _mm256_setr_epi32(7, 6, 5, 4, 3, 2, 1, 0));
				if constexpr (subtract) return _mm256_sub_epi32(_mm256_set1_epi32(offset), y);
				else return y;
			} else return _mm256_permute4x64_epi64(x, 27);
		};
		if (n < lanes) {
			for (int i = 0, j = n - 1; i <= j; ++i, --j) {
				V x = p[i], y = p[j];
				p[i] = subtract ? offset - y : y;
				p[j] = subtract ? offset - x : x;
			}
			return;
		}
		int end = (n - 1) / (2 * lanes) * lanes;
		int a = std::min(end, (n - lanes) / 2), b = n - lanes - a;
		Vec left = load(p + a), right = load(p + b);
		for (int i = 0; i < end; i += lanes) {
			int j = n - lanes - i;
			Vec x = load(p + i), y = load(p + j);
			store(p + i, map(y));
			store(p + j, map(x));
		}
		store(p + a, map(right));
		store(p + b, map(left));
	}
	static Vec reversed_lanes(Vec x) {
		if constexpr (sizeof(Cell) == 4) return _mm256_permutevar8x32_epi32(x, _mm256_setr_epi32(7, 6, 5, 4, 3, 2, 1, 0));
		else return _mm256_permute4x64_epi64(x, 27);
	}
	static void reverse_copy(const Cell *from, int n, Cell *to) {
		constexpr int lanes = 32 / sizeof(Cell);
		if (n < lanes) {
			for (int i = 0; i < n; ++i) to[i] = from[n - i - 1];
			return;
		}
		for (int i = 0; i < n - lanes; i += lanes) store(to + i, reversed_lanes(load(from + n - i - lanes)));
		store(to + n - lanes, reversed_lanes(load(from)));
	}
	void displace(int i, int delta) {
		for (int j = i + 1, end = count; j <= end; j += 8) {
			auto p = pos.data() + j;
			store(p, _mm256_add_epi32(load(p), _mm256_set1_epi32(delta)));
		}
	}
	int length(int i) const { return int(pos[i + 1] - pos[i]); }
	int finish_search(int x, U p) const {
		auto lanes = [&](int i) {
			return _mm256_movemask_ps(_mm256_castsi256_ps(_mm256_cmpgt_epi32(load(pos.data() + i), _mm256_set1_epi32(p))));
		};
		unsigned m = lanes(x + 1) | (lanes(x + 9) << 8);
		return x + std::countr_zero(m | 65536u);
	}
	int locate(U p) const {
		int x = 0;
		for (int h = count; h > 16; h = (h + 1) / 2) {
			int y = x + h / 2;
			if (pos[y] <= p) x = y;
		}
		return std::min(count - 1, finish_search(x, p));
	}
	std::pair<int, int> endpoints(U l, U r) const {
		int x = 0, y = 0;
		for (int h = count; h > 16; h = (h + 1) / 2) {
			if (pos[x + h / 2] <= l) x += h / 2;
			if (pos[y + h / 2] <= r) y += h / 2;
		}
		return {finish_search(x, l), finish_search(y, r)};
	}
	bool reversed(int i) const { return int(tag[i]) < 0; }
	U slot(int i) const { return reversed(i) ? ~tag[i] : tag[i]; }
	Cell *data(Pool &pool, int i) const { return pool.blocks[slot(i)].data(); }
	Word cached_sum(Pool &pool, int i) const {
		Word &x = pool.cached[slot(i)];
		if (x == missing) x = sum(data(pool, i), length(i));
		return x;
	}
	void invalidate(Pool &pool, int i) {
		if constexpr (compact) if (deferred) pool.cached[slot(i)] = missing;
	}
	void count_reverse(Pool &pool) {
		if constexpr (compact) {
			streak = std::min(streak + 1, 64);
			if (streak < 64 || deferred) return;
			for (int i = 0; i < count; ++i) pool.cached[slot(i)] = sums[i];
			deferred = true;
		}
	}
	void count_query(Pool &pool) {
		if constexpr (compact) {
			streak = std::max(0, streak - 16);
			if (streak || !deferred) return;
			for (int i = 0; i < count; ++i) sums[i] = cached_sum(pool, i);
			deferred = false;
		}
	}
	void flush(Pool &pool, int i) {
		invalidate(pool, i);
		if constexpr (!compact) if (applied && (scale[i] != one || shift[i])) {
			transform<true>(data(pool, i), length(i), {scale[i], shift[i]});
			scale[i] = one;
			shift[i] = 0;
		}
	}
	void expose(Pool &pool, int i) {
		flush(pool, i);
		if (reversed(i)) {
			tag[i] = ~tag[i];
			Cell *x = data(pool, i);
			invert(x, length(i));
		}
	}
	void start_index(Pool &pool) {
		if constexpr (modular) {
			std::vector<U> values(size());
			for (int i = 0; i < count; ++i) {
				expose(pool, i);
				std::copy_n(data(pool, i), length(i), values.data() + pos[i]);
			}
			cache.build(values);
			indexed = true;
		}
	}
	void stop_index(Pool &pool) {
		if constexpr (modular) {
			streak = 0;
			if (!indexed) return;
			std::vector<U> values(size());
			cache.copy_to(values.data(), size());
			for (int i = 0; i < count; ++i) {
				Cell *x = data(pool, i);
				std::copy_n(values.data() + pos[i], length(i), x);
				sums[i] = sum(x, length(i));
			}
			cache = {};
			indexed = false;
		}
	}
	void ensure(int n) {
		if (int(pos.size()) >= n + 16) return;
		std::size_t slots = std::bit_ceil(unsigned(n)) + 16;
		pos.reserve(slots);
		tag.reserve(slots);
		sums.reserve(slots);
		scale.reserve(slots);
		shift.reserve(slots);
		pos.resize(slots);
		tag.resize(slots);
		sums.resize(slots);
		scale.resize(slots, one);
		shift.resize(slots);
	}
	template<class V>
	static void slide(V &v, int dest, int from, int n) {
		std::memmove(v.data() + dest, v.data() + from, sizeof(v[0]) * n);
	}
	void slide(int dest, int from, int n) {
		slide(pos, dest, from, n + 1);
		slide(tag, dest, from, n);
		slide(sums, dest, from, n);
		if constexpr (!compact) if (applied) {
			slide(scale, dest, from, n);
			slide(shift, dest, from, n);
		}
	}
	void split_buffer(Pool &pool, int i, int h) {
		expose(pool, i);
		int n = length(i);
		ensure(count + 1);
		slide(i + 2, i + 1, count - i - 1);
		++count;
		pos[i + 1] = pos[i] + h;
		tag[i + 1] = pool.acquire();
		scale[i + 1] = one;
		shift[i + 1] = 0;
		std::copy_n(data(pool, i) + h, n - h, data(pool, i + 1));
		sums[i + 1] = sum(data(pool, i + 1), n - h);
		sums[i] = sub(sums[i], sums[i + 1]);
	}
	void fix(Pool &pool, int i) {
		int n = length(i);
		if (n > Width) split_buffer(pool, i, n / 2);
		else if (n < minimum && count > 1) {
			if (i == count - 1) --i;
			expose(pool, i);
			expose(pool, i + 1);
			int m = length(i), z = length(i + 1);
			Cell *x = data(pool, i), *y = data(pool, i + 1);
			Word merged = add(sums[i], sums[i + 1]);
			if (m + z > Width) {
				int h = (m + z) / 2;
				if (m < h) {
					std::copy_n(y, h - m, x + m);
					std::memmove(y, y + h - m, sizeof(Cell) * (z + m - h));
				} else {
					std::memmove(y + m - h, y, sizeof(Cell) * z);
					std::copy_n(x + h, m - h, y);
				}
				pos[i + 1] = pos[i] + h;
				sums[i] = sum(x, h);
				sums[i + 1] = sub(merged, sums[i]);
			} else {
				std::copy_n(y, z, x + m);
				sums[i] = merged;
				pool.free.push_back(tag[i + 1]);
				slide(i + 1, i + 2, count - i - 2);
				--count;
			}
		}
	}
	Word read(Pool &pool, int i, int l, int n) const {
		if (n == length(i)) return compact && deferred ? cached_sum(pool, i) : sums[i];
		if (reversed(i)) l = length(i) - l - n;
		Word s = sum(data(pool, i) + l, n);
		if constexpr (compact) return s;
		else return add(multiply(scale[i], s), reduce(Wide(shift[i]) * n));
	}
	void edit(Pool &pool, int i, int l, int n, Transform f) {
		if (reversed(i)) l = length(i) - l - n;
		Cell *x = data(pool, i);
		Transform g{scale[i], shift[i]};
		if (g.a != one || g.b) {
			transform(x, l, g);
			transform<true>(x + l + n, length(i) - l - n, g);
			f = compose(f, g);
			scale[i] = one;
			shift[i] = 0;
		}
		transform(x + l, n, f);
		Word h = sum(x, length(i));
		all = add(sub(all, sums[i]), h);
		sums[i] = h;
	}
	void apply_whole(int l, int r, Transform f) {
		if constexpr (modular) {
			auto m = Tree::factor(f.a);
			Vec offset = _mm256_set1_epi32(scaled(f.b));
			Vec b = translation_bias(f.b), previous = _mm256_setzero_si256();
			const U *lengths = pos.data();
			U *v = sums.data(), *a = scale.data(), *t = shift.data();
			auto step = [&](int i, bool full) {
				Vec n = _mm256_sub_epi32(load(lengths + i + 1), load(lengths + i));
				Vec x = load(v + i), y = load(a + i), z = load(t + i);
				Vec valid = mask(r - i);
				previous = accumulate(previous, full ? x : _mm256_and_si256(valid, x));
				auto update = [&](U *dst, Vec old, Vec next) {
					store(dst + i, full ? next : _mm256_blendv_epi8(old, next, valid));
				};
				update(v, x, mapped_sum(x, n, m.multiplier, offset));
				update(a, y, broadcast(y, m));
				update(t, z, broadcast(z, m, b));
			};
			int i = l;
#pragma GCC unroll 2
			for (; i + 8 <= r; i += 8) step(i, true);
			if (i < r) step(i, false);
			U old = reduce(horizontal(previous));
			all = add(sub(all, old), add(multiply(f.a, old), reduce(Wide(f.b) * (pos[r] - pos[l]))));
		} else {
			for (int i = l; i < r; ++i) {
				Word next = sums[i] * f.a + length(i) * f.b;
				all += next - sums[i];
				sums[i] = next;
				scale[i] *= f.a;
				shift[i] = shift[i] * f.a + f.b;
			}
		}
	}
	void copy_slots(int dest, const AffineBlock &other, int from, int n, U start) {
		ensure(dest + n);
		for (int i = 0; i <= n; ++i) pos[dest + i] = start + other.pos[from + i] - other.pos[from];
		std::copy_n(other.tag.data() + from, n, tag.data() + dest);
		std::copy_n(other.sums.data() + from, n, sums.data() + dest);
		std::copy_n(other.scale.data() + from, n, scale.data() + dest);
		std::copy_n(other.shift.data() + from, n, shift.data() + dest);
		count = dest + n;
		applied = applied || other.applied;
	}
public:
	int size() const { return count ? int(pos[count]) : 0; }
	T all_prod() const { return decode(all); }
	std::size_t bytes() const {
		return (pos.capacity() + tag.capacity()) * sizeof(U) + (sums.capacity() + scale.capacity() + shift.capacity()) * sizeof(Word)
			+ (indexed ? cache.bytes() : 0);
	}
	void build(Pool &pool, const T *values, int n) {
		count = (n - 1) / (Width * 3 / 4) + 1;
		ensure(count);
		for (int i = 0; i <= count; ++i) pos[i] = Wide(n) * i / count;
		all = 0;
		for (int i = 0; i < count; ++i) {
			tag[i] = pool.acquire();
			Cell *x = data(pool, i);
			for (int j = 0; j < length(i); ++j) x[j] = encode(values[pos[i] + j]);
			sums[i] = sum(x, length(i));
			all = add(all, sums[i]);
		}
	}
	void split(Pool &pool, int p, AffineBlock &other) {
		stop_index(pool);
		int i = locate(p);
		if (U(p) != pos[i]) {
			split_buffer(pool, i, p - pos[i]);
			++i;
		}
		other.copy_slots(0, *this, i, count - i, 0);
		count = i;
		other.all = sum(other.sums.data(), other.count);
		all = sub(all, other.all);
		fix(pool, count - 1);
		other.fix(pool, 0);
	}
	void append(Pool &pool, AffineBlock &other) {
		stop_index(pool);
		other.stop_index(pool);
		int i = count;
		copy_slots(i, other, 0, other.count, pos[i]);
		all = add(all, other.all);
		other.count = 0;
		other.all = 0;
		if (length(i - 1) < minimum) fix(pool, i - 1);
		else if (length(i) < minimum) fix(pool, i);
	}
	void insert(Pool &pool, int p, T value) {
		stop_index(pool);
		if (!count) { build(pool, &value, 1); return; }
		int i = locate(p), n = length(i);
		flush(pool, i);
		p -= pos[i];
		if (reversed(i)) p = n - p;
		Cell *x = data(pool, i);
		Word v = encode(value);
		std::memmove(x + p + 1, x + p, sizeof(Cell) * (n - p));
		x[p] = v;
		sums[i] = add(sums[i], v);
		all = add(all, v);
		displace(i, 1);
		if (n == Width) fix(pool, i);
	}
	T erase(Pool &pool, int p) {
		stop_index(pool);
		int i = locate(p), n = length(i);
		p -= pos[i];
		if (reversed(i)) p = n - 1 - p;
		Cell *x = data(pool, i);
		Word v = x[p];
		invalidate(pool, i);
		if (applied) v = add(multiply(scale[i], v), shift[i]);
		std::memmove(x + p, x + p + 1, sizeof(Cell) * (n - p - 1));
		sums[i] = sub(sums[i], v);
		all = sub(all, v);
		displace(i, -1);
		if (n <= minimum) fix(pool, i);
		return decode(v);
	}
	void reverse(Pool &pool, int l, int r) {
		stop_index(pool);
		count_reverse(pool);
		auto [i, j] = endpoints(l, r - 1);
		if (i == j) {
			Cell *p = data(pool, i) + (reversed(i) ? pos[i + 1] - r : l - pos[i]);
			invert(p, r - l);
			return;
		}
		__builtin_prefetch(data(pool, i), 1);
		__builtin_prefetch(data(pool, j), 1);
		int left = l - pos[i], right = pos[j + 1] - r;
		int u = pos[i + 1] - l, v = r - pos[j];
		flush(pool, i);
		flush(pool, j);
		bool swap_ends = reversed(i);
		bool outside = swap_ends && !reversed(j);
		int first = swap_ends ? j : i, last_slot = swap_ends ? i : j;
		if (outside) {
			std::swap(left, v);
			std::swap(right, u);
		} else if (swap_ends) {
			std::swap(left, right);
			std::swap(u, v);
		}
		Cell *x = data(pool, first) + left, *y = data(pool, last_slot);
		const bool paired = reversed(first) != reversed(last_slot);
		if (paired) {
			int k = 0;
			y += right;
			for (; k < std::min(u, v); k += 32 / sizeof(Cell)) {
				Vec a = load(x + k);
				Vec b = load(y + k);
				store(x + k, b);
				store(y + k, a);
			}
			if (v > k) std::copy(y + k, y + v, x + k);
			else if (u > k) std::copy(x + k, x + u, y + k);
		} else {
			alignas(32) Cell scratch[Width];
			std::copy_n(x, u, scratch);
			reverse_copy(y, v, x);
			std::memmove(y + u, y + v, right * sizeof(Cell));
			reverse_copy(scratch, u, y);
		}
		if (!compact || !deferred) {
			Word aggregate = add(sums[i], sums[j]);
			if (left + v < u + right) {
				sums[first] = sum(data(pool, first), left + v);
				sums[last_slot] = sub(aggregate, sums[first]);
			} else {
				sums[last_slot] = sum(data(pool, last_slot), u + right);
				sums[first] = sub(aggregate, sums[last_slot]);
			}
		}
		if (outside) {
			U temp = tag[i];
			tag[i] = ~tag[j];
			tag[j] = ~temp;
			if (!compact || !deferred) std::swap(sums[i], sums[j]);
		}
		invert<true>(pos.data() + i + 1, j - i, l + r);
		invert<true>(tag.data() + i + 1, j - i - 1, ~0u);
		if (!compact || !deferred) invert(sums.data() + i + 1, j - i - 1);
		if constexpr (!compact) if (applied) {
			invert(scale.data() + i + 1, j - i - 1);
			invert(shift.data() + i + 1, j - i - 1);
		}
		if (swap_ends && !outside) { std::swap(left, right); std::swap(u, v); }
		if (right + u > Width || right + u < minimum) fix(pool, j);
		if (left + v > Width || left + v < minimum) fix(pool, i);
	}
	T prod(Pool &pool, int l, int r) {
		if constexpr (modular) if (indexed) return decode(cache.prod(l, r));
		count_query(pool);
		auto [i, j] = endpoints(l, r - 1);
		if (i == j) return decode(read(pool, i, l - pos[i], r - l));
		__builtin_prefetch(data(pool, i));
		__builtin_prefetch(data(pool, j));
		Wide inner = 0;
		if (compact && deferred) {
			for (int k = i + 1; k < j; ++k) inner += cached_sum(pool, k);
		} else inner = total(sums.data() + i + 1, j - i - 1);
		return decode(reduce(inner + read(pool, i, l - pos[i], pos[i + 1] - l) + read(pool, j, 0, r - pos[j])));
	}
	void apply(Pool &pool, int l, int r, const Action &action) requires (!compact) {
		Transform f{encode(action.a), encode(action.b)};
		if constexpr (modular) {
			if (!indexed && ++streak >= 128 + size() / 32) start_index(pool);
			if (indexed) {
				cache.apply(l, r, f.a, f.b);
				all = cache.all_prod();
				return;
			}
		}
		applied = true;
		auto [i, j] = endpoints(l, r - 1);
		f.a = scaled(f.a);
		if (i == j) { edit(pool, i, l - pos[i], r - l, f); return; }
		__builtin_prefetch(data(pool, j), 1);
		edit(pool, i, l - pos[i], pos[i + 1] - l, f);
		edit(pool, j, 0, r - pos[j], f);
		apply_whole(i + 1, j, f);
	}
	void set(Pool &pool, int p, T value) { apply(pool, p, p + 1, {T(0), value}); }
	void collect(Pool &pool, std::vector<T> &out, bool release = false) {
		stop_index(pool);
		for (int i = 0; i < count; ++i) {
			expose(pool, i);
			auto *x = data(pool, i);
			for (int j = 0; j < length(i); ++j) out.push_back(decode(x[j]));
			if (release) pool.free.push_back(tag[i]);
		}
	}
};

template<int Width, int Limit>
class WideBlock : private AffineBlock<std::uint64_t, Width, Limit> {
	using T = std::uint64_t;
	using Base = AffineBlock<T, Width, Limit>;
	using Small = AffineBlock<T, Width, Limit, true>;
	std::optional<Small> small;
public:
	static constexpr int capacity = Limit;
	struct Pool : Base::Pool {
		typename Small::Pool compact;
		void reserve(std::size_t n) { compact.reserve(n); }
		void clear() { Base::Pool::clear(); compact.clear(); }
		std::size_t bytes() const { return Base::Pool::bytes() + compact.bytes(); }
	};
private:
	void expand(Pool &pool) {
		if (!small) return;
		std::vector<T> values;
		values.reserve(size());
		small->collect(pool.compact, values, true);
		small.reset();
		Base::build(pool, values.data(), int(values.size()));
	}
public:
	int size() const { return small ? small->size() : Base::size(); }
	T all_prod() const { return small ? small->all_prod() : Base::all_prod(); }
	std::size_t bytes() const { return small ? small->bytes() : Base::bytes(); }
	void build(Pool &pool, const T *values, int n) {
		if (*std::max_element(values, values + n) <= 0x7fffffff)
			small.emplace().build(pool.compact, values, n);
		else Base::build(pool, values, n);
	}
	void reverse(Pool &pool, int l, int r) {
		if (small) small->reverse(pool.compact, l, r);
		else Base::reverse(pool, l, r);
	}
	T prod(Pool &pool, int l, int r) {
		return small ? small->prod(pool.compact, l, r) : Base::prod(pool, l, r);
	}
	void collect(Pool &pool, std::vector<T> &out) {
		if (small) small->collect(pool.compact, out);
		else Base::collect(pool, out);
	}
	void insert(Pool &pool, int p, T v) {
		if (small && v <= 0x7fffffff) small->insert(pool.compact, p, v);
		else { expand(pool); Base::insert(pool, p, v); }
	}
	T erase(Pool &pool, int p) {
		if (small && size() > 1) return small->erase(pool.compact, p);
		expand(pool);
		return Base::erase(pool, p);
	}
	void split(Pool &pool, int p, WideBlock &b) {
		expand(pool);
		Base::split(pool, p, b);
	}
	void append(Pool &pool, WideBlock &b) {
		expand(pool);
		b.expand(pool);
		Base::append(pool, b);
	}
	void apply(Pool &pool, int l, int r, const range_affine_detail::Affine<T> &f) {
		expand(pool);
		Base::apply(pool, l, r, f);
	}
	void set(Pool &pool, int p, T x) { apply(pool, p, p + 1, {T(0), x}); }
};
}
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC pop_options
#endif
#endif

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


#line 7 "data_structure/affine_sum_treap.hpp"

namespace reversible_treap_detail {
template<class T>
struct AffineSum {
	using F = range_affine_detail::Affine<T>;
	static T op(T x, T y) { return x + y; }
	static T e() { return T(0); }
	static T mapping(F f, T x, int n) { return T(F::product(f.a, x) + F::product(f.b, T(n))); }
};

#if defined(__AVX2__) && defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
template<class T, auto op, auto e, auto mapping, auto composition, auto id>
	requires (range_affine_detail::Affine<T>::supported || std::is_same_v<T, std::uint64_t>)
		&& std::is_same_v<Storage<T, op, e, range_affine_detail::Affine<T>, mapping, composition, id>,
			Storage<T, AffineSum<T>::op, AffineSum<T>::e, range_affine_detail::Affine<T>, AffineSum<T>::mapping,
				range_affine_detail::Affine<T>::composition, range_affine_detail::Affine<T>::id>>
struct Storage<T, op, e, range_affine_detail::Affine<T>, mapping, composition, id> {
	static constexpr bool packed = true;
	static constexpr int width = std::is_same_v<T, std::uint64_t> ? 640 : 1088;
	using Leaf = std::conditional_t<std::is_same_v<T, std::uint64_t>, WideBlock<width, width * 1024>, AffineBlock<T, width, width * 1024>>;
};
#endif
}

template<class T = mint>
using AffineSumTreap = LazyReversibleTreap<T, reversible_treap_detail::AffineSum<T>::op,
	reversible_treap_detail::AffineSum<T>::e, range_affine_detail::Affine<T>, reversible_treap_detail::AffineSum<T>::mapping,
	range_affine_detail::Affine<T>::composition, range_affine_detail::Affine<T>::id, true>;


#line 1 "components/fast_io_queries.hpp"



#line 1 "components/fast_io_residue_input.hpp"


#line 1 "components/fast_io_bulk.hpp"



#line 5 "components/fast_io_bulk.hpp"

#line 1 "components/fast_io_output.hpp"



#line 1 "components/fast_io.hpp"



#line 8 "components/fast_io.hpp"
#include <charconv>
#line 11 "components/fast_io.hpp"
#include <cstdio>
#line 13 "components/fast_io.hpp"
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


#line 5 "components/fast_io_output.hpp"
#include <limits>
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


#line 8 "components/fast_io_bulk.hpp"
#include <span>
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


#line 5 "components/fast_io_residue_input.hpp"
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

#line 6 "test/lazy_reversible_treap_affine.test.cpp"

int main() {
	FastInput input;
	FastOutput output;
	int n = 0, q = 0;
	input.read(n); input.read(q);
	std::vector<mint> a(n);
	std::size_t position = 0;
	read_unsigned_records<1>(input, n, [&](std::uint32_t value) { a[position++] = mint::raw(value); });
	AffineSumTreap<> tree;
	tree.reserve(n + q);
	tree.assign(a);
	read_unsigned_queries<2, 5>(input, q, [](unsigned type) {
		constexpr unsigned arity[]{3, 2, 3, 5, 3};
		return arity[type];
	}, [&](const std::uint32_t *p) {
		if (!p[0]) tree.insert(p[1], mint::raw(p[2]));
		else if (p[0] == 1) tree.erase(p[1]);
		else if (p[0] == 2) tree.reverse(p[1], p[2]);
		else if (p[0] == 3) tree.apply(p[1], p[2], {mint::raw(p[3]), mint::raw(p[4])});
		else output.println(tree.prod(p[1], p[2]).val());
	});
}
