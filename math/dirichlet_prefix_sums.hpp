#ifndef DIRICHLET_PREFIX_SUMS_HPP
#define DIRICHLET_PREFIX_SUMS_HPP

#include "../components/floor_quotients.hpp"
#include "../components/dirichlet_mint.hpp"
#include "mint.hpp"
#include <algorithm>
#include "../components/assert.hpp"
#include <cstddef>
#include <cstdint>
#include <type_traits>
#include <vector>

template <class T>
class DirichletPrefixSums {
	using U = std::uint64_t;
	using Table = std::vector<T>;
	FloorQuotientRange points;
	struct Pair {
		T f, g;
	};
	struct Accumulator {
		std::conditional_t<std::is_same_v<T, mint>, __uint128_t, T> sum{};
		void add(Pair a, Pair b) {
			if constexpr (std::is_same_v<T, mint>) sum += U(a.f.v) * b.g.v + U(a.g.v) * b.f.v;
			else sum += a.f * b.g + a.g * b.f;
		}
		T value() const {
			if constexpr (std::is_same_v<T, mint>) return mint::word(mint::reduce(U(sum % mint::mod())));
			else return sum;
		}
	};

	template <bool Inverse, bool Fast>
	Table compute(const Table& f, const Table& other) const {
		if (size() == 0) return {};
		const U n = max_n(), root = points.root(), large = points.large_size();
		Table result(size());
		const Table& g = Inverse ? result : other;
		T inv = T(0);
		if constexpr (Inverse) inv = T(1) / f[0];
		std::vector<Pair> weight(root + 1), prefix(root + 1);
		for (U i = 1; i <= root; ++i) {
			weight[i].f = f[i - 1] - prefix[i - 1].f;
			prefix[i].f = f[i - 1];
		}
		for (U i = 1; i <= root; ++i) {
			T b;
			if constexpr (Inverse) b = i == 1 ? inv : (T(0) - result[i - 1]) * inv;
			else b = g[i - 1] - prefix[i - 1].g;
			weight[i].g = b;
			if constexpr (Inverse) result[i - 1] = b;
			else result[i - 1] += b * weight[1].f;
			for (U k = i + i, j = 2; k <= root; k += i, ++j) result[k - 1] += b * weight[j].f;
			if (i > 1) result[i - 1] += result[i - 2];
			prefix[i].g = g[i - 1];
		}

		std::vector<U> reciprocal;
		if constexpr (Fast) {
			reciprocal.resize(root + 1);
			for (U i = 2; i <= root; ++i) reciprocal[i] = UINT64_MAX / i + 1;
		}
		auto divide = [&](U x, U i) -> U {
			if constexpr (Fast) return U((__uint128_t(x) * reciprocal[i]) >> 64);
			else return x / i;
		};

		std::vector<Accumulator> delta(large + 1);
		T running = T(0);
		for (U i = 2; i <= root; ++i) {
			const U m = n / i, r = floor_quotient_detail::square_root(m);
			if (i > r) break;
			const U end = m / (r + 1);
			if (end >= large) continue;
			const Pair a = weight[i];
			auto row = [&](U h) {
				return a.f * (prefix[h].g - prefix[i - 1].g) + a.g * (prefix[h].f - prefix[i].f);
			};
			result[size() - end] -= row(r);
			const U fixed = root / i;
			if (fixed >= i) running += row(fixed);
			else result[size() - m / i] += a.f * a.g;
			for (U j = std::max(i, fixed) + 1; j <= r; ++j) delta[divide(m, j)].add(a, weight[j]);
		}
		for (U d = large; d; --d) {
			const U x = n / d, end = std::min(floor_quotient_detail::square_root(x), x / (d + 1));
			const U first = std::min(end, large / d), k = size() - d;
			running += delta[d].value() + result[k];
			Accumulator sum;
			for (U i = 2; i <= first; ++i) {
				const U j = size() - i * d;
				sum.add(weight[i], {f[j], g[j]});
			}
			for (U i = first + 1; i <= end; ++i) sum.add(weight[i], prefix[divide(x, i)]);
			T value = running + sum.value() + f[k] * weight[1].g - prefix[end].f * prefix[end].g;
			if constexpr (Inverse) result[k] = (T(1) - value) * inv;
			else result[k] = value + g[k] * weight[1].f;
		}
		return result;
	}
	template <bool Inverse>
	Table run(const Table& f, const Table& g) const {
		assert(f.size() == size() && g.size() == size());
#if defined(__AVX2__) && defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
		if constexpr (std::is_same_v<T, mint>)
			if (max_n() != 0 && max_n() <= (U(1) << 40)) return dirichlet_detail::Products::run<Inverse>(points, f, g);
#endif
		if (max_n() <= (U(1) << 42)) return compute<Inverse, true>(f, g);
		return compute<Inverse, false>(f, g);
	}

  public:
	explicit DirichletPrefixSums(std::uint64_t n = 0) : points(n) {}
	std::uint64_t max_n() const { return points.max_n(); }
	std::size_t size() const { return points.size(); }
	FloorQuotientRange quotients() const { return points; }
	std::size_t index(std::uint64_t x) const {
		assert(x > 0 && x <= max_n() && max_n() / (max_n() / x) == x);
		return x <= points.root() ? x - 1 : size() - max_n() / x;
	}
	std::vector<T> convolution(const std::vector<T>& f, const std::vector<T>& g) const { return run<false>(f, g); }
	std::vector<T> inverse(const std::vector<T>& f) const { return run<true>(f, f); }
};

#endif
