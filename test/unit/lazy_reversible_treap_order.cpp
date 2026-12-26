#include "data_structure/lazy_reversible_treap.hpp"
#include <cassert>
#include <numeric>
#include <random>

struct Function {
	unsigned a, b;
	unsigned operator()(unsigned x) const { return a * x + b; }
	bool operator==(const Function &) const = default;
};
Function compose(Function f, Function g) { return {g.a * f.a, g.a * f.b + g.b}; }
Function identity() { return {1, 0}; }
Function conjugate(bool flip, Function f, int) { return {f.a, flip ? 0u - f.b : f.b}; }
bool xor_op(bool f, bool g) { return f != g; }
bool id() { return false; }
using Tree = LazyReversibleTreap<Function, compose, identity, bool, conjugate, xor_op, id>;

int main() {
	using End = Tree::End;
	std::mt19937 rng(120504);
	Tree tree;
	std::vector<Function> a;
	auto value = [&]() { return Function{unsigned(rng()) | 1u, unsigned(rng())}; };
	auto fold = [&](int l, int r) { return std::accumulate(a.begin() + l, a.begin() + r, identity(), compose); };
	auto verify = [&]() {
		assert(tree.size() == int(a.size()));
		auto product = fold(0, int(a.size()));
		assert(tree.all_prod() == product);
		assert(tree.eval(23u) == product(23));
	};
	auto push = [&](bool back) {
		auto f = value();
		tree.push(back ? End::back : End::front, f);
		a.insert(back ? a.end() : a.begin(), f);
	};
	auto pop = [&](bool back) {
		auto it = back ? a.end() - 1 : a.begin();
		assert(tree.pop(back ? End::back : End::front) == *it);
		a.erase(it);
	};
	for (int mode = 0; mode < 3; ++mode) {
		tree.clear();
		for (int i = 0; i < 2048; ++i) {
			push(mode == 2 ? rng() & 1 : mode);
			verify();
		}
		auto copy = tree;
		Tree moved(std::move(copy));
		assert(copy.empty() && moved.to_vector() == a);
		for (int i = 0; i < 2048; ++i) {
			pop(mode == 2 ? rng() & 1 : !mode);
			verify();
		}
		assert(tree.empty());
	}
	for (int i = 0; i < 2337; ++i) push(rng() & 1);
	for (int i = 0; i < 9500; ++i) {
		int n = tree.size();
		int l = rng() % (n + 1), r = rng() % (n + 1);
		if (l > r) std::swap(l, r);
		if (i % 17 == 0) l = 0, r = n;
		switch (rng() % 10) {
		case 0: push(rng() & 1); break;
		case 1: pop(rng() & 1); break;
		case 2: {
			Function x = value();
			tree.insert(l, x);
			a.insert(a.begin() + l, x);
			break;
		}
		case 3: {
			int p = rng() % n;
			assert(tree.erase(p) == a[p]);
			a.erase(a.begin() + p);
			break;
		}
		case 4:
			tree.apply(l, r, true);
			for (int j = l; j < r; ++j) a[j] = conjugate(true, a[j], 1);
			break;
		case 5: {
			int m = l + rng() % (r - l + 1);
			tree.rotate(l, m, r);
			std::rotate(a.begin() + l, a.begin() + m, a.begin() + r);
			break;
		}
		case 6: {
			int p = rng() % n;
			tree.set(p, a[p] = value());
			break;
		}
		case 7: assert(tree.prod(l, r) == fold(l, r)); break;
		default:
			tree.reverse(l, r);
			std::reverse(a.begin() + l, a.begin() + r);
		}
		verify();
		if (i % 109 == 0) assert(tree.to_vector() == a);
	}
	assert(tree.to_vector() == a);
	tree.assign(a);
	assert(tree.to_vector() == a);
	tree.reverse(0, int(a.size()));
	std::reverse(a.begin(), a.end());
	verify();
}
