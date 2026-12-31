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
	auto check = [&](int d, int count, int extra) {
		Product product(count + extra);
		unsigned scale = mint::mod() - 1;
		std::vector<mint> expected{mint::raw(scale)};
		for (int k = 0; k < count + extra; ++k) {
			int m = k < count ? d : 31 % d;
			unsigned f[Product::leaf_size];
			for (int j = 0; j <= m; ++j) {
				unsigned values[] = {0, 1, mint::mod() - 1, mint::mod() / 2, mint::mod() / 2 + 1};
				f[j] = k % 4 ? values[rng() % 5] : rng() % mint::mod();
			}
			f[m] = mint::mod() - 1;
			product.append(f, m);
			std::vector<mint> next(expected.size() + m);
			for (unsigned i = 0; i < expected.size(); ++i)
				for (int j = 0; j <= m; ++j) next[i + j] += expected[i] * mint::raw(f[j]);
			expected.swap(next);
		}
		assert(product.finish(scale) == expected);
	};
	for (int n : {15, 16, 17, 247, 248, 249, 511, 512, 513}) check(1, n, 0);
	for (int d : {2, 3, 4, 5, 6, 8, 15, 16}) check(d, 8 * (31 / d), 8);
	for (int n : {4095, 4096, 4097}) {
		Product product(n);
		mint coefficient = 1;
		for (int i = 0; i < n; ++i) {
			unsigned f[] = {0, 1 + unsigned(rng() % (mint::mod() - 1))};
			product.append(f, 1);
			coefficient *= mint::raw(f[1]);
		}
		std::vector<mint> expected(n + 1);
		expected[n] = coefficient;
		assert(product.finish() == expected);
	}
#endif
}
