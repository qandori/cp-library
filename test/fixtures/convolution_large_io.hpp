#ifndef TEST_CONVOLUTION_LARGE_IO_HPP
#define TEST_CONVOLUTION_LARGE_IO_HPP
#include "convolution/convolution_large.hpp"
#include "convolution_input.hpp"
#include "components/fast_io_residues.hpp"

#if CP_GCC_LINUX64
namespace convolution_large_io {
#pragma GCC push_options
_Pragma("GCC target(\"avx2\")")
#pragma GCC optimize("O3")
inline void write(FastOutput &out, unsigned *a, unsigned n) {
	constexpr unsigned block = 16384;
	std::fill(a + n, a + ((n + 15) & ~15u), 0);
	alignas(64) char text[10 * block];
	for (unsigned i = 0; i < n; i += block) {
		auto k = std::min(block, n - i);
		fps_io_fields::detail::format(text, a + i, (k + 15) & ~15u, fps_io_fields::detail::kConstants);
		if (i + k == n) text[10 * k - 1] = '\n';
		fast_io_detail::BulkOutput::write(out, {text, 10 * k});
	}
}
#pragma GCC pop_options
inline bool run() {
	convolution_io::Input input;
	if (!input.header()) return false;
	const unsigned n = input.n, m = input.m;
	const ntt_mod_detail::ConvolutionShape shape(std::min(n, m), std::max(n, m));
	if (std::min(n, m) <= ntt_mod_detail::naive_limit || (shape.blocked ? shape.length : shape.n) < (1 << 19) ||
	    !ntt_mod_detail::large998::enabled(shape)) return false;
	auto words = shape.blocked ? (shape.length + 15) & ~std::size_t(15) : shape.n;
	auto x = fps_detail::allocate_fps_words(words);
	auto y = fps_detail::allocate_fps_words(shape.n);
	auto left = x.get(), right = y.get();
	if (shape.blocked && n < m) std::swap(left, right);
	if (!input.read(left, right)) return false;
	if (shape.blocked)
		ntt_mod_detail::large998::multiply_blocks(x.get(), y.get(), std::max(n, m), std::min(n, m), shape);
	else ntt_mod_detail::large998::multiply(x.get(), y.get(), n, m, shape.n);
	y.reset();
	FastOutput out;
	write(out, x.get(), shape.length);
	return true;
}
}
#endif
#endif
