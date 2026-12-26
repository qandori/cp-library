#ifndef WEIGHTED_HEAVY_PATHS_HPP
#define WEIGHTED_HEAVY_PATHS_HPP

#include "assert.hpp"
#include <algorithm>
#include <array>
#include <bit>
#include <limits>
#include <span>
#include <type_traits>
#include <utility>
#include <vector>

namespace weighted_heavy_paths_detail {
template<bool ordered> struct HeavyPaths {
	struct Links { int parent = 0, edge = 0, degree = 0, size = 1; };
	struct Indexed : Links { int heavy = -1; };
	struct Ordered { int parent = 0, edge = 0, size = 1, heavy = -1; };
	using Vertex = std::conditional_t<ordered, Ordered, Indexed>;
	std::vector<Vertex> vertices;
	std::vector<int> order;
	int clusters;

	template<class Edge>
	HeavyPaths(int n, std::span<const Edge> edges) : clusters(n) {
		assert(0 <= n && n <= std::numeric_limits<int>::max() / 2);
		assert(int(edges.size()) == std::max(0, n - 1));
		if (!n) return;
		vertices.resize(n), order.resize(n);
		std::vector<Links> temp(ordered ? n : 0);
		auto& work = [&]() -> auto& {
			if constexpr (ordered) return temp;
			else return vertices;
		}();
		for (int i = 0; i < n - 1; ++i) {
#if defined(__GNUC__) || defined(__clang__)
			if (ordered && i + 10 < n - 1) {
				__builtin_prefetch(&work[edges[i + 10].u], 1);
				__builtin_prefetch(&work[edges[i + 10].v], 1);
			}
#endif
			int u = edges[i].u, v = edges[i].v;
			assert(0 <= u && u < n && 0 <= v && v < n && u != v);
			auto& x = work[u];
			auto& y = work[v];
			x.parent ^= v, y.parent ^= u;
			x.edge ^= i, y.edge ^= i;
			++x.degree, ++y.degree;
		}
		int end = 0;
		for (int v = 1; v < n; ++v) if (work[v].degree == 1) order[end++] = v;
		for (int i = 0; i < n - 1; ++i) {
			assert(i < end);
#if defined(__GNUC__) || defined(__clang__)
			if (ordered && i + 8 < end) __builtin_prefetch(&work[order[i + 8]], 1);
#endif
			int v = order[i];
			auto& x = work[v];
			auto& p = work[x.parent];
			p.parent ^= v, p.edge ^= x.edge;
			p.size += x.size;
			if constexpr (ordered) {
				order[end] = x.parent;
				end += (--p.degree == 1) & (x.parent != 0);
				vertices[i] = {x.parent, x.edge, x.size, -1};
				x.degree = i;
			} else {
				if (p.heavy == -1 || vertices[p.heavy].size < x.size) p.heavy = v;
				if (--p.degree == 1 && x.parent != 0) order[end++] = x.parent;
			}
		}
		order[end] = 0;
		if constexpr (ordered) {
			work[0].degree = n - 1;
			vertices[n - 1] = {-1, -1, n, -1};
			for (int i = 0; i < n - 1; ++i) {
				auto& x = vertices[i];
				x.parent = work[x.parent].degree;
				auto& p = vertices[x.parent];
				if (x.size * 2 > p.size) {
					p.heavy = i;
					++clusters;
				}
			}
		} else {
			vertices[0].parent = vertices[0].edge = -1;
			for (auto& x : vertices) {
				if (x.heavy != -1 && vertices[x.heavy].size * 2 <= x.size) x.heavy = -1;
				clusters += x.heavy != -1;
			}
		}
	}
	bool is_head(int v) const {
		int p = vertices[v].parent;
		return p == -1 || vertices[p].heavy != v;
	}
	template<class Leaf, class Join>
	auto fold(int head, Leaf leaf, Join join) const {
		using Value = decltype(leaf(head));
		struct Item { Value value; int level; };
		std::array<Item, std::numeric_limits<unsigned>::digits + 1> stack;
		stack[0] = {leaf(head), 0};
		int s = 1;
		auto merge = [&] {
			--s;
			stack[s - 1].value = join(stack[s - 1].value, stack[s].value);
		};
		auto center = [&](int v) {
			const auto& x = vertices[v];
			return unsigned(x.size + (x.heavy == -1 ? 0 : vertices[x.heavy].size));
		};
		unsigned last = center(head);
		for (int v = vertices[head].heavy; v != -1; v = vertices[v].heavy) {
			unsigned position = center(v);
			int level = std::bit_width(last ^ position);
			while (s > 1 && stack[s - 1].level < level) merge();
			stack[s++] = {leaf(v), level};
			last = position;
		}
		while (s > 1) merge();
		return stack[0].value;
	}
};
using Layout = HeavyPaths<false>;
using OrderedLayout = HeavyPaths<true>;
}

#endif
