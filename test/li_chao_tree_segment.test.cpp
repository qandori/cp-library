#define PROBLEM "https://judge.yosupo.jp/problem/segment_add_get_min"
#include "../data_structure/li_chao_tree.hpp"
#include "../components/radix_sort.hpp"
#include <bit>
#include <cstdint>
#include "../components/fast_io.hpp"
#include <utility>
#include <vector>

using namespace std;

int main() {
	FastInput input;
	FastOutput output;
	int n = 0, q = 0;
	input.read(n), input.read(q);
	struct Segment {
		int32_t x[2], a;
		int type = 0;
		int64_t b;
	};
	vector<Segment> segments(n + q);
	vector<uint64_t> points;
	points.reserve(2 * segments.size());
	bool queried = false;
	for (int i = 0; i < n + q; ++i) {
		auto &s = segments[i];
		if (i >= n) input.read(s.type);
		input.read(s.x[0]);
		if (!s.type) input.read(s.x[1]), input.read(s.a), input.read(s.b);
		else queried = true;
		auto endpoint = [&](int j) {
			uint32_t key = uint32_t(s.x[j]) ^ (1U << 31);
			points.push_back((uint64_t(key) << 32) | (4 * i + 2 * s.type + j));
		};
		endpoint(0);
		if (!s.type) endpoint(1);
	}
	if (!queried) return 0;
	stable_radix_sort<11>(points, [](uint64_t x) { return uint32_t(x >> 32); });
	vector<int64_t> xs;
	xs.reserve(q);
	int64_t last = INT64_MIN;
	for (uint64_t point : points) {
		unsigned tag = uint32_t(point);
		int64_t x = bit_cast<int32_t>(uint32_t(point >> 32) ^ (1U << 31));
		segments[tag / 4].x[tag & 1] = int(xs.size()) - (last == x);
		if ((tag & 2) && x != last) xs.push_back(last = x);
	}
	LiChaoTree<int64_t, false, int64_t> tree(std::move(xs));
	for (const auto &s : segments) {
		if (!s.type) tree.add_segment_index(s.x[0], s.x[1], s.a, s.b);
		else {
			auto value = tree.query_index(s.x[0]);
			if (value) output.println(*value);
			else output.write("INFINITY\n");
		}
	}
}
