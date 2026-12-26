#include "math/binomial_mod.hpp"
#include <boost/multiprecision/cpp_int.hpp>
#include <random>

std::uint32_t exact(std::int64_t n, int k, std::uint32_t m) {
	boost::multiprecision::cpp_int x = 1;
	for (int i = 1; i <= k; ++i) x = x * (n - i + 1) / i;
	return (x % m).convert_to<std::uint32_t>();
}

int main() {
	for (unsigned m = 1; m <= 400; ++m) {
		BinomialMod full(m), partial(m, 90);
		assert(full.mod() == m && full.max_n() == INT64_MAX);
		std::vector<unsigned> row(1, 1 % m);
		for (int n = 0; n <= 90; ++n) {
			for (int k = -1; k <= n + 1; ++k) {
				unsigned expected = k < 0 || n < k ? 0 : row[k];
				assert(full(n, k) == expected && partial.comb(n, k) == expected);
			}
			row.push_back(0);
			for (int k = n + 1; k; --k) row[k] = (row[k] + row[k - 1]) % m;
		}
		assert(full(-1, 0) == 0 && full(2, -1) == 0);
	}
	std::mt19937_64 rng(765636);
	for (std::uint32_t m : {1U, 2U, 4U, 8U, 9U, 16U, 27U, 72U, 256U, 729U, 65536U, 510510U, 524288U, 720720U, 999983U}) {
		BinomialMod comb(m);
		for (int trial = 0; trial < 100; ++trial) {
			std::int64_t n = std::int64_t(rng() & INT64_MAX);
			int k = rng() % 80;
			assert(comb(n, k) == exact(n, k, m));
			assert(comb(n, k) == comb(n, n - k));
			if (k) assert(comb(n, k) == (std::uint64_t(comb(n - 1, k)) + comb(n - 1, k - 1)) % m);
		}
	}
	for (unsigned m : {3u, 4u, 5u, 7u, 9u, 11u, 25u, 27u, 49u, 81u, 121u, 125u, 127u, 131u, 510510u, 720720u}) {
		BinomialMod small(m, 1024), full(m);
		for (int i = 0; i < 500; ++i) {
			std::int64_t n = i < 50 ? INT64_MAX - i : std::int64_t(rng() & INT64_MAX);
			auto k = std::int64_t(rng() % (std::uint64_t(n) + 1));
			assert(full(n, k) == small(n, k));
			assert(full(n, n & k) == small(n, n & k));
		}
	}
	for (unsigned e = 2; e <= 20; ++e) {
		unsigned m = 1u << e;
		BinomialMod comb(m, 1u << 20);
		for (int k = 1; k <= 64; ++k) {
			auto n = INT64_MAX - (k % 13);
			assert(comb(n, k) == exact(n, k, m));
		}
		for (int i = 0; i < 100; ++i) {
			auto k = std::int64_t(rng() & (INT64_MAX / 2)) + 1;
			assert((comb(INT64_MAX, k) & 1u) == 1);
			assert(comb(INT64_MAX, k) == (comb(INT64_MAX - 1, k - 1) + comb(INT64_MAX - 1, k)) % m);
		}
	}
	for (std::uint32_t m : {1000000007U, 998244353U, 2147483648U, 3221225472U, 3486784401U, 4294967291U, 4294967295U}) {
		BinomialMod comb(m, 250);
		assert(comb.max_n() == 250);
		for (int n = 0; n <= 250; ++n) for (int k = 0; k <= n; ++k) assert(comb(n, k) == exact(n, k, m));
		auto copy = comb;
		assert(copy(250, 100) == comb(250, 100));
		bool caught = false;
		try { comb(251, 1); } catch (const std::out_of_range &) { caught = true; }
		assert(caught && comb(251, -1) == 0);
	}
	for (unsigned m : {1U, 2U, 4U, 9U, 100U}) {
		BinomialMod comb(m, 0);
		assert(comb(0, 0) == 1 % m);
	}
	for (unsigned m : {3U, 32U, 64U, 65U, 385U, 990U, 720720U, 2147483648U, 4294967291U, 4294967295U}) {
		BinomialMod reference(m, 200);
		for (unsigned limit : {0U, 10U, 15U, 31U, 32U, 33U, 63U, 64U, 65U}) {
			BinomialMod comb(m, limit);
			bool full = true;
			for (unsigned q = 2, rest = m; rest > 1; ++q) {
				if (std::uint64_t(q) * q > rest) { full &= rest - 1 <= limit; break; }
				if (rest % q == 0) {
					unsigned power = 1;
					do { power *= q; rest /= q; } while (rest % q == 0);
					full &= power - 1 <= limit;
				}
			}
			assert(comb.max_n() == (full ? INT64_MAX : std::int64_t(limit)));
			for (unsigned n = 0; n <= limit; ++n) for (unsigned k = 0; k <= n; ++k)
				assert(comb(n, k) == reference(n, k));
			if (full) assert(comb(INT64_MAX, 20) == exact(INT64_MAX, 20, m));
			else {
				bool caught = false;
				try { comb(limit + 1, 0); } catch (const std::out_of_range &) { caught = true; }
				assert(caught && comb(limit + 1, -1) == 0);
			}
		}
	}
	for (unsigned m : {2147483647U, 2147483648U, 2147483649U, 4294967291U, 4294967295U}) {
		BinomialMod comb(m, 64);
		for (int k = 0; k <= 64; ++k) assert(comb(64, k) == exact(64, k, m));
	}
	bool caught = false;
	try { BinomialMod invalid(0); } catch (const std::invalid_argument &) { caught = true; }
	assert(caught);
}
