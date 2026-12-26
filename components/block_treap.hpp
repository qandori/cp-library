#ifndef BLOCK_TREAP_HPP
#define BLOCK_TREAP_HPP

#include "assert.hpp"
#include "splitmix64.hpp"
#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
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
#endif
