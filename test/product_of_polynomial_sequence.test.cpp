#define PROBLEM "https://judge.yosupo.jp/problem/product_of_polynomial_sequence"
#include "../components/fast_io_bulk.hpp"
#include "../components/fps_write.hpp"
#include "../components/polynomial_product_998244353.hpp"
#include "../convolution/convolution_large.hpp"
#include "../fps/polynomial_product.hpp"
#include <optional>

int main() {
	FastInput in;
	FastOutput out;
	unsigned n = 0;
	in.read(n);
	auto buffer = fps_detail::allocate_fps_words(2 * n + 500000);
	auto *a = buffer.get();
	std::vector<unsigned> large;
	unsigned scale = 1, at = 0, parsed = 0;
#if CP_GCC_LINUX64
	using Product = polynomial_detail::small_product::Product;
	std::optional<Product> small;
	if (n >= 1024 && __builtin_cpu_supports("avx2")) small.emplace(n);
#endif
	for (unsigned i = 0; i < n;) {
		unsigned required = at + 2 * (n - i);
		read_unsigned(in, std::span<unsigned>(a + parsed, required - parsed));
		parsed = required;
		while (i < n && at + 1 < parsed) {
			unsigned d = a[at++];
			if (!d) scale = std::uint64_t(scale) * a[at] % mint::mod();
#if CP_GCC_LINUX64
			else if (small && d < Product::leaf_size) small->append(a + at, d);
#endif
			else large.push_back(at);
			at += d + 1;
			++i;
		}
	}
	if (at > parsed) read_unsigned(in, std::span<unsigned>(a + parsed, at - parsed));

	using Polynomial = std::vector<mint>;
	std::vector<Polynomial> factors;
#if CP_GCC_LINUX64
	if (small && small->degree) {
		factors.push_back(small->finish(scale));
		scale = 1;
	}
#endif
	for (auto pos : large) {
		auto &f = factors.emplace_back(a[pos - 1] + 1);
		for (unsigned j = 0; j < f.size(); ++j) f[j] = mint::raw(a[pos + j]);
	}
	if (scale != 1) factors.push_back({mint::raw(scale)});
	auto answer = factors.size() == 1 ? std::move(factors[0]) :
		polynomial_product(std::move(factors), [](const auto &x, const auto &y) { return convolution_large(x, y); });
	fps_detail::write_coefficients(out, answer.data(), answer.size());
}
