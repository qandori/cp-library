#ifndef PERMUTATION_RANK_HPP
#define PERMUTATION_RANK_HPP

#include "../components/radix_sort.hpp"
#include <algorithm>
#include <array>
#include <bit>
#include <cstdint>
#include <functional>
#include <limits>
#include <numeric>
#include <optional>
#pragma push_macro("all")
#undef all
#include <ranges>
#pragma pop_macro("all")
#include <span>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>
#if defined(__BMI2__) && defined(__x86_64__)
#include <immintrin.h>
#endif

namespace permutation_order_detail {
inline constexpr auto factorial = [] {
	std::array<std::uint64_t, 21> result{};
	result[0] = 1;
	for (int i = 1; i <= 20; ++i) result[i] = result[i - 1] * i;
	return result;
}();
class Available {
	std::vector<int> tree;
  public:
	explicit Available(int n) : tree(std::size_t(n) + 1) {
		for (std::size_t i = 1; i < tree.size(); ++i) tree[i] = int(i & -i);
	}
	int prefix(int r) const {
		int result = 0;
		for (; r; r &= r - 1) result += tree[r];
		return result;
	}
	void erase(int p) {
		for (std::size_t i = std::size_t(p) + 1; i < tree.size(); i += i & -i) --tree[i];
	}
	int select(int k) const {
		std::size_t p = 0;
		for (std::size_t step = std::bit_floor(tree.size() - 1); step; step >>= 1)
			if (p + step < tree.size() && tree[p + step] <= k) {
				p += step;
				k -= tree[p];
			}
		return int(p);
	}
};

inline void restore(std::span<int> suffix, int prefix) {
	std::uint64_t available = ~std::uint64_t(0);
	for (int &digit : suffix) {
#if defined(__BMI2__) && defined(__x86_64__)
		digit = std::countr_zero(_pdep_u64(std::uint64_t(1) << digit, available));
#else
		std::uint64_t bits = available;
		for (int k = digit; k; --k) bits &= bits - 1;
		digit = std::countr_zero(bits);
#endif
		available &= ~(std::uint64_t(1) << digit);
		digit += prefix;
	}
}
}

template <class Rank = std::uint64_t>
Rank permutation_rank(std::span<const int> permutation) {
	static_assert(std::numeric_limits<Rank>::is_integer || requires { Rank::mod(); });
	if (permutation.size() > std::size_t(std::numeric_limits<int>::max())) throw std::length_error("permutation_rank");
	int n = int(permutation.size());
	Rank result = 0;
	auto append = [&](int digit, int base) {
		if constexpr (std::numeric_limits<Rank>::is_integer && std::numeric_limits<Rank>::is_bounded) {
			const Rank maximum = std::numeric_limits<Rank>::max();
			if constexpr (std::numeric_limits<Rank>::digits < std::numeric_limits<int>::digits) {
				if (digit > int(maximum) || (result != 0 && base > int(maximum))) throw std::overflow_error("permutation_rank");
				if (base > int(maximum)) { result = Rank(digit); return; }
			}
#if defined(__SIZEOF_INT128__) && (defined(__GNUC__) || defined(__clang__))
			if constexpr ((std::is_integral_v<Rank> && !std::is_same_v<Rank, bool>) ||
				std::is_same_v<Rank, __int128_t> || std::is_same_v<Rank, __uint128_t>) {
				Rank product;
				if (__builtin_mul_overflow(result, base, &product) || __builtin_add_overflow(product, digit, &result))
					throw std::overflow_error("permutation_rank");
				return;
			}
#endif
			if (result != 0 && result > (maximum - digit) / base) throw std::overflow_error("permutation_rank");
		}
		result *= base;
		result += digit;
	};
	if (n <= 64) {
		std::uint64_t remaining = n == 64 ? ~std::uint64_t(0) : (std::uint64_t(1) << n) - 1;
		std::uint64_t seen = 0;
		for (int x : permutation) {
			if (x < 0 || x >= n || (seen & (std::uint64_t(1) << x))) throw std::invalid_argument("permutation_rank");
			seen |= std::uint64_t(1) << x;
		}
		for (int i = 0; i < n; ++i) {
			int x = permutation[i];
			append(std::popcount(remaining & ((std::uint64_t(1) << x) - 1)), n - i);
			remaining ^= std::uint64_t(1) << x;
		}
	} else {
		int first = 0;
		while (first < n && permutation[first] == first) ++first;
		if (first == n) return result;
		permutation_order_detail::Available remaining(n - first);
		std::vector<bool> seen(n - first);
		for (int x : permutation.subspan(first)) {
			if (x < first || x >= n || seen[x - first]) throw std::invalid_argument("permutation_rank");
			seen[x - first] = true;
		}
		for (int i = first; i < n; ++i) {
			int x = permutation[i] - first;
			append(remaining.prefix(x), n - i);
			remaining.erase(x);
		}
	}
	return result;
}

