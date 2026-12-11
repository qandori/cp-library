#ifndef CP_COMPONENTS_FPS_CONVOLUTION_HPP
#define CP_COMPONENTS_FPS_CONVOLUTION_HPP
#include "fps_blocked.hpp"
#include "fps_output.hpp"
#include "fps_convolution_unbalanced.hpp"
#include "fps_convolution_constant.hpp"
#include <algorithm>
#include <bit>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>
#if CP_GCC_LINUX64
#pragma GCC push_options
#pragma GCC optimize("O3")
_Pragma("GCC target(\"avx2\")")
namespace fps_detail::multiply_detail {
namespace ntt {
namespace kernels = blocked_ntt::kernels;
namespace detail = blocked_ntt::detail;
class Convolution {
	size_t n_, m_, len_;
	blocked_poly::Arena arena_;
	blocked_poly::Transform transform_;
	Word *a_, *b_;
public:
	static int log_length(size_t n, size_t m) {
		if (n == 0 || m == 0 || n > (1u << 23) || m > (1u << 23) || n + m - 1 > (1u << 23)) std::abort();
		return std::max(6, int(std::bit_width(n + m - 2)));
	}
	Convolution(size_t n, size_t m) : Convolution(n, m, nullptr) {}
	Convolution(size_t n, size_t m, Word* borrowed)
		: Convolution(n, m, borrowed, log_length(n, m)) {}
	Convolution(size_t n, size_t m, Word* borrowed, int lg, bool square = false)
		: n_(n), m_(m), len_(size_t(1) << lg),
		  arena_(blocked_poly::Transform::words(lg) + (borrowed ? 0 : blocked_poly::Arena::footprint(len_)) + (square ? 0 : blocked_poly::Arena::footprint(len_))),
		  transform_(arena_, lg), a_(borrowed ? borrowed : arena_.take(len_).data()), b_(square ? a_ : arena_.take(len_).data()) {
		assert(n && m && std::max(n, m) <= len_ && lg <= 23);
	}
	Word* a() { return a_; }
	Word* b() { return b_; }
	const Word* multiply(bool square = false) {
		transform_.forward(ConstWords(b_, m_), 0, Words(b_, len_));
		return finish(blocked_poly::detail::Source(a_, n_, 0), square);
	}
	void multiply(std::span<const mint> a, std::span<const mint> b, blocked_poly::Half output) {
		blocked_poly::detail::mint_forward(transform_, b, Words(b_, len_));
		finish(blocked_poly::detail::MintSource(a), a.data() == b.data() && a.size() == b.size(), output);
	}
private:
	template <class Input>
	const Word* finish(const Input& left, bool square, blocked_poly::Half output = blocked_poly::Half::kBoth) {
		using namespace blocked_poly::detail;
		const Word* roots = transform_.roots();
		const Word* inverse = transform_.inverse_roots();
		const ProductBottom product{roots, inverse, b_};
		const Word scale = kInverseScales[0][std::countr_zero(len_)];
		const Words out(a_, len_);
		if (square) transform_with(out, left, InverseProductBottom{product, b_}, roots, inverse, scale, output);
		else transform_with(out, left, product, roots, inverse, scale, output);
		return a_;
	}
};
}
using Product = ntt::Convolution;
inline void copy_input(const std::vector<mint> &in, Word *out, size_t len) {
	size_t i = 0;
	const auto p = _mm256_set1_epi32(mint::mod());
	for (; i + 8 <= in.size(); i += 8) {
		const auto x = _mm256_loadu_si256(reinterpret_cast<const __m256i *>(in.data() + i));
		_mm256_store_si256(reinterpret_cast<__m256i *>(out + i), _mm256_min_epu32(x, _mm256_sub_epi32(x, p)));
	}
	for (; i < in.size(); ++i) out[i] = std::min(in[i].v, in[i].v - mint::mod());
	std::fill(out + i, out + (i <= len / 2 ? len / 2 : len), 0);
	std::fill(out + len, out + len + 16, 0);
}


inline void copy_input_mint(const std::vector<mint>& in, mint* out) {
	static_assert(sizeof(mint) == sizeof(Word) && std::is_trivially_copyable_v<mint>);
	size_t i = 0;
	const auto p = _mm256_set1_epi32(mint::mod());
	for (; i + 8 <= in.size(); i += 8) {
		__m256i x;
		std::memcpy(&x, in.data() + i, sizeof(x));
		x = _mm256_min_epu32(x, _mm256_sub_epi32(x, p));
		std::memcpy(static_cast<void*>(out + i), &x, sizeof(x));
	}
	for (; i < in.size(); ++i) out[i] = mint::word(std::min(in[i].v, in[i].v - mint::mod()));
}

template <class Plan>
inline std::vector<mint> cyclic_prefix(std::span<const mint> a, std::span<const mint> b, size_t len,
		size_t count, size_t capacity) {
	constexpr size_t alignment = 32;
	const size_t words = len + 16 + alignment / sizeof(mint) - 1;
	std::vector<mint> result;
	prepare_fps_output(result, std::max(words, capacity));
	result.resize(words);
	const auto address = reinterpret_cast<std::uintptr_t>(result.data());
	const size_t offset = ((alignment - (address & (alignment - 1))) & (alignment - 1)) / sizeof(mint);
	mint* const to = result.data() + offset;
	Plan plan(a.size(), b.size(), reinterpret_cast<Word*>(to), std::countr_zero(len), a.data() == b.data() && a.size() == b.size());
	plan.multiply(a, b, count <= len / 2 ? blocked_poly::Half::kLower : blocked_poly::Half::kBoth);
	if (offset) std::memmove(static_cast<void*>(result.data()), to, count * sizeof(mint));
	result.resize(count);
	return result;
}

template <class Plan>
inline std::vector<mint> run_borrowed_as(std::span<const mint> a, std::span<const mint> b) {
	const size_t padded = size_t(1) << Plan::log_length(a.size(), b.size());
	const size_t size = a.size() + b.size() - 1, len = padded / 2;
	if (len < 64 || size > len + len / 4 || std::max(a.size(), b.size()) > len)
		return cyclic_prefix<Plan>(a, b, padded, size, size);
	const size_t excess = size - len;
	auto result = cyclic_prefix<Plan>(a, b, len, len, size);
	result.resize(size);
	std::vector<mint> prefix;
	if (excess * std::uint64_t(excess) > len)
		prefix = cyclic_prefix<Plan>(a.first(excess), b.first(excess), std::max<size_t>(64, std::bit_ceil(2 * excess - 1)), excess, excess);
	else {
		prefix.resize(excess);
		for (size_t i = 0; i < excess; ++i)
			for (size_t j = 0; j <= i; ++j) prefix[i] += a[j] * b[i - j];
	}
	for (size_t i = 0; i < excess; ++i) {
		result[len + i] = mint::word(blocked_poly::mint_scalar(result[i] - prefix[i]));
		result[i] = mint::word(blocked_poly::mint_scalar(prefix[i]));
	}
	return result;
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


inline std::vector<mint> multiply(const std::vector<mint>& a, const std::vector<mint>& b) {
	assert(!a.empty() && !b.empty() && a.size() + b.size() - 1 <= (1 << 23));
	if (constant::fits(a, b)) return constant::multiply(a, b);
	if (unbalanced::fits(a.size(), b.size())) return unbalanced::multiply(a, b);
	return run_borrowed_as<ntt::Convolution>(a, b);
}
}
#pragma GCC pop_options
#endif
#endif
