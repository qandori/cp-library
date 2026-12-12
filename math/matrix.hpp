#ifndef MATRIX_HPP
#define MATRIX_HPP

#include "../components/matrix_block_inverse.hpp"
#include "../components/matrix_power.hpp"

namespace matrix_detail {
template <class T>
struct FastMatrixArithmetic : GaussianMatrixArithmetic<T> {
	using GaussianMatrixArithmetic<T>::modular;
	static auto summary(const std::vector<T> &a, int h, int w) requires modular {
		auto b = residues(a);
		auto r = GaussianMatrixArithmetic<T>::template eliminate<ModularField<T>>(b, h, w, w, false, 0);
		return std::pair{T::raw(r.determinant), int(r.pivots.size())};
	}
	template <class Ops>
	static bool hessenberg(std::vector<typename Ops::V> &a, int n, int k, typename Ops::V inverse, std::vector<typename Ops::V> &factors) {
		if constexpr (modular) if (n >= 16) {
			factors.resize(n);
			ModularElimination<Ops>::hessenberg(a, n, k, inverse, factors);
			return true;
		}
		return false;
	}

	static std::vector<T> multiply(const std::vector<T> &a, const std::vector<T> &b, int n, int inner, int m) {
		return matrix_detail::multiply(a, b, n, inner, m);
	}
	static std::optional<std::pair<T, std::vector<T>>> inverse(const std::vector<T> &a, int n, bool adjugate) {
		if constexpr (modular) return block_inverse(a, n, adjugate);
		return std::nullopt;
	}
	static std::optional<std::vector<T>> characteristic(const std::vector<T> &a, int n) {
		if constexpr (small_modint<T>) if constexpr (prime_modulus(T::mod())) {
			if (n >= 32) return FrobeniusPower<T>(a, n).characteristic();
		}
		return std::nullopt;
	}
	static std::optional<std::vector<T>> power(const std::vector<T> &a, int n, std::uint64_t exponent) {
		if constexpr (small_modint<T>) if constexpr (prime_modulus(T::mod())) {
			if (n >= 16 && exponent >= 256) return FrobeniusPower<T>(a, n).run(exponent);
		}
		return std::nullopt;
	}
};
}

#endif
