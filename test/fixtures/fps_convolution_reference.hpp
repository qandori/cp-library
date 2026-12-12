#ifndef TEST_FPS_CONVOLUTION_REFERENCE_HPP
#define TEST_FPS_CONVOLUTION_REFERENCE_HPP

#include "components/fps_convolution.hpp"

#if CP_GCC_LINUX64
namespace fps_detail::multiply_detail {
inline void copy_input_mint(const std::vector<mint>& in, mint* out) {
	for (size_t i = 0; i < in.size(); ++i) out[i] = mint::word(constant::canonical(in[i]));
}

inline void copy_input(const std::vector<mint>& in, Word* out, size_t len) {
	for (size_t i = 0; i < in.size(); ++i) out[i] = constant::canonical(in[i]);
	std::fill(out + in.size(), out + len + 16, 0);
}

template <class Plan>
inline std::vector<mint> run(const std::vector<mint> &a, const std::vector<mint> &b) {
	Plan plan(a.size(), b.size());
	const auto len = size_t(1) << std::max(6, int(std::bit_width(a.size() + b.size() - 2)));
	copy_input(a, plan.a(), len);
	copy_input(b, plan.b(), len);
	const auto *p = plan.multiply();
	std::vector<mint> result;
	const size_t size = a.size() + b.size() - 1;
	prepare_fps_output(result, size);
	append_fps_words<true>(result, p, size);
	return result;
}
}
#endif

#endif
