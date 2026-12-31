#define PROBLEM "https://judge.yosupo.jp/problem/product_of_polynomial_sequence"
#include "fixtures/polynomial_product_io.hpp"
#include "../convolution/convolution_large.hpp"
#include "../fps/polynomial_product.hpp"
#include <optional>

int main() {
	FastOutput out;
	constexpr unsigned max_degree = 500000, max_count = 500000;
	auto buffer = fps_detail::allocate_fps_words(max_degree + 2 * max_count + 16);
	polynomial_product_io::input(buffer.get());
	auto *a = buffer.get() + 1;
	unsigned n = buffer[0], at = 0, scale = 1;
	std::vector<unsigned> large;
#if CP_GCC_LINUX64
	std::optional<polynomial_product_io::Sequence> small;
	if (n >= 1024 && __builtin_cpu_supports("avx2")) {
		small.emplace(n);
		small->ingest(a, n, large);
	} else
#endif
		for (unsigned i = 0; i < n; ++i) {
			auto d = a[at++];
			if (!d) scale = std::uint64_t(scale) * a[at] % mint::mod();
			else
				large.push_back(at);
			at += d + 1;
		}
	using Polynomial = std::vector<mint>;
	std::vector<Polynomial> factors;
#if CP_GCC_LINUX64
	if (small) scale = small->constants();
	if (small && large.size() == 1) {
		const unsigned nlarge = a[large[0] - 1] + 1, m = small->degree + 1;
		auto p = a + large[0];
		if (m == 1) {
			if (scale != 1)
				for (unsigned j = 0; j < nlarge; ++j) p[j] = std::uint64_t(p[j]) * scale % mint::mod();
			fps_detail::write_coefficients_native(out, p, nlarge);
			return 0;
		}
		const ntt_mod_detail::ConvolutionShape shape(m, nlarge);
		if (nlarge >= m && m > ntt_mod_detail::naive_limit && ntt_mod_detail::large998::enabled(shape)) {
			auto x = buffer.get(), y = x + std::bit_ceil(max_degree + 1);
			std::memmove(x, p, sizeof(unsigned) * nlarge);
			small->finish_to(scale, [&](const unsigned *q, unsigned len) { std::copy_n(q, len, y); });
			if (shape.blocked) ntt_mod_detail::large998::multiply_blocks(x, y, nlarge, m, shape);
			else
				ntt_mod_detail::large998::multiply(x, y, nlarge, m, shape.n);
			fps_detail::write_coefficients_native(out, x, nlarge + m - 1);
			return 0;
		}
	}
	if (small && small->degree) {
		if (large.empty()) {
			small->finish_to(scale, [&](const unsigned *p, unsigned len) {
				fps_detail::write_coefficients_native(out, p, len);
			});
			return 0;
		}
		factors.push_back(small->finish(scale));
		scale = 1;
	}
#endif
	for (auto pos : large) {
		auto &f = factors.emplace_back(a[pos - 1] + 1);
		for (unsigned j = 0; j < f.size(); ++j) f[j] = mint::raw(a[pos + j]);
	}
	if (scale != 1) factors.push_back({mint::raw(scale)});
	auto answer = factors.size() == 1 ? std::move(factors[0])
									  : polynomial_product(std::move(factors), [](const auto &x, const auto &y) {
											return convolution_large(x, y);
										});
	fps_detail::write_coefficients(out, answer.data(), answer.size());
}
