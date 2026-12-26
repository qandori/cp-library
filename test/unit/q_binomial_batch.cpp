#include "math/q_binomial_batch.hpp"
#include <array>
#include <cassert>
#include <limits>
#include <random>

using U = std::uint32_t;
using W = std::uint64_t;
using Query = std::pair<U, U>;

void check(U p, U q, U limit) {
	QBinomialBatch choose(p, q, limit);
	assert(choose.comb({}).empty());
	std::vector<Query> queries;
	std::vector<U> expected, power(limit + 1, 1), row(limit + 1);
	row[0] = 1;
	for (U i = 1; i <= limit; ++i) power[i] = W(power[i - 1]) * q % p;
	for (U n = 0; n <= limit; ++n) {
		for (U k = n; k; --k) row[k] = (W(row[k]) * power[k] + row[k - 1]) % p;
		for (U k = 0; k <= n + 1; ++k) {
			queries.emplace_back(n, k);
			expected.push_back(k <= n ? row[k] : 0);
		}
	}
	assert(choose.comb(queries) == expected);
	queries.clear();
	expected.clear();
	for (U i = 0; i < 517; ++i) {
		U k = i % 2 ? i % (limit + 1) : std::numeric_limits<U>::max();
		queries.emplace_back(limit, k);
		expected.push_back(k <= limit ? row[k] : 0);
	}
	for (int tail = 0; tail < 8; ++tail) {
		assert(choose.comb(queries) == expected);
		queries.pop_back();
		expected.pop_back();
	}
	bool caught = false;
	try {
		Query invalid[] = { {limit + 1, limit + 2} };
		(void)choose.comb(invalid);
	} catch (const std::out_of_range &) { caught = true; }
	assert(caught);
}

void large(U q, U limit) {
	constexpr U p = 998244353;
	QBinomialBatch choose(p, q, limit);
	QBinomialMod scalar(p, q, limit);
	std::vector<Query> queries;
	std::vector<U> expected;
	std::mt19937 rng(q);
	for (U i = 0; i < 8193; ++i) {
		U n = i < 128 ? limit - i : rng() % (limit + 1);
		U k = rng() % (n + 1);
		for (U x : {k, 0u, n, n + 1, std::numeric_limits<U>::max()}) {
			queries.emplace_back(n, x);
			expected.push_back(scalar(n, x));
		}
	}
	assert(choose.comb(queries) == expected);
}

int main() {
	for (U p : {2u, 3u, 5u, 7u, 11u, 17u, 97u, 257u, 998244353u, 1000000007u, 2147483647u, 4294967291u}) {
		for (U i = 0; i < std::min(p, 20u); ++i) {
			U q = i % 2 ? p - 1 - i / 2 : i / 2;
			check(p, q, 0);
			check(p, q, std::min(170u, p - 1));
		}
	}
	large(3, (1u << 20) + 5);
	large(Barrett32(998244353).pow(3, 476), (1u << 21) + 15);
	for (auto [p, q, n] : {std::array<U, 3>{1, 0, 0}, {7, 7, 6}, {17, 2, 17}, {17, 0, 18}}) {
		bool caught = false;
		try { QBinomialBatch invalid(p, q, n); }
		catch (const std::invalid_argument &) { caught = true; }
		assert(caught);
	}
}
