#include "data_structure/affine_sum_treap.hpp"
#include "math/modint.hpp"
#include <algorithm>
#include <cassert>
#include <numeric>
#include <random>

template<class Tree>
void check(int n, int steps) {
	using T = typename Tree::value_type;
	std::mt19937_64 rng(897601);
	auto value = [&] { return T(rng()); };
	std::vector<T> a(n);
	std::generate(a.begin(), a.end(), value);
	Tree tree(a);
	auto sum = [&](int l, int r) { return std::accumulate(a.begin() + l, a.begin() + r, T(0)); };
	auto apply = [&](int l, int r) {
		auto x = value(), y = value();
		tree.apply(l, r, {x, y});
		for (int i = l; i < r; ++i) {
			if constexpr (std::is_unsigned_v<T>) a[i] = T(std::uint64_t(a[i]) * x + y);
			else a[i] = a[i] * x + y;
		}
	};
	for (int i = 0; i < steps; ++i) {
		int l = rng() % (n + 1), r = rng() % (n + 1);
		if (l > r) std::swap(l, r);
		if (i % 17 == 0) l = 0, r = n;
		int op = n ? rng() % 10 : 0;
		if (op == 0) {
			auto x = value();
			tree.insert(l, x);
			a.insert(a.begin() + l, x);
			++n;
		} else if (op == 1) {
			int p = rng() % n;
			assert(tree.erase(p) == a[p]);
			a.erase(a.begin() + p);
			--n;
		} else if (op <= 3) {
			tree.reverse(l, r);
			std::reverse(a.begin() + l, a.begin() + r);
		} else if (op == 4) {
			int m = l + rng() % (r - l + 1);
			tree.rotate(l, m, r);
			std::rotate(a.begin() + l, a.begin() + m, a.begin() + r);
		} else if (op == 5) {
			int p = rng() % n;
			tree.set(p, a[p] = value());
		} else if (op == 6) {
			assert(tree.prod(l, r) == sum(l, r));
		} else apply(l, r);
		assert(tree.size() == n && tree.all_prod() == sum(0, n));
		if (i % 163 == 0) {
			auto copy = tree;
			Tree moved(std::move(copy));
			assert(moved.to_vector() == a && copy.empty());
			copy.insert(0, T(7));
			assert(copy.get(0) == T(7));
			copy = std::move(moved);
			assert(moved.empty() && copy.to_vector() == a);
			moved = copy;
			assert(moved.to_vector() == a);
		}
	}
	assert(tree.to_vector() == a);
	while (n) {
		int p = rng() % n;
		assert(tree.erase(p) == a[p]);
		a.erase(a.begin() + p);
		--n;
	}
	assert(tree.empty() && tree.to_vector().empty());
	for (int i = 0; i < 317; ++i) {
		auto x = value();
		int p = rng() % (i + 1);
		tree.insert(p, x);
		a.insert(a.begin() + p, x);
	}
	for (int i = 0; i < 700; ++i) {
		int l = rng() % 315;
		apply(l, l + 2);
		assert(tree.prod(l, 317) == sum(l, 317));
	}
	auto copy = tree;
	tree.reverse(3, 312);
	assert(copy.to_vector() == a);
	std::reverse(a.begin() + 3, a.begin() + 312);
	assert(tree.to_vector() == a);
	tree.clear();
	assert(tree.empty());
	tree.assign(a);
	assert(tree.to_vector() == a);
}

#if defined(__AVX2__) && defined(__x86_64__)
template<class T>
void small_blocks() {
	using A = reversible_treap_detail::AffineSum<T>;
	using F = typename A::F;
	using Leaf = reversible_treap_detail::AffineBlock<T, 32, 127>;
	using Tree = reversible_treap_detail::BlockTreap<T, A::op, A::e, F, A::mapping, F::composition, F::id, Leaf>;
	check<Tree>(1234, 5000);
}
#endif

template<class Tree>
void compact_values(int n) {
	using T = std::uint64_t;
	std::mt19937_64 rng(917330);
	std::vector<T> a(n);
	auto value = [&] { return rng() % 3 ? rng() & 0x7fffffff : 0x7fffffff; };
	std::generate(a.begin(), a.end(), value);
	Tree tree(a);
	for (int round = 0; round < 4; ++round) {
		for (int i = 0; i < 180; ++i) {
			int l = rng() % n, r = rng() % n;
			if (l > r) std::swap(l, r);
			tree.reverse(l, r + 1);
			std::reverse(a.begin() + l, a.begin() + r + 1);
		}
		auto copy = tree;
		auto v = value();
		tree.insert(n / 2, v);
		a.insert(a.begin() + n / 2, v);
		assert(tree.erase(3) == a[3]);
		a.erase(a.begin() + 3);
		copy.set(5, ~T(0));
		assert(copy.get(5) == ~T(0));
		for (int i = 1; i <= 8; ++i)
			assert(tree.prod(i, n - i) == std::accumulate(a.begin() + i, a.end() - i, T(0)));
		assert(tree.all_prod() == std::accumulate(a.begin(), a.end(), T(0)));
	}
	for (int i = 0; i < 1700; ++i) {
		int p = rng() % n;
		auto v = value();
		tree.insert(p, v);
		a.insert(a.begin() + p, v);
		p = rng() % (n + 1);
		assert(tree.erase(p) == a[p]);
		a.erase(a.begin() + p);
		int l = rng() % n, r = l + 1 + rng() % (n - l);
		tree.reverse(l, r);
		std::reverse(a.begin() + l, a.begin() + r);
		assert(tree.prod(l, r) == std::accumulate(a.begin() + l, a.begin() + r, T(0)));
		assert(tree.all_prod() == std::accumulate(a.begin(), a.end(), T(0)));
	}
	for (int i = 0; i < 3; ++i) {
		auto copy = tree;
		auto b = a;
		if (i == 0) {
			copy.apply(1, n, {~T(0), T(1) << 52});
			for (int j = 1; j < n; ++j) b[j] = (T(1) << 52) - b[j];
		} else if (i == 1) {
			copy.set(n / 2, b[n / 2] = 0x80000000);
		} else {
			copy.insert(1, ~T(0));
			b.insert(b.begin() + 1, ~T(0));
		}
		assert(copy.to_vector() == b);
		assert(copy.all_prod() == std::accumulate(b.begin(), b.end(), T(0)));
	}
	assert(tree.to_vector() == a);
	for (int i = n; i > 0; --i) assert(tree.erase(i - 1) == a[i - 1]);
	tree.insert(0, ~T(0));
	assert(tree.get(0) == ~T(0));
}

int main() {
	check<AffineSumTreap<>>(4200, 1800);
	check<AffineSumTreap<std::uint64_t>>(2700, 2400);
	compact_values<AffineSumTreap<std::uint64_t>>(4200);
	check<AffineSumTreap<std::uint16_t>>(273, 600);
	check<AffineSumTreap<StaticModint<17>>>(0, 500);
#if defined(__AVX2__) && defined(__x86_64__)
	small_blocks<mint>();
	small_blocks<StaticModint<15>>();
	small_blocks<StaticModint<(1U << 30) - 1>>();
	small_blocks<std::uint64_t>();
	using A = reversible_treap_detail::AffineSum<std::uint64_t>;
	using F = A::F;
	using B = reversible_treap_detail::WideBlock<32, 127>;
	using Tree = reversible_treap_detail::BlockTreap<std::uint64_t, A::op, A::e, F, A::mapping, F::composition, F::id, B>;
	compact_values<Tree>(1234);
#endif
}