template <class Rank>
std::optional<std::vector<int>> permutation_unrank(int n, Rank rank) {
	static_assert(std::numeric_limits<Rank>::is_integer);
	if (n < 0) throw std::invalid_argument("permutation_unrank");
	if (rank < 0) return std::nullopt;
	if constexpr (std::is_integral_v<Rank> && sizeof(Rank) <= 8) {
		if (n <= 20 && std::uint64_t(rank) >= permutation_order_detail::factorial[n]) return std::nullopt;
		if (!n) return std::vector<int>{};
	}
	using Work = std::conditional_t<std::numeric_limits<Rank>::is_bounded &&
		(std::numeric_limits<Rank>::digits < std::numeric_limits<int>::digits), int, Rank>;
	Work remaining = static_cast<Work>(std::move(rank));
	std::vector<int> result(n);
	int prefix = n;
	for (std::int64_t base = 2; base <= n && remaining != 0; ++base) {
		prefix = n - int(base);
		result[prefix] = int(remaining % base);
		remaining /= base;
	}
	if (remaining != 0) return std::nullopt;
	std::iota(result.begin(), result.begin() + prefix, 0);
	auto suffix = std::span(result).subspan(prefix);
	if (suffix.size() <= 64) {
		permutation_order_detail::restore(suffix, prefix);
		return result;
	}
	permutation_order_detail::Available available(n - prefix);
	for (int &digit : suffix) {
		digit = available.select(digit);
		available.erase(digit);
		digit += prefix;
	}
	return result;
}

namespace permutation_order_detail {
template <class Range>
concept Sequence = std::ranges::random_access_range<const Range> && std::ranges::sized_range<const Range>;

template <class Range>
constexpr bool integer_labels = std::is_integral_v<std::ranges::range_value_t<const Range>> &&
	sizeof(std::ranges::range_value_t<const Range>) <= 8 &&
	std::is_same_v<std::remove_cvref_t<std::ranges::range_reference_t<const Range>>, std::ranges::range_value_t<const Range>>;

template <Sequence Range>
std::vector<int> alphabet_order(const Range &alphabet) {
	if (std::ranges::size(alphabet) > std::size_t(std::numeric_limits<int>::max())) throw std::length_error("permutation alphabet");
	std::vector<int> order(std::ranges::size(alphabet));
	std::iota(order.begin(), order.end(), 0);
	auto first = std::ranges::begin(alphabet);
	if constexpr (integer_labels<Range>)
		radix_sort_detail::sort_by_key<11>(order, [&](int i) { return +first[i]; });
	else std::sort(order.begin(), order.end(), [&](int a, int b) { return std::less<>{}(first[a], first[b]); });
	for (std::size_t i = 1; i < order.size(); ++i)
		if (!std::less<>{}(first[order[i - 1]], first[order[i]])) throw std::invalid_argument("permutation alphabet");
	return order;
}
}

template <class Rank = std::uint64_t, permutation_order_detail::Sequence Permutation, permutation_order_detail::Sequence Alphabet>
	requires std::is_same_v<std::ranges::range_value_t<const Permutation>, std::ranges::range_value_t<const Alphabet>>
Rank permutation_rank(const Permutation &permutation, const Alphabet &alphabet) {
	if (std::ranges::size(permutation) > std::size_t(std::numeric_limits<int>::max())) throw std::length_error("permutation_rank");
	auto order = permutation_order_detail::alphabet_order(alphabet);
	if (std::ranges::size(permutation) != order.size()) throw std::invalid_argument("permutation_rank");
	auto symbols = std::ranges::begin(alphabet);
	auto first = std::ranges::begin(permutation);
	std::vector<int> indices(order.size());
	if constexpr (permutation_order_detail::integer_labels<Permutation> && permutation_order_detail::integer_labels<Alphabet>) {
		auto positions = permutation_order_detail::alphabet_order(permutation);
		for (std::size_t i = 0; i < order.size(); ++i) {
			if (first[positions[i]] != symbols[order[i]]) throw std::invalid_argument("permutation_rank");
			indices[positions[i]] = order[i];
		}
	} else for (std::size_t i = 0; i < order.size(); ++i) {
		auto it = std::lower_bound(order.begin(), order.end(), first[i], [&](int id, const auto &value) { return std::less<>{}(symbols[id], value); });
		if (it == order.end() || std::less<>{}(first[i], symbols[*it])) throw std::invalid_argument("permutation_rank");
		indices[i] = *it;
	}
	return permutation_rank<Rank>(std::span<const int>(indices));
}

template <permutation_order_detail::Sequence Alphabet, class Rank>
auto permutation_unrank(const Alphabet &alphabet, Rank rank)
		-> std::optional<std::vector<std::ranges::range_value_t<const Alphabet>>> {
	permutation_order_detail::alphabet_order(alphabet);
	auto indices = permutation_unrank(int(std::ranges::size(alphabet)), std::move(rank));
	if (!indices) return std::nullopt;
	using T = std::ranges::range_value_t<const Alphabet>;
	std::vector<T> result;
	result.reserve(indices->size());
	auto first = std::ranges::begin(alphabet);
	for (int id : *indices) result.emplace_back(first[id]);
	return result;
}

#endif
