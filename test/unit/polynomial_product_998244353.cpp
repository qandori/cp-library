#include "components/polynomial_product_998244353.hpp"
#include <cassert>
#include <random>

int main() {
#if CP_GCC_LINUX64
	if (!__builtin_cpu_supports("avx2")) return 0;
	using polynomial_detail::small_product::Product;
	std::mt19937 rng(7123);
	for (int trial = 0; trial < 80; ++trial) {
		unsigned n = trial < 32 ? trial : 1 + rng() % 140;
		std::vector<std::vector<unsigned>> input(n);
		Product product(n);
		unsigned scale = trial == 0 ? 1 : rng() % mint::mod();
		std::vector<mint> expected{mint::raw(scale)};
		for (auto &f : input) {
			unsigned d = trial < 32 ? trial : 1 + rng() % (Product::leaf_size - 1);
			f.resize(d + 1);
			for (auto &v : f) {
				v = rng() % mint::mod();
				if (trial % 3 == 1) v = (rng() % 3 + mint::mod() - 1) % mint::mod();
			}
			product.append(f.data(), d);
			std::vector<mint> next(expected.size() + d);
			for (unsigned i = 0; i < expected.size(); ++i)
				for (unsigned j = 0; j <= d; ++j) next[i + j] += expected[i] * mint::raw(f[j]);
			expected.swap(next);
		}
		assert(product.finish(scale) == expected);
	}
#endif
}
