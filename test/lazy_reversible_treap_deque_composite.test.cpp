#define PROBLEM "https://judge.yosupo.jp/problem/deque_operate_all_composite"
#include "data_structure/lazy_reversible_treap.hpp"
#include "components/fast_io_queries.hpp"

struct Function {
	std::uint64_t value;
	Function(unsigned a = 1, unsigned b = 0) : value(std::uint64_t(b) << 32 | a) {}
	unsigned a() const { return unsigned(value); }
	unsigned b() const { return value >> 32; }
	unsigned operator()(unsigned x) const { return (std::uint64_t(a()) * x + b()) % 998244353; }
};
Function compose(Function f, Function g) { return {unsigned(std::uint64_t(f.a()) * g.a() % 998244353), g(f.b())}; }
Function identity() { return {}; }
Function mapping(int, Function f, int) { return f; }
int composition(int, int) { return 0; }
int id() { return 0; }

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC optimize("O3")
#endif
int main() {
	using Tree = LazyReversibleTreap<Function, compose, identity, int, mapping, composition, id>;
	fast_io_detail::ResidueInput input;
	FastOutput output;
	int q = 0;
	input.read(q);
	std::array<unsigned, 2048> answer;
	unsigned n = 0;
	auto flush = [&] {
		write_unsigned_records<1>(output, n, [&](unsigned i) { return std::array{answer[i]}; });
		n = 0;
	};
	alignas(64) Tree tree;
	tree.reserve(q);
	auto fields = [](unsigned t) { return t < 2 ? 3u : 1u + (t == 4); };
	fast_io_detail::read_short_queries(input, q, fields, [&](const unsigned *p) __attribute__((always_inline)) {
		if (p[0] < 2) tree.push(Tree::End(p[0]), {p[1], p[2]});
		else if (p[0] < 4) tree.pop(Tree::End(p[0] - 2));
		else {
			answer[n++] = tree.eval(p[1]);
			if (n == answer.size()) flush();
		}
	});
	flush();
}
