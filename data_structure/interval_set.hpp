#ifndef INTERVAL_SET_HPP
#define INTERVAL_SET_HPP

#include "../components/radix_sort.hpp"
#include "../components/interval_tree.hpp"
#include <algorithm>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <iterator>
#include <limits>
#include <optional>
#include <type_traits>
#include <utility>
#include <vector>

template<class T = std::int64_t, class Size = std::conditional_t<
	std::is_integral_v<T> && sizeof(T) <= 8, std::uint64_t,
	std::conditional_t<std::is_same_v<T, __int128_t>, __uint128_t, T>>>
class IntervalSet {
	static_assert(std::numeric_limits<T>::is_integer && !std::is_same_v<T, bool>);
	static_assert(std::numeric_limits<Size>::is_integer && !std::is_same_v<Size, bool>);
	using Tree = interval_detail::Tree<T, T, Size, false>;
	Tree ranges;

public:
	using coordinate_type = T;
	using size_type = Size;
	using interval_type = std::pair<T, T>;
	using const_iterator = typename Tree::const_iterator;
	using const_reverse_iterator = typename Tree::const_reverse_iterator;

	IntervalSet() = default;
	explicit IntervalSet(std::vector<interval_type> intervals) { assign(std::move(intervals)); }
	IntervalSet(std::initializer_list<interval_type> intervals) { assign(intervals); }
	IntervalSet(const IntervalSet &) = default;
	IntervalSet(IntervalSet &&other) noexcept(std::is_nothrow_constructible_v<Size, int> && std::is_nothrow_swappable_v<Size>) { swap(other); }
	IntervalSet &operator=(IntervalSet other) noexcept(std::is_nothrow_swappable_v<Size>) { swap(other); return *this; }

	void assign(std::vector<interval_type> intervals) {
		if (!std::is_sorted(intervals.begin(), intervals.end()))
			radix_sort_detail::sort_by_key<11>(intervals, [](const auto &p) -> const T& { return p.first; });
		auto out = intervals.begin();
		for (auto it = intervals.begin(); it != intervals.end(); ++it) {
			const auto &[l, r] = *it;
			assert(l <= r);
			if (l == r) continue;
			if (out != intervals.begin() && l <= std::prev(out)->second) {
				if (std::prev(out)->second < r) std::prev(out)->second = r;
			} else {
				if (out != it) *out = std::move(*it);
				++out;
			}
		}
		ranges.assign_sorted(intervals.begin(), out);
	}

	size_type insert(T l, T r) {
		assert(l <= r);
		if (l == r) return 0;
		auto it = ranges.upper_bound(l);
		if (it != ranges.begin() && std::prev(it)->second >= l) --it;
		if (it == ranges.end() || it->first > r) {
			ranges.emplace_hint(it, l, r);
			return Tree::length(l, r);
		}
		if (it->first <= l && r <= it->second) return 0;
		Size before = size();
		auto last = std::next(it);
		if (last != end() && last->first <= r) last = ranges.upper_bound(r);
		T right = (std::max)(r, std::prev(last)->second);
		if (it->first <= l) {
			ranges.erase(std::next(it), last);
			ranges.resize_right(it, right);
		} else ranges.replace(it, last, l, right);
		return size() - before;
	}

	size_type insert(T x) {
		if constexpr (std::numeric_limits<T>::is_bounded) assert(x < (std::numeric_limits<T>::max)());
		return insert(x, static_cast<T>(x + 1));
	}

	size_type erase(T l, T r) {
		assert(l <= r);
		if (l == r) return 0;
		auto it = ranges.upper_bound(l);
		if (it != ranges.begin() && std::prev(it)->second > l) --it;
		if (it == end() || r <= it->first) return 0;
		Size before = size();
		if (it->first < l) {
			if (r < it->second) {
				ranges.cut(it, l, r);
				return before - size();
			}
			ranges.resize_right(it++, l);
		}
		auto last = it;
		if (it != end() && it->first < r) {
			++last;
			if (last != end() && last->first < r) last = ranges.lower_bound(r);
		}
		if (it != last && r < std::prev(last)->second)
			ranges.replace(it, last, r, std::prev(last)->second);
		else ranges.erase(it, last);
		return before - size();
	}

	size_type erase(T x) {
		if constexpr (std::numeric_limits<T>::is_bounded)
			if (x == (std::numeric_limits<T>::max)()) return 0;
		return erase(x, static_cast<T>(x + 1));
	}

	const_iterator find(T x) const {
		auto it = ranges.upper_bound(x);
		if (it == ranges.begin()) return ranges.end();
		--it;
		return x < it->second ? it : ranges.end();
	}
	const_iterator lower_bound(T x) const {
		auto it = ranges.upper_bound(x);
		if (it != ranges.begin() && x < std::prev(it)->second) --it;
		return it;
	}
	bool contains(T x) const { return find(x) != end(); }
	bool contains(T l, T r) const {
		assert(l <= r);
		if (l == r) return true;
		auto it = find(l);
		return it != end() && r <= it->second;
	}
	bool intersects(T l, T r) const {
		assert(l <= r);
		if (l == r) return false;
		auto it = lower_bound(l);
		return it != end() && it->first < r;
	}
	size_type count(T l, T r) const {
		assert(l <= r);
		return ranges.covered_count(l, r);
	}
	std::optional<T> next(T x) const {
		auto it = lower_bound(x);
		if (it == end()) return std::nullopt;
		return (std::max)(x, it->first);
	}
	std::optional<T> prev(T x) const {
		auto it = ranges.upper_bound(x);
		if (it == ranges.begin()) return std::nullopt;
		--it;
		return (std::min)(x, static_cast<T>(it->second - 1));
	}
	T mex(T x = 0) const {
		auto it = find(x);
		return it == end() ? x : it->second;
	}
	std::optional<T> min() const {
		if (empty()) return std::nullopt;
		return begin()->first;
	}
	std::optional<T> max() const {
		if (empty()) return std::nullopt;
		return static_cast<T>(ranges.rbegin()->second - 1);
	}
	size_type size() const { return ranges.covered_size(); }
	std::size_t interval_count() const { return ranges.size(); }
	bool empty() const { return ranges.empty(); }
	const_iterator begin() const { return ranges.begin(); }
	const_iterator end() const { return ranges.end(); }
	const_iterator cbegin() const { return begin(); }
	const_iterator cend() const { return end(); }
	const_reverse_iterator rbegin() const { return ranges.rbegin(); }
	const_reverse_iterator rend() const { return ranges.rend(); }
	const_reverse_iterator crbegin() const { return rbegin(); }
	const_reverse_iterator crend() const { return rend(); }
	void clear() { ranges.clear(); }
	void swap(IntervalSet &other) noexcept(std::is_nothrow_swappable_v<Size>) {
		ranges.swap(other.ranges);
	}
	friend void swap(IntervalSet &a, IntervalSet &b) noexcept(noexcept(a.swap(b))) { a.swap(b); }
};

#endif
