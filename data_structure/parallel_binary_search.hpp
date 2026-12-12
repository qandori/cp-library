#ifndef PARALLEL_BINARY_SEARCH_HPP
#define PARALLEL_BINARY_SEARCH_HPP

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <vector>

template<class Reset, class Apply, class Check>
std::vector<int> parallel_binary_search(int update_count, int query_count, Reset reset, Apply apply, Check check) {
	assert(update_count >= 0 && query_count >= 0);
	std::vector<int> answer(query_count, -1);
	if (!query_count) return answer;
	reset();
	std::vector<int> order;
	order.reserve(query_count);
	for (int id = 0; id < query_count; ++id) {
		if (check(id)) answer[id] = 0;
		else order.push_back(id);
	}
	if (order.empty() || !update_count) return answer;
	for (int i = 0; i < update_count; ++i) apply(i);
	std::size_t kept = 0;
	for (int id : order) if (check(id)) order[kept++] = id;
	order.resize(kept);
	if (order.empty()) return answer;
	if (update_count == 1) {
		for (int id : order) answer[id] = 1;
		return answer;
	}
	struct Group {
		int first, last, low, high;
		int middle() const { return low + (high - low) / 2; }
	};
	std::vector<Group> groups, next;
	groups.reserve(std::min(order.size(), std::size_t(update_count)));
	next.reserve(groups.capacity());
	groups.push_back({0, int(order.size()), 0, update_count});
	std::vector<int> scratch(order.size());
	int time = update_count;
	while (!groups.empty()) {
		if (time > groups.front().middle()) {
			reset();
			time = 0;
		}
		next.clear();
		for (const auto &g : groups) {
			const int middle = g.middle();
			while (time < middle) apply(time++);
			if (g.high - g.low == 2) {
				for (int i = g.first; i < g.last; ++i) {
					int id = order[i];
					answer[id] = check(id) ? middle : g.high;
				}
				continue;
			}
			int left = g.first, right = g.last;
			for (int i = g.first; i < g.last; ++i) {
				int id = order[i];
				if (check(id)) scratch[left++] = id;
				else scratch[--right] = id;
			}
			if (middle == g.low + 1) {
				for (int i = g.first; i < left; ++i) answer[scratch[i]] = middle;
			} else if (left != g.first) next.push_back({g.first, left, g.low, middle});
			if (right != g.last) next.push_back({right, g.last, middle, g.high});
		}
		groups.swap(next);
		order.swap(scratch);
	}
	return answer;
}

#endif
