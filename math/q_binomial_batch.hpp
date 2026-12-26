#ifndef CP_Q_BINOMIAL_BATCH_HPP
#define CP_Q_BINOMIAL_BATCH_HPP

#include "prime_binomial_batch.hpp"
#include "q_binomial_mod.hpp"
#include "../components/q_factorial_batch.hpp"
#include <algorithm>
#include <cstdint>
#include <optional>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

class QBinomialBatch {
	using U = std::uint32_t;
	using W = std::uint64_t;
	using Query = std::pair<U, U>;
	U limit, base;
	std::optional<PrimeBinomialBatch> ordinary;
	std::optional<QBinomialMod> scalar;
#if CP_GNU_X86 && defined(__AVX2__)
	U order = 0;
	std::optional<binomial_batch_detail::QTable> low;
	void run(const Query *src, U *out, std::size_t size) const {
		if (!ordinary) return low->solve(src, out, size);
		std::vector<Query> small(size), hi(size);
		U recip = U((W(1) << 32) / order);
		auto divrem = [&](U i) {
			U a = (W(i) * recip) >> 32, r = i - a * order;
			if (r >= order) {
				r -= order;
				++a;
			}
			return Query{a, r};
		};
		for (std::size_t i = 0; i < size; i++) {
			auto [n, k] = src[i];
			auto [a, b] = divrem(n);
			auto [c, e] = divrem(k);
			hi[i] = {a, c};
			small[i] = {b, e};
		}
		auto high = ordinary->comb(hi);
		low->solve(small.data(), out, size);
		for (std::size_t i = 0; i < size; i++) out[i] = low->mul(low->mul(out[i], high[i]), low->r2);
	}
#endif

  public:
	QBinomialBatch(U prime, U q, U max_n) : limit(max_n), base(q) {
		if (prime < 2 || q >= prime || max_n >= prime) throw std::invalid_argument("QBinomialBatch parameters");
		if (!q || !max_n) return;
		if (q == 1) {
			ordinary.emplace(prime, max_n);
			return;
		}
#if CP_GNU_X86 && defined(__AVX2__)
		if (prime < (1u << 30)) {
			order = binomial_batch_detail::QTable::period(prime, q, max_n);
			low.emplace(prime, q, std::min(order - 1, max_n));
			if (order <= max_n) ordinary.emplace(prime, max_n / order);
			return;
		}
#endif
		scalar.emplace(prime, q, max_n);
	}
	[[nodiscard]] std::vector<U> comb(std::span<const Query> queries) const {
		if (base == 1 && limit) return ordinary->comb(queries);
		U maximum = 0;
		for (const auto &q : queries) maximum = std::max(maximum, q.first);
		if (maximum > limit) throw std::out_of_range("QBinomialBatch n");
		std::vector<U> values(queries.size());
		if (!base || !limit) {
			for (std::size_t i = 0; i < queries.size(); ++i) values[i] = queries[i].first >= queries[i].second;
			return values;
		}
#if CP_GNU_X86 && defined(__AVX2__)
		if (low) {
			if (!binomial_batch_detail::Ring::compact(
			        queries.data(), values.data(), queries.size(),
			        [&](const auto *src, auto *dst, std::size_t count) { run(src, dst, count); }))
				run(queries.data(), values.data(), queries.size());
			return values;
		}
#endif
		for (std::size_t i = 0; i < queries.size(); ++i)
			values[i] = scalar->comb(queries[i].first, queries[i].second);
		return values;
	}
};

#endif
