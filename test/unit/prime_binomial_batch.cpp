#include "math/prime_binomial_batch.hpp"
#include <cassert>
#include <limits>
#include <random>

using U = std::uint32_t;
using W = std::uint64_t;
using Query = std::pair<U, U>;

U reference(U p, U n, U k) {
	if (k > n) return 0;
	k = std::min(k, n - k);
	W a = 1, b = 1;
	for (U i = 0; i < k; ++i) {
		a = a * (n - i) % p;
		b = b * (i + 1) % p;
	}
	for (U e = p - 2; e; e /= 2) {
		if (e & 1) a = a * b % p;
		b = b * b % p;
	}
	return a;
}

void check(U prime, U limit) {
	PrimeBinomialBatch batch(prime, limit);
	assert(batch.comb({}).empty());
	std::vector<Query> queries;
	std::vector<U> expected;
	std::vector<U> row{1};
	for (U n = 0; n <= std::min(200u, limit); ++n) {
		for (U k = 0; k <= n + 1; ++k) {
			queries.emplace_back(n, k);
			expected.push_back(k > n ? 0u : row[k]);
		}
		row.push_back(0);
		for (U k = n + 1; k; --k) row[k] = (W(row[k]) + row[k - 1]) % prime;
	}
	assert(batch.comb(queries) == expected);
	std::mt19937 rng(prime);
	queries.clear();
	expected.clear();
	for (U i = 0; i < 257; ++i) {
		U n = i < 48 && i <= limit ? limit - i : rng() % (limit + 1);
		for (U k : {0u, n, n + 1, std::numeric_limits<U>::max(), i % 43, n - std::min(n, i % 43)}) {
			queries.emplace_back(n, k);
			expected.push_back(reference(prime, n, k));
		}
	}
	for (unsigned i = 0; i < 8; ++i) {
		assert(batch.comb(queries) == expected);
		queries.pop_back();
		expected.pop_back();
	}
	queries.assign(263, {limit, UINT32_MAX});
	expected.assign(263, 0);
	assert(batch.comb(queries) == expected);
	for (U i = 0; i < 256; ++i) {
		for (U j = 0; j < 8; ++j) {
			bool valid = i >> j & 1;
			queries[168 + j] = {limit, valid ? limit : UINT32_MAX};
			expected[168 + j] = valid;
		}
		assert(batch.comb(queries) == expected);
	}
	for (U j = 128; j < queries.size(); ++j) {
		U k = std::min(j % 25, limit);
		queries[j] = {limit, k};
		expected[j] = reference(prime, limit, k);
	}
	for (unsigned i = 0; i < 8; ++i) {
		assert(batch.comb(queries) == expected);
		queries.pop_back();
		expected.pop_back();
	}
	bool caught = false;
	try {
		Query q[] = {{limit + 1, 0}};
		(void)batch.comb(q);
	} catch (const std::out_of_range &) { caught = true; }
	assert(caught);
}

int main() {
	for (U p : {2u, 3u, 5u, 7u, 11u, 37u, 67u, 127u, 257u, 10007u}) {
		check(p, 0);
		check(p, p / 3);
		check(p, p - 1);
	}
	check(1048583u, 1048582u);
	check(1048589u, 1048588u);
	for (U p : {998244353u, 1000000007u, 2147483647u, 4294967291u}) check(p, 16007);
	for (auto [p, n] : {Query{0, 0}, Query{1, 0}, Query{3, 3}, Query{17, 30}}) {
		bool caught = false;
		try { PrimeBinomialBatch invalid(p, n); }
		catch (const std::invalid_argument &) { caught = true; }
		assert(caught);
	}
}
