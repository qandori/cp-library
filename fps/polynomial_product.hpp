#ifndef CP_POLYNOMIAL_PRODUCT_HPP
#define CP_POLYNOMIAL_PRODUCT_HPP

#include <bit>
#include <cstddef>
#include <functional>
#include <utility>
#include <vector>

template<class F, class Multiply = std::multiplies<>>
[[nodiscard]] F polynomial_product(std::vector<F> factors, Multiply multiply = {}) {
	using T = typename F::value_type;
	std::size_t degree = 0, shift = 0;
	for (const auto &f : factors) {
		if (f.empty()) return {};
		degree += f.size() - 1;
	}

	T scale = 1;
	std::vector<F> buckets;
	for (auto &f : factors) {
		while (!f.empty() && f.back() == T(0)) f.pop_back();
		if (f.empty()) return F(degree + 1, T(0));
		std::size_t first = 0;
		while (f[first] == T(0)) ++first;
		shift += first;
		if (first + 1 == f.size()) {
			scale *= f[first];
			continue;
		}
		if (first) f.erase(f.begin(), f.begin() + first);
		for (;;) {
			const std::size_t level = std::bit_width(f.size() - 1) - 1;
			if (level >= buckets.size()) buckets.resize(level + 1);
			auto &g = buckets[level];
			if (g.empty()) {
				g.swap(f);
				break;
			}
			f = multiply(g, f);
			F().swap(g);
		}
	}

	F result;
	for (auto &f : buckets) {
		if (f.empty()) continue;
		if (result.empty()) result.swap(f);
		else result = multiply(result, f);
	}
	if (result.empty()) result.push_back(scale);
	else if (scale != T(1)) for (auto &x : result) x *= scale;
	if (shift) result.insert(result.begin(), shift, T(0));
	result.resize(degree + 1);
	return result;
}

#endif
