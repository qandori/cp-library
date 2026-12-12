#ifndef WEIGHTED_LIS_HPP
#define WEIGHTED_LIS_HPP

#include "../components/radix_sort.hpp"
#include <algorithm>
#include <cassert>
#include <concepts>
#include <cstddef>
#include <functional>
#include <iterator>
#include <limits>
#include <numeric>
#pragma push_macro("all")
#undef all
#include <ranges>
#pragma pop_macro("all")
#include <type_traits>
#include <utility>
#include <vector>

namespace weighted_lis_detail {
template <class Range>
concept Sequence = std::ranges::random_access_range<const Range> && std::ranges::sized_range<const Range>;

template <class Weight>
struct Result {
	Weight value{};
	int last = -1;
	std::vector<Weight> values;
	std::vector<int> parent;
};

template <class Iterator, class Compare>
void sort_indices(std::vector<int> &order, Iterator first, Compare &compare) {
	using Key = std::iter_value_t<Iterator>;
	if constexpr (std::integral<Key> && !std::same_as<Key, bool> && sizeof(Key) <= 8 &&
		std::same_as<std::remove_cvref_t<std::iter_reference_t<Iterator>>, Key> &&
		(std::same_as<Compare, std::less<>> || std::same_as<Compare, std::greater<>>)) {
		if (order.size() >= 4096) {
			if (first[order.back()] < first[order.front()]) std::reverse(order.begin(), order.end());
			constexpr int bits = sizeof(Key) <= 2 ? 8 : 11;
			radix_sort_detail::sort_by_key<bits>(order, [&](int i) -> Key { return first[i]; });
			if constexpr (std::same_as<Compare, std::greater<>>) std::reverse(order.begin(), order.end());
			return;
		}
	}
	std::sort(order.begin(), order.end(), [&](int i, int j) { return bool(compare(first[i], first[j])); });
}

template <bool Strict, bool Values, bool Parents, Sequence Range, Sequence Weights, class Compare>
auto scan(const Range &a, const Weights &weights, Compare compare) {
	assert(std::ranges::size(a) == std::ranges::size(weights));
	assert(std::ranges::size(a) <= std::size_t(std::numeric_limits<int>::max()));
	using Weight = std::ranges::range_value_t<const Weights>;
	Result<Weight> result;
	int n = int(std::ranges::size(a));
	if (!n) return result;
	if constexpr (Values) result.values.resize(n);
	if constexpr (Parents) result.parent.resize(n);
	auto first = std::ranges::begin(a);
	auto weight = std::ranges::begin(weights);
	std::vector<int> order;
	if constexpr (Values) {
		order.resize(n);
		std::iota(order.begin(), order.end(), 0);
	} else {
		order.reserve(n);
		for (int i = 0; i < n; ++i) if (Weight{} < weight[i]) order.push_back(i);
		if (order.empty()) return result;
	}
	sort_indices(order, first, compare);
	std::vector<int> ranks(n, -1);
	int count = 0;
	for (int i = 0; i < int(order.size()); ++i) {
		if (i && compare(first[order[i - 1]], first[order[i]])) ++count;
		ranks[order[i]] = count;
	}
	std::vector<Weight> tree(std::size_t(count) + 2);
	std::vector<int> ends;
	if constexpr (Parents) ends.resize(tree.size(), -1);
	for (int i = 0; i < n; ++i) {
		if constexpr (!Values) if (ranks[i] < 0) continue;
		Weight previous{};
		int index = -1;
		for (unsigned r = unsigned(ranks[i]) + !Strict; r; r &= r - 1) {
			if (previous < tree[r]) {
				previous = tree[r];
				if constexpr (Parents) index = ends[r];
			}
		}
		Weight current = previous + weight[i];
		if constexpr (Values) result.values[i] = current;
		else if (result.value < current) result.value = current, result.last = i;
		if constexpr (Parents) result.parent[i] = index;
		if (i + 1 == n) break;
		if constexpr (Values) if (!(previous < current)) continue;
		for (std::size_t r = std::size_t(ranks[i]) + 1; r < tree.size(); r += r & -r) {
			if (!(tree[r] < current)) break;
			tree[r] = current;
			if constexpr (Parents) ends[r] = i;
		}
	}
	return result;
}
}

template <bool Strict = true, weighted_lis_detail::Sequence Range, weighted_lis_detail::Sequence Weights, class Compare = std::less<>>
auto weighted_lis_value(const Range &a, const Weights &weights, Compare compare = {}) {
	return weighted_lis_detail::scan<Strict, false, false>(a, weights, std::move(compare)).value;
}

template <bool Strict = true, weighted_lis_detail::Sequence Range, weighted_lis_detail::Sequence Weights, class Compare = std::less<>>
auto weighted_lis_values(const Range &a, const Weights &weights, Compare compare = {}) {
	return weighted_lis_detail::scan<Strict, true, false>(a, weights, std::move(compare)).values;
}

template <bool Strict = true, weighted_lis_detail::Sequence Range, weighted_lis_detail::Sequence Weights, class Compare = std::less<>>
std::vector<int> weighted_lis(const Range &a, const Weights &weights, Compare compare = {}) {
	auto result = weighted_lis_detail::scan<Strict, false, true>(a, weights, std::move(compare));
	std::vector<int> indices;
	for (int i = result.last; i != -1; i = result.parent[i]) indices.push_back(i);
	std::reverse(indices.begin(), indices.end());
	return indices;
}

#endif
