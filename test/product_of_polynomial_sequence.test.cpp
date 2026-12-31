#define PROBLEM "https://judge.yosupo.jp/problem/product_of_polynomial_sequence"
#include "../fps/polynomial_product.hpp"
#include "fixtures/fps_bulk_io.hpp"

int main() {
	FastInput in;
	FastOutput out;
	int n = 0;
	in.read(n);
	std::vector<fps> factors;
	factors.reserve(n);
	mint scale = 1;
	for (int i = 0; i < n; ++i) {
		int d = 0;
		in.read(d);
		if (d == 0) {
			int x = 0;
			in.read(x);
			scale *= x;
		} else factors.push_back(read_fps(in, d + 1));
	}
	if (scale != 1) factors.push_back(fps{scale});
	write_fps(out, polynomial_product(std::move(factors)));
}
