#ifndef BINOMIAL_PREFIX_ONLINE_HPP
#define BINOMIAL_PREFIX_ONLINE_HPP

#include "mint_inner_product.hpp"
#include "binomial_prefix_columns.hpp"
#include <memory>
#include <span>
#include <utility>
#include <algorithm>
#include "assert.hpp"
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <type_traits>
#include <vector>

namespace binomial_prefix_detail {
template<class Mint, class Table> class Online {
	Table table_;
#if CP_GNU_X86 && defined(__AVX2__)
	MintColumns columns_;
#endif
	int max_n_ = 0, block_ = 1;
	std::uint64_t reciprocal_ = 0;
	std::vector<Mint> scaled_factorial_, data_;
	int block_index(int i) const { return int((__uint128_t(i) * reciprocal_) >> 63); }
	void check([[maybe_unused]] int n) const { assert(0 <= n && n <= max_n_); }
	static std::size_t offset(int row) { return std::size_t(row) * (std::size_t(row) + 1) / 2; }
	template<bool Reverse> static Mint dot(const Mint* a, const Mint* b, int size) {
		if constexpr (std::is_same_v<Mint, mint>) {
			return mint_detail::inner_product<Reverse>(a, b, size);
		} else {
			Mint sum(0);
			for (int i = 0; i < size; ++i) sum += a[i] * b[Reverse ? -i : i];
			return sum;
		}
	}
	Mint range(int n, int l, int r) const {
		return table_.factorial[n] * dot<true>(table_.inverse_factorial.data() + l, table_.inverse_factorial.data() + n - l, r - l);
	}

  public:
	explicit Online(int max_n = 0, int block_size = 0) { build(max_n, block_size); }
	void build(int max_n, int block_size = 0) {
		assert(max_n >= 0 && block_size >= 0);
		table_.build(max_n);
		max_n_ = max_n;
		block_ = block_size ? block_size : std::max(1, int(std::sqrt(double(max_n) + 1)));
		reciprocal_ = (std::uint64_t(1) << 63) / block_ + 1;
#if CP_GNU_X86 && defined(__AVX2__)
		if constexpr (std::is_same_v<Mint, mint>) {
			if (block_ >= 64 && block_ <= 512 && max_n >= block_ - 1) {
				columns_.build(table_, max_n_, block_);
				scaled_factorial_.clear();
				data_.clear();
				return;
			}
			columns_ = {};
		}
#endif
		if (max_n < 2) { scaled_factorial_.clear(); data_.clear(); return; }
		scaled_factorial_.resize(std::size_t(max_n) + 1);
		Mint inverse_power = table_.power2[max_n].inv() * table_.half;
		for (int i = max_n; i >= 0; --i) {
			scaled_factorial_[i] = table_.factorial[i] * inverse_power;
			inverse_power += inverse_power;
		}
		int rows = max_n / block_;
		data_.resize(offset(rows) + std::size_t(rows) + 1);
		for (int row = 0; row <= rows; ++row) {
			int n = row * block_;
			Mint factor = scaled_factorial_[n] + scaled_factorial_[n], sum(0);
			auto base = offset(row);
			for (int column = 0; column <= row / 2; ++column) {
				int k = column * block_;
				if (column) sum += dot<true>(table_.inverse_factorial.data() + k - block_, table_.inverse_factorial.data() + n - k + block_, block_);
				Mint value = sum * factor;
				data_[base + row - column] = Mint(1) - value;
				data_[base + column] = value + table_.inverse_factorial[k] * table_.inverse_factorial[n - k] * factor;
			}
		}
	}
	int max_n() const { return max_n_; }
	int block_size() const { return block_; }
	std::size_t table_size() const {
#if CP_GNU_X86 && defined(__AVX2__)
		if constexpr (std::is_same_v<Mint, mint>) if (!columns_.dp.empty()) return columns_.dp.size();
#endif
		return data_.size();
	}
	Mint query(int n, std::int64_t k) const {
		check(n);
		if (k <= 0) return Mint(0);
		if (k >= std::int64_t(n) + 1) return table_.power2[n];
#if CP_GNU_X86 && defined(__AVX2__)
		if constexpr (std::is_same_v<Mint, mint>) if (!columns_.dp.empty()) return columns_.query(table_, n, int(k));
#endif
		bool reflect = k > (n + 1) / 2;
		int m = reflect ? n + 1 - int(k) : int(k);
		Mint value(1);
		if (m != 1) {
			if (m == (n + 1) / 2) value = table_.center(n);
			else {
				int row = block_index(n + std::min(block_ / 2, max_n_ - n));
				int column = std::min(block_index(m - 1 + block_ / 2), row);
				int start = row * block_, anchor = column * block_;
				int center = (n + 1) / 2;
				auto distance = std::int64_t(std::abs(n - start)) + std::abs(m - 1 - anchor);
				if (std::min(m - 1, center - m) <= distance) {
					value = m - 1 <= center - m ? Mint(1) + range(n, 1, m) : table_.center(n) - range(n, m, center);
				} else {
					value = data_[offset(row) + column];
					int first = std::min(n, start);
					Mint vertical = table_.inverse_factorial[anchor] * dot<false>(scaled_factorial_.data() + first, table_.inverse_factorial.data() + first - anchor, std::abs(n - start));
					value = (start < n ? value - vertical : value + vertical) * table_.power2[n];
					Mint horizontal = range(n, std::min(m, anchor + 1), std::max(m, anchor + 1));
					value = anchor < m ? value + horizontal : value - horizontal;
				}
			}
		}
		return reflect ? table_.power2[n] - value : value;
	}
	std::vector<Mint> query_batch(std::span<const std::pair<int, int>> queries) const {
		std::vector<Mint> result(queries.size());
		if (!queries.empty() && queries.size() >= std::size_t(max_n_)) {
			const auto [n0, k0] = queries.front();
			if (std::all_of(queries.begin(), queries.end(), [&](auto q) { return q.first == n0; })) {
				check(n0);
				std::vector<Mint> row(std::size_t(n0) + 2);
				for (int k = 0; k <= n0; ++k) row[k + 1] = row[k] + table_.binom(n0, k);
				for (std::size_t i = 0; i < queries.size(); ++i)
					result[i] = row[std::clamp(queries[i].second, 0, n0 + 1)];
				return result;
			}
			if (std::all_of(queries.begin(), queries.end(), [&](auto q) { return q.second == k0; })) {
				std::vector<Mint> column(max_n_ + 1);
				if (k0 > 0) {
					column[0] = Mint(1);
					for (int n = 0; n < max_n_; ++n)
						column[n + 1] = column[n] + column[n] - table_.binom(n, k0 - 1);
				}
				for (std::size_t i = 0; i < queries.size(); ++i) {
					check(queries[i].first);
					result[i] = column[queries[i].first];
				}
				return result;
			}
		}
#if CP_GNU_X86 && defined(__AVX2__)
		if constexpr (std::is_same_v<Mint, mint>) {
			if (!columns_.dp.empty() && queries.size() >= std::size_t(max_n_ >> 8) &&
			    queries.size() <= UINT32_MAX) {
				struct Record {
					int n, k;
					std::uint32_t i;
				};
				constexpr int shift = 8;
				std::vector<std::uint32_t> slot((max_n_ >> shift) + 2);
				for (auto [n, k] : queries) {
					check(n);
					slot[(n >> shift) + 1]++;
				}
				for (std::size_t i = 1; i < slot.size(); i++) slot[i] += slot[i - 1];
				auto order = std::make_unique_for_overwrite<Record[]>(queries.size());
				for (std::uint32_t i = 0; i < queries.size(); i++) {
					auto [n, k] = queries[i];
					order[slot[n >> shift]++] = {n, std::clamp(k, 0, n + 1), i};
				}
				for (std::size_t j = 0; j < queries.size(); j++) {
					if (j + 4 < queries.size()) {
						int x = order[j + 4].n, y = order[j + 4].k;
						int m = std::min(y, x + 1 - y);
						__builtin_prefetch(columns_.f.data() + m);
						__builtin_prefetch(columns_.r.data() + (max_n_ - x + m));
						__builtin_prefetch(columns_.f.data() + (x - m + 1));
					}
					auto [n, k, i] = order[j];
					result[i] = columns_.query(table_, n, k);
				}
				return result;
			}
		}
#endif
		for (std::size_t i = 0; i < queries.size(); i++) result[i] = query(queries[i].first, queries[i].second);
		return result;
	}
	Mint prod(int n, std::int64_t l, std::int64_t r) const {
		check(n);
		assert(l <= r);
		l = std::max<std::int64_t>(l, 0);
		r = std::min<std::int64_t>(r, n + 1);
		if (l >= r) return Mint(0);
		if (l > 0 && r <= n && r - l <= std::min(block_, (n + 1) / 2)) return range(n, int(l), int(r));
		return query(n, r) - query(n, l);
	}
};
}

#endif
