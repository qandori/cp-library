#define PROBLEM "https://judge.yosupo.jp/problem/dynamic_sequence_range_affine_range_sum"
#include "../data_structure/affine_sum_treap.hpp"
#include "../components/fast_io_queries.hpp"
#include "../math/mint.hpp"
#include <vector>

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
