#define PROBLEM "https://judge.yosupo.jp/problem/range_reverse_range_sum"
#include "../data_structure/affine_sum_treap.hpp"
#include "../components/fast_io_bulk.hpp"
#include <vector>

int main() {
	FastInput input;
	FastOutput output;
	int n = 0, q = 0;
	input.read(n); input.read(q);
	std::vector<std::uint64_t> a(n);
	std::size_t position = 0;
	read_unsigned_records<1>(input, n, [&](std::uint32_t value) { a[position++] = value; });
	AffineSumTreap<std::uint64_t> tree(a);
	read_unsigned_records<3>(input, q, [&](std::uint32_t type, std::uint32_t l, std::uint32_t r) {
		if (type == 0) tree.reverse(l, r);
		else { output.write(tree.prod(l, r)); output.write('\n'); }
	});
}
