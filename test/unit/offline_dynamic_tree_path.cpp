#include "tree/offline_dynamic_tree_path.hpp"
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <numeric>
#include <string>
#include <tuple>
#include <utility>
#include <vector>
#include <random>

struct Affine {
	std::uint64_t a, b;
	bool operator==(const Affine &) const = default;
};
Affine compose(Affine u, Affine v) { return {u.a * v.a, u.b * v.a + v.b}; }
Affine unit() { return {1, 0}; }

void trial(std::mt19937 &gen, int n, int count, int mode) {
	std::vector<Affine> a(n);
	auto random = [&] { return Affine{gen() | 1u, gen()}; };
	for (auto &x : a) x = random();
	using Edge = std::pair<int, int>;
	std::vector<Edge> edges;
	std::vector<std::vector<int>> g(n);
	std::vector<int> path(n);
	std::iota(path.begin(), path.end(), 0);
	std::shuffle(path.begin(), path.end(), gen);
	int m = mode == 1 ? std::max(1, 4 * n / 5) : n;
	for (int i = 1; i < n; ++i) {
		int u = path[i], v = path[mode == 2 || i >= m ? gen() % std::min(i, m) : i - 1];
		g[u].push_back(v);
		g[v].push_back(u);
		if (gen() & 1) std::swap(u, v);
		edges.emplace_back(u, v);
	}
	std::shuffle(edges.begin(), edges.end(), gen);
	OfflineDynamicTreePath<Affine, compose, unit> tree(a, edges);
	tree.reserve(count);
	std::vector<Affine> results;
	std::vector<int> parent(n);
	auto walk = [&](int start) {
		std::vector<int> list{start};
		parent[start] = -1;
		for (std::size_t j = 0; j < list.size(); ++j) {
			int u = list[j];
			for (int v : g[u]) if (v != parent[u]) {
				list.push_back(v);
				parent[v] = u;
			}
		}
		return list;
	};
	auto ask = [&](int u, int v) {
		std::ignore = walk(v);
		Affine f = unit();
		for (int i = u; i != -1; i = parent[i]) f = compose(f, a[i]);
		int j = tree.query_prod(u, v);
		assert(j == int(results.size()));
		results.push_back(f);
	};
	for (int i = 0; i < count; ++i) {
		int t = gen() % 5, u = gen() % n, v = gen() % n;
		if (m > 1 && t < 2) {
			int x, y, j = 0;
			if (mode == 2) {
				j = gen() % edges.size();
				std::tie(u, v) = edges[j];
			} else {
				j = gen() % (m - 1) + 1;
				u = path[j - 1], v = path[j];
			}
			std::erase(g[u], v);
			std::erase(g[v], u);
			if (mode == 2) {
				auto l = walk(u), r = walk(v);
				x = l[gen() % l.size()], y = r[gen() % r.size()];
				edges[j] = {x, y};
			} else {
				if (gen() & 1) std::reverse(path.begin(), path.begin() + j);
				if (gen() & 1) std::reverse(path.begin() + j, path.begin() + m);
				x = path[j - 1], y = path[j];
			}
			g[x].push_back(y);
			g[y].push_back(x);
			if (gen() & 1) std::swap(u, v);
			if (gen() & 1) std::swap(x, y);
			tree.relink(u, v, x, y);
		} else if (t == 2) tree.set(u, a[u] = random());
		else ask(u, v);
		if (i == 23) assert(tree.solve() == results);
	}
	for (int i = 0; i < std::min(n, 14); ++i) {
		ask(i, i);
		ask(path[0], path[m - 1]);
		ask(path[m - 1], path[0]);
	}
	assert(tree.solve() == results);
	assert(tree.solve() == results);
}
std::string concat(const std::string &a, const std::string &b) { return a + b; }
std::string empty() { return {}; }
int plus(int a, int b) { return a + b; }
int zero() { return 0; }
bool parity(bool a, bool b) { return a != b; }
bool even() { return false; }

struct Value {
	int x;
	explicit Value(int x) : x(x) {}
};
Value add(Value a, Value b) { return Value(a.x + b.x); }
Value identity() { return Value(0); }

void deep_tree() {
	const int n = 8192;
	std::vector<std::pair<int, int>> edges;
	for (int i = 1; i < n - 1; ++i) edges.emplace_back(i - 1, i);
	edges.emplace_back(n - 1, n / 2);
	OfflineDynamicTreePath<int, plus, zero, true> tree(std::vector<int>(n, 1), edges);
	std::vector<int> expected;
	for (int i = 0; i < 300; ++i) {
		tree.query_prod(0, n - 2);
		expected.push_back(n - 1);
	}
	tree.relink(n - 1, n / 2, 2, n - 1);
	tree.set(2, 6);
	tree.query_prod(n - 1, 0);
	expected.push_back(9);
	assert(tree.solve() == expected);
}

int main() {
	using Strings = OfflineDynamicTreePath<std::string, concat, empty>;
	assert(Strings({}, {}).solve().empty());
	Strings tree({"a", "b", "c"}, { {0, 1}, {1, 2} });
	int a = tree.query_prod(2, 0);
	tree.relink(0, 1, 0, 2);
	tree.set(2, "X");
	int b = tree.query_prod(0, 1);
	auto answer = tree.solve();
	assert(answer[a] == "cba" && answer[b] == "aXb");
	auto copy = tree;
	copy.query_prod(2, 2);
	assert(copy.solve().back() == "X" && tree.solve() == answer);
	OfflineDynamicTreePath<bool, parity, even, true> bits({true, false}, { {0, 1} });
	bits.query_prod(0, 1);
	bits.set(1, true);
	bits.query_prod(0, 1);
	assert(bits.solve() == std::vector<bool>({true, false}));
	OfflineDynamicTreePath<Value, add, identity> nums({Value(4), Value(-1)}, { {0, 1} });
	nums.query_prod(0, 1);
	assert(nums.solve().front().x == 3);
	std::mt19937 g(1532);
	for (int n : {1, 2, 3, 4, 7, 9, 12, 17, 31, 49, 104, 256, 509})
		for (int mode = 0; mode < 3; ++mode) trial(g, n, 400, mode);
	deep_tree();
}
