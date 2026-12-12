#ifndef CHINESE_POSTMAN_DETAIL_HPP
#define CHINESE_POSTMAN_DETAIL_HPP

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>

namespace chinese_postman_detail {
using Weight = std::int64_t;
using Cost = __int128_t;

struct Result { Cost cost; std::vector<int> multiplicity; };
struct Tour { Cost cost; std::vector<int> vertices, edges; };

struct Graph {
	struct Edge { int from, to; Weight weight; };
	static constexpr int edge_limit = std::numeric_limits<int>::max() / 2;
	int n;
	std::vector<Edge> edges;

	explicit Graph(int n) : n(n) { assert(0 <= n && n <= std::numeric_limits<int>::max() - 2); }
	int add_edge(int u, int v, Weight w) {
		assert(0 <= u && u < n && 0 <= v && v < n && w >= 0);
		assert(edges.size() < std::size_t(edge_limit));
		int id = int(edges.size());
		edges.push_back({u, v, w});
		return id;
	}
	std::vector<std::pair<int, int>> endpoints() const {
		std::vector<std::pair<int, int>> ends;
		ends.reserve(edges.size());
		for (auto [u, v, w] : edges) ends.emplace_back(u, v);
		return ends;
	}
	Result base_result() const {
		Result result{0, std::vector<int>(edges.size(), 1)};
		for (const auto &e : edges) result.cost += e.weight;
		return result;
	}
	template<bool Directed>
	std::optional<Tour> tour(Result result, int start) const {
		if (edges.empty()) {
			Tour empty{result.cost, {}, {}};
			if (n) empty.vertices.push_back(start < 0 ? 0 : start);
			return empty;
		}
		auto &remaining = result.multiplicity;
		std::int64_t length = 0;
		for (int count : remaining) length += count;
		if (length > edge_limit) {
			if (start >= 0 && std::none_of(edges.begin(), edges.end(),
				[&](const Edge &e) { return e.from == start || e.to == start; })) return std::nullopt;
			throw std::length_error("Chinese Postman tour is too long");
		}
		std::vector<int> head(n, -1);
		auto next = std::make_unique_for_overwrite<int[]>(edges.size() * (Directed ? 1 : 2));
		for (int id = 0; id < int(edges.size()); ++id) {
			const auto &e = edges[id];
			if constexpr (Directed) next[id] = std::exchange(head[e.from], id);
			else {
				next[2 * id] = std::exchange(head[e.from], 2 * id);
				next[2 * id + 1] = std::exchange(head[e.to], 2 * id + 1);
			}
		}
		if (start < 0) start = int(std::find_if(head.begin(), head.end(), [](int i) { return i >= 0; }) - head.begin());
		if (head[start] < 0) return std::nullopt;
		Tour path{result.cost, std::vector<int>(length + 1), std::vector<int>(length)};
		int top = 0, out = int(length);
		path.vertices[0] = start;
		while (top >= 0) {
			int v = path.vertices[top];
			int &arc = head[v];
			if constexpr (!Directed)
				while (arc >= 0 && !remaining[arc / 2]) arc = next[arc];
			if (arc < 0) {
				path.vertices[out] = v;
				if (top) path.edges[out - 1] = path.edges[top - 1];
				--top;
				--out;
			} else {
				int id = Directed ? arc : arc / 2;
				const auto &e = edges[id];
				path.edges[top] = id;
				path.vertices[++top] = !Directed && (arc & 1) ? e.from : e.to;
				if (!--remaining[id]) arc = next[arc];
			}
		}
		assert(out == -1);
		return path;
	}
};
}

#endif
