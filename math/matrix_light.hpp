#ifndef MATRIX_LIGHT_HPP
#define MATRIX_LIGHT_HPP

#define CP_MATRIX_LIGHT_API 1
#include "../components/matrix_core.hpp"

namespace matrix_detail {
template <class T>
struct PlainMatrixArithmetic {
	static constexpr bool modular = false;
	template <class F>
	static auto field(std::vector<T> &a, F &&f) {
		static_assert(!integer<T>);
		return f.template operator()<Field<T>>(a);
	}
	static std::vector<T> multiply(const std::vector<T> &a, const std::vector<T> &b, int n, int inner, int m) {
		if constexpr (std::is_same_v<T, mint_detail::Mint>) if (m >= 8 && inner >= 4) {
			constexpr std::uint64_t residue = (std::uint64_t(1) << 32) % T::mod();
			constexpr std::uint64_t limit = 2 * T::mod() - 1;
			static_assert(4 * limit * limit <= UINT64_MAX - UINT32_MAX * (residue + 1));
			static_assert(residue + 1 < T::mod());
			std::vector<T> c(std::size_t(n) * m);
			for (int i = 0; i < n; ++i) for (int j = 0; j < m;) {
				int width = std::min(32, m - j);
				std::uint64_t sums[32]{};
				for (int k = 0; k < inner;) {
					int end = k + std::min(4, inner - k);
					for (; k < end; ++k) {
						std::uint64_t x = a[std::size_t(i) * inner + k].v;
						const T *row = b.data() + std::size_t(k) * m + j;
						for (int t = 0; t < width; ++t) sums[t] += x * row[t].v;
					}
					for (int t = 0; t < width; ++t) sums[t] = (sums[t] >> 32) * residue + std::uint32_t(sums[t]);
				}
				for (int t = 0; t < width; ++t) c[std::size_t(i) * m + j + t] = T::word(T::reduce(sums[t]));
				j += width;
			}
			return c;
		}
		return basic_multiply(a, b, n, inner, m);
	}
	static std::optional<std::vector<T>> power(const std::vector<T> &, int, std::uint64_t) { return std::nullopt; }
};
}

template <class T>
using LightMatrix = Matrix<T, matrix_detail::PlainMatrixArithmetic<T>>;

#endif
