#include "math/dirichlet_prefix_sums.hpp"
#include "math/modint.hpp"
#include <cassert>
#include <cstdint>
#include <random>
#include <vector>

template <class T>
void compare(int n, std::mt19937& random, T first) {
	DirichletPrefixSums<T> sums(n);
	assert(sums.max_n() == std::uint64_t(n));
	std::vector<T> f(n + 1), g(n + 1), h(n + 1), inv(n + 1);
	f[1] = first;
	inv[1] = T(1) / f[1];
	for (int i = 1; i <= n; ++i) {
		if (i > 1) f[i] = T(random());
		g[i] = T(random());
		for (int j = 1; j <= i; ++j)
			if (i % j == 0) {
				h[i] += f[j] * g[i / j];
				if (j > 1) inv[i] -= f[j] * inv[i / j] * inv[1];
			}
	}
	auto table = [&](std::vector<T>& values) {
		for (int i = 1; i <= n; ++i) values[i] += values[i - 1];
		std::vector<T> result;
		for (int i = 1; i <= n; ++i)
			if (n / (n / i) == i) {
				assert(sums.index(i) == result.size());
				assert(sums.quotients()[result.size()] == std::uint64_t(i));
				result.push_back(values[i]);
			}
		assert(result.size() == sums.size());
		return result;
	};
	const auto a = table(f), b = table(g);
	assert(sums.convolution(a, b) == table(h));
	assert(sums.inverse(a) == table(inv));
}

void compare_tables(std::uint64_t n, std::mt19937 &random) {
	using Other = StaticModint<mint::mod()>;
	DirichletPrefixSums<mint> sums(n);
	DirichletPrefixSums<Other> reference(n);
	std::vector<mint> f(sums.size()), g(f.size());
	std::vector<Other> a(f.size()), b(f.size());
	for (std::size_t i = 0; i < f.size(); ++i) {
		unsigned x = i % 5 ? random() % mint::mod() : mint::mod() - 1;
		unsigned y = i % 7 ? random() % mint::mod() : 0;
		f[i] = mint::raw(x) + mint::word(mint::mod());
		g[i] = mint::raw(y);
		a[i] = x;
		b[i] = y;
	}
	auto check = [&](const auto &actual, const auto &expected) {
		assert(actual.size() == expected.size());
		for (std::size_t i = 0; i < actual.size(); ++i) assert(actual[i].val() == expected[i].val());
	};
	check(sums.convolution(f, g), reference.convolution(a, b));
	check(sums.inverse(f), reference.inverse(a));
	check(sums.convolution(f, f), reference.convolution(a, a));
}

int main() {
	const DirichletPrefixSums<mint> empty;
	assert(empty.size() == 0 && empty.quotients().empty());
	assert(empty.convolution({}, {}).empty() && empty.inverse({}).empty());
	std::mt19937 random(253);
	for (int n = 1; n <= 250; ++n) {
		compare(n, random, mint::raw(1 + random() % (mint::mod() - 1)));
		compare(n, random, StaticModint<12>(5));
	}
	for (std::uint64_t n : {16383ULL, 16384ULL, 16385ULL, 65535ULL, 65536ULL, 65537ULL,
							1404ULL * 1404, 1405ULL * 1405, 4096ULL * 4097 - 1, 4096ULL * 4097,
							8193ULL * 8194 - 1, 8193ULL * 8194, 12288ULL * 12289, 12289ULL * 12290,
							16384ULL * 16385 - 1, 16384ULL * 16385, 16385ULL * 16386,
							1000000007ULL, 32769ULL * 32770, 46000ULL * 46000 - 1,
							46000ULL * 46000, 65537ULL * 65538}) compare_tables(n, random);
	DirichletPrefixSums<long long> sums(10);
	const std::vector<long long> one{1, 2, 3, 5, 10}, divisors{1, 3, 5, 10, 27}, mobius{1, 0, -1, -2, -1};
	assert(sums.convolution(one, one) == divisors);
	assert(sums.inverse(one) == mobius);
	for (std::uint64_t n : {999983ULL, 1000000ULL, 1000001ULL, 1048576ULL}) {
		DirichletPrefixSums<mint> layout(n);
		std::vector<mint> a(layout.size());
		for (auto& v : a) v = mint::raw(random() % mint::mod());
		a[0] = -1;
		const auto b = layout.inverse(a);
		assert(layout.convolution(a, b) == std::vector<mint>(a.size(), mint(1)));
		assert(layout.inverse(b) == a);
	}
}
