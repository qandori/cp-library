#include "math/factorial_mod_batch.hpp"
#include "math/factorial_mod.hpp"
#include <cassert>
#include <limits>
#include <random>

int main() {
	using U = std::uint32_t;
	constexpr U p = 998244353, step = factorial_mod_batch_detail::stride;
	auto check = [](const std::vector<U> &a) {
		auto result = factorial_mod_batch(a);
		assert(result.size() == a.size());
		for (std::size_t i = 0; i < a.size(); ++i) {
			U expected = factorial_mod(a[i]).val();
			assert(result[i] == expected);
			assert(factorial_mod_batch_detail::scalar(a[i]) == expected);
		}
	};

	check({});
	std::vector<U> values{0, 1, p - 1, p, p + 1, std::numeric_limits<U>::max(), 0, 1};
	for (int i = 0; i < 8; ++i) {
		check(values);
		values.pop_back();
	}
	constexpr U divisions = 196608, blocks = divisions / 2;
	auto point = [](U k) { return U(std::uint64_t(k) * p / divisions); };
	for (U k : {1u,     2u,     3u,     4u,     7u,     8u,          9u,         16u,        24u,        27u,
	            31u,    32u,    33u,    63u,    64u,    65u,         81u,        512u,       514u,       32767u,
	            32768u, 32769u, 65535u, 65536u, 65537u, blocks - 32, blocks - 8, blocks - 2, blocks - 1, blocks}) {
		U center = point(k), mid = (point(k) + point(k + 1)) / 2;
		for (U d : {0u, 1u, 7u, 8u, 15u, 16u, mid - center - 1, mid - center, mid - center + 1, mid - center + 2}) {
			for (U n : {center - d, center + d}) {
				values.push_back(n);
				values.push_back(p - 1 - n);
			}
		}
	}
	std::mt19937 rng(98436);
	for (int i = 0; i < 257; ++i) values.push_back(rng() % p);
	check(values);
	auto repeated = values;
	while (repeated.size() < 8192) repeated.insert(repeated.end(), values.begin(), values.end());
	auto all = factorial_mod_batch(repeated);
	auto part = factorial_mod_batch(values);
	for (std::size_t i = 0; i < all.size(); ++i) assert(all[i] == part[i % part.size()]);

	std::vector<U> small(2 * step + 1);
	for (U i = 0; i < small.size(); ++i) small[i] = i;
	auto result = factorial_mod_batch(small);
	std::uint64_t f = 1;
	for (U i = 0; i < small.size(); ++i) {
		if (i) f = f * i % p;
		assert(result[i] == f);
	}
	std::vector<U> large((1 << 17) + 11);
	for (U i = 0; i < large.size(); ++i) large[i] = i % 3 == 0 ? p : i % 3 == 1 ? p - 1 : 1;
	result = factorial_mod_batch(large);
	for (U i = 0; i < large.size(); ++i) assert(result[i] == large[i] % p);
}
