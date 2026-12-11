#ifndef TREE_HASH_HPP
#define TREE_HASH_HPP

#include "../components/tree_hash_core.hpp"
#include <utility>

namespace tree_hash_detail {
inline void reroot_centroid(const std::vector<std::vector<int>> &graph, Rooting &tree, int root) {
	int previous = -1, new_size = int(graph.size());
	for (int v = root; v >= 0;) {
		int parent = tree.parent[v], old_size = tree.size[v];
		tree.parent[v] = previous;
		tree.height[v] = -1;
		tree.size[v] = new_size;
		new_size = int(graph.size()) - old_size;
		previous = v;
		v = parent;
	}
	int write = int(tree.order.size());
	for (int i = write - 1; i >= 0; --i) {
		int v = tree.order[i];
		if (tree.height[v] >= 0) tree.order[--write] = v;
	}
	for (int v = previous; v >= 0; v = tree.parent[v]) {
		tree.order[--write] = v;
		int height = 0;
		for (int u : graph[v]) if (u != tree.parent[v]) height = std::max(height, tree.height[u] + 1);
		tree.height[v] = height;
	}
}

inline std::pair<int, int> root_at_centroid(const std::vector<std::vector<int>> &graph, Rooting &tree) {
	const int n = static_cast<int>(graph.size());
	int first = 0;
	const int minimum = n / 2 + n % 2;
	if (graph[0].size() <= std::size_t(n / 2)) {
		for (int u : graph[0]) if (tree.size[u] >= minimum) {
			first = u;
			break;
		}
		if (first && tree.size[first] > minimum)
			for (int v = 1; v < n; ++v)
				if (tree.size[v] >= minimum && tree.size[v] < tree.size[first]) first = v;
	}
	int second = tree.size[first] == n / 2 ? tree.parent[first] : -1;
	if (first != 0) reroot_centroid(graph, tree, first);
	return {first, second};
}
}

inline std::array<TreeHashValue, 2> tree_hash(const std::vector<std::vector<int>> &graph,
	std::uint64_t seed = tree_hash_detail::default_seed()) {
	std::array<TreeHashValue, 2> result{};
	if (graph.empty()) return result;
	auto tree = tree_hash_detail::root_tree(graph, 0);
	auto [first, second] = tree_hash_detail::root_at_centroid(graph, tree);
	auto hashes = tree_hash_detail::hashes(graph, tree, seed);
	result[0] = hashes[first];
	if (second == -1) result[1] = result[0];
	else {
		int height = 0;
		for (int u : graph[first]) if (u != second) height = std::max(height, tree.height[u] + 1);
		auto salt = tree_hash_detail::salt_at(height, seed);
		TreeHashValue branch{ {1, 1} };
		for (int u : graph[first]) if (u != second) tree_hash_detail::append(branch, hashes[u], salt);
		salt = tree_hash_detail::salt_at(std::max(tree.height[second], height + 1), seed);
		result[1] = { {1, 1} };
		for (int u : graph[second]) tree_hash_detail::append(result[1], u == first ? branch : hashes[u], salt);
		if (result[1] < result[0]) std::swap(result[0], result[1]);
	}
	return result;
}

template<tree_hash_detail::LabelSequence Labels>
std::array<TreeHashValue, 2> tree_hash(const std::vector<std::vector<int>> &graph, const Labels &labels,
	std::uint64_t seed = tree_hash_detail::default_seed()) {
	assert(labels.size() == graph.size());
	std::array<TreeHashValue, 2> result{};
	if (graph.empty()) return result;
	auto tree = tree_hash_detail::root_tree(graph, 0);
	auto [first, second] = tree_hash_detail::root_at_centroid(graph, tree);
	auto hashes = tree_hash_detail::hashes(tree, labels, seed);
	result[0] = hashes[first];
	if (second == -1) result[1] = result[0];
	else {
		int height = 0;
		for (int u : graph[first]) if (u != second) height = std::max(height, tree.height[u] + 1);
		auto salt = tree_hash_detail::salt_at(height, seed);
		TreeHashValue branch = tree_hash_detail::label_hash<tree_hash_detail::Label<Labels>>(labels[first], seed);
		for (int u : graph[first]) if (u != second) tree_hash_detail::append(branch, hashes[u], salt);
		salt = tree_hash_detail::salt_at(std::max(tree.height[second], height + 1), seed);
		result[1] = tree_hash_detail::label_hash<tree_hash_detail::Label<Labels>>(labels[second], seed);
		for (int u : graph[second]) tree_hash_detail::append(result[1], u == first ? branch : hashes[u], salt);
		if (result[1] < result[0]) std::swap(result[0], result[1]);
	}
	return result;
}

#endif
