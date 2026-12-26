#line 1 "test/multiplicative_prefix_sum.test.cpp"
#define PROBLEM "https://judge.yosupo.jp/problem/sum_of_multiplicative_function"
#line 1 "math/multiplicative_prefix_sum.hpp"



#line 1 "components/floor_quotients.hpp"



#line 1 "components/assert.hpp"



#include <cassert>
#ifndef assert
// oj-bundle may omit a repeated <cassert>.
#include <assert.h>
#endif


#line 5 "components/floor_quotients.hpp"
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <iterator>
#include <utility>
#include <vector>

namespace floor_quotient_detail {
inline std::uint64_t square_root(std::uint64_t n) {
	std::uint64_t root = std::sqrt(static_cast<long double>(n));
	while (__uint128_t(root) * root > n) --root;
	while (__uint128_t(root + 1) * (root + 1) <= n) ++root;
	return root;
}
inline std::uint64_t divide(std::uint64_t n, std::uint64_t divisor) {
	if constexpr (std::numeric_limits<double>::is_iec559 && std::numeric_limits<double>::radix == 2 && std::numeric_limits<double>::digits >= 53) {
		if (n <= (std::uint64_t(1) << 53)) {
			std::uint64_t value = double(n) / double(divisor);
			return value - (value * divisor > n);
		}
	}
	return n / divisor;
}
}

class FloorQuotientRange {
	std::uint64_t n_, root_, large_;

  public:
	explicit FloorQuotientRange(std::uint64_t n = 0) : n_(n), root_(floor_quotient_detail::square_root(n)), large_(root_ - (n < root_ * (root_ + 1))) {}
	std::uint64_t max_n() const { return n_; }
	std::uint64_t root() const { return root_; }
	std::uint64_t large_size() const { return large_; }
	std::uint64_t size() const { return root_ + large_; }
	bool empty() const { return !n_; }
	std::uint64_t operator[](std::uint64_t i) const {
		assert(i < size());
		return i < root_ ? i + 1 : floor_quotient_detail::divide(n_, size() - i);
	}
	class iterator {
		const FloorQuotientRange *range_ = nullptr;
		std::uint64_t index_ = 0;
		friend class FloorQuotientRange;
		iterator(const FloorQuotientRange *range, std::uint64_t i) : range_(range), index_(i) {}

	  public:
		using value_type = std::uint64_t;
		using difference_type = std::int64_t;
		using iterator_category = std::input_iterator_tag;
		using iterator_concept = std::forward_iterator_tag;
		using reference = value_type;
		using pointer = void;
		iterator() = default;
		value_type operator*() const { return (*range_)[index_]; }
		iterator &operator++() { ++index_; return *this; }
		iterator operator++(int) { auto result = *this; ++*this; return result; }
		bool operator==(const iterator &) const = default;
	};
	iterator begin() const { return iterator(this, 0); }
	iterator end() const { return iterator(this, size()); }
};

class FloorQuotients {
	std::uint64_t n_, root_ = 0;
	std::size_t large_ = 0;
	std::vector<std::uint64_t> values_;

  public:
	explicit FloorQuotients(std::uint64_t n = 0) : n_(n) {
		if (!n) return;
		root_ = floor_quotient_detail::square_root(n);
		large_ = n / (root_ + 1);
		values_.reserve(large_ + root_);
		for (std::size_t i = 1; i <= large_; ++i) values_.push_back(floor_quotient_detail::divide(n, i));
		for (auto x = root_; x; --x) values_.push_back(x);
	}
	FloorQuotients(const FloorQuotients&) = default;
	FloorQuotients& operator=(const FloorQuotients&) = default;
	FloorQuotients(FloorQuotients&& other) noexcept : FloorQuotients() { swap(other); }
	FloorQuotients& operator=(FloorQuotients&& other) noexcept {
		if (this != &other) { FloorQuotients empty; swap(empty); swap(other); }
		return *this;
	}
	void swap(FloorQuotients& other) noexcept {
		std::swap(n_, other.n_), std::swap(root_, other.root_), std::swap(large_, other.large_);
		values_.swap(other.values_);
	}
	std::uint64_t max_n() const { return n_; }
	std::uint64_t root() const { return root_; }
	std::size_t size() const { return values_.size(); }
	std::size_t large_size() const { return large_; }
	const std::vector<std::uint64_t>& values() const { return values_; }
	bool contains(std::uint64_t x) const { return x && x <= n_ && (x <= root_ || n_ / (n_ / x) == x); }
	std::size_t index(std::uint64_t x) const {
		assert(x && x <= n_);
		return x <= root_ ? size() - x : n_ / x - 1;
	}
	std::size_t divided_index(std::size_t i, std::uint64_t divisor) const {
		assert(i < size() && divisor && divisor <= values_[i]);
		if (i >= large_) return size() - values_[i] / divisor;
		const auto d = (i + 1) * divisor;
		return d <= large_ ? d - 1 : size() - n_ / d;
	}
};


#line 1 "components/multiplicative_sum_backend.hpp"



#line 5 "components/multiplicative_sum_backend.hpp"
#include <bit>
#line 7 "components/multiplicative_sum_backend.hpp"
#include <algorithm>
#line 11 "components/multiplicative_sum_backend.hpp"

namespace multiplicative_sum_detail {
template<class T> struct LinearWeights {
	T count, weighted;
	template<class I> explicit LinearWeights(I value) : count(T(value)), weighted(T(value)) {}
	LinearWeights(T count_, T weighted_) : count(count_), weighted(weighted_) {}
	LinearWeights& operator+=(const LinearWeights& b) { count += b.count; weighted += b.weighted; return *this; }
	LinearWeights& operator-=(const LinearWeights& b) { count -= b.count; weighted -= b.weighted; return *this; }
	friend LinearWeights operator+(LinearWeights a, const LinearWeights& b) { return a += b; }
	friend LinearWeights operator-(LinearWeights a, const LinearWeights& b) { return a -= b; }
	friend LinearWeights operator*(const LinearWeights& a, const LinearWeights& b) { return LinearWeights(a.count * b.count, a.weighted * b.weighted); }
};

template<class T> struct LinearPrime {
	T weighted;
	explicit LinearPrime(const LinearWeights<T>& value) : weighted(value.weighted) {}
	explicit LinearPrime(T value) : weighted(value) {}
	operator LinearWeights<T>() const { return LinearWeights<T>(T(1), weighted); }
	friend LinearPrime operator*(const LinearPrime& a, const LinearPrime& b) { return LinearPrime(a.weighted * b.weighted); }
	friend LinearWeights<T> operator*(const LinearPrime& a, const LinearWeights<T>& b) { return LinearWeights<T>(b.count, a.weighted * b.weighted); }
	friend LinearWeights<T> operator*(const LinearWeights<T>& a, const LinearPrime& b) { return LinearWeights<T>(a.count, a.weighted * b.weighted); }
};
template<class T> struct PrimeValue { using type = T; };
template<class T> struct PrimeValue<LinearWeights<T>> { using type = LinearPrime<T>; };

template<class T> class Backend {
	using U = std::uint64_t;
	U n, root, large;
	std::size_t length;
	std::vector<U> primes;
	std::vector<typename PrimeValue<T>::type> first;
	std::vector<T> corrections;
	std::vector<std::size_t> offsets;
	static U square_root(U value) {
		U result = std::sqrt(static_cast<long double>(value));
		while (__uint128_t(result) * result > value) --result;
		while (__uint128_t(result + 1) * (result + 1) <= value) ++result;
		return result;
	}
	static U cube_root(U value) {
		U result = std::cbrt(static_cast<long double>(value));
		while (__uint128_t(result) * result * result > value) --result;
		while (__uint128_t(result + 1) * (result + 1) * (result + 1) <= value) ++result;
		return result;
	}
	std::size_t small(U x) const { return x - 1; }
	std::size_t big(U d) const { return length - d; }
	std::size_t pi(U x) const { return std::upper_bound(primes.begin(), primes.end() - 1, x) - primes.begin(); }
	template<bool SquareFree>
	void grouped(std::vector<T>& out, std::size_t low, std::size_t high) const {
		if (low >= high) return;
		std::vector<T> delta(length, T(0)), tail;
		using Weight = typename PrimeValue<T>::type;
		std::vector<std::uint32_t> keys;
		std::vector<T> values;
		std::vector<bool> composite;
		const U threshold = 3 * cube_root(root);
		const std::size_t narrow = 2 * static_cast<U>(std::pow(n, 1.0 / 14));
		const std::size_t wide = cube_root(square_root(root) * (5 * std::bit_width(n) / 8));
		while (low < high) {
			const std::size_t block = primes[high - 1] < threshold ? narrow : wide;
			const std::size_t begin = high - std::min(block, high - low);
			const U p = primes[begin], upper = primes[high - 1];
			auto boundary = [&](U product, U limit) {
				const U cut = std::sqrt(static_cast<double>(limit) * 8);
				return std::max({root / product, upper, std::min(root, cut)});
			};
			const U last = boundary(p, n / p);
			keys.clear(), values.clear();
			if (last <= upper * upper) {
				for (std::size_t i = high; primes[i] <= last; ++i) {
					keys.push_back(std::uint32_t(primes[i]));
					values.push_back(first[i]);
				}
			} else {
				composite.assign(last + 1, false);
				for (std::size_t i = 1; i < high; ++i) {
					const U q = primes[i];
					for (U k = q * q; k <= last; k += q * 2) composite[k] = true;
				}
				for (U k = upper + 2; k <= last; k += 2) if (!composite[k]) {
					keys.push_back(std::uint32_t(k));
					values.push_back(out[small(k)] - out[small(k - 1)]);
				}
			}
			tail.clear();
			auto apply = [&](auto&& self, std::size_t i, U product, U limit, Weight weight) -> void {
				if (product > upper) delta[product <= root ? small(product) : big(limit)] += weight;
				if (limit <= upper) {
					for (; i < high && primes[i] <= limit; ++i)
						delta[big(limit / primes[i])] += weight * first[i];
					return;
				}
				const U k = boundary(product, limit), end = limit / (k + 1), split = std::min(large / product, end);
				if (end) delta[big(end)] -= weight * out[small(k)];
				if (tail.size() < end) tail.resize(end, T(0));
				for (U j = 1; j <= split; ++j) tail[j - 1] += weight * out[big(j * product)];
				for (U j = split + 1; j <= end; ++j) tail[j - 1] += weight * out[small(limit / j)];
				const U small_end = root / product;
				std::size_t r = 0;
				for (; r < keys.size() && keys[r] <= small_end; ++r)
					delta[small(product * keys[r])] += weight * values[r];
				for (; r < keys.size() && keys[r] <= k; ++r)
					delta[big(limit / keys[r])] += weight * values[r];
				for (; i < high && primes[i] <= limit; ++i)
					self(self, i + SquareFree, product * primes[i], limit / primes[i], weight * first[i]);
			};
			for (std::size_t i = begin; i < high; ++i)
				apply(apply, i + SquareFree, primes[i], n / primes[i], first[i]);
			T running(0);
			for (std::size_t i = small(p * p); i < length; ++i) {
				running += delta[i];
				out[i] += running;
				delta[i] = T(0);
			}
			for (std::size_t i = 0; i < tail.size(); ++i) out[big(i + 1)] += tail[i];
			high = begin;
		}
	}
	T powerful(const std::vector<T>& base, std::size_t begin, U product, U limit) const {
		T answer = base[product <= large ? big(product) : small(limit)];
		for (std::size_t i = begin; i < first.size(); ++i) {
			const U p = primes[i];
			U power = p * p;
			if (power > limit) break;
			U next_limit = limit / power;
			std::size_t correction = offsets[i];
			for (;;) {
				const T weight = corrections[correction++];
				if constexpr (requires { weight == T(0); }) if (weight == T(0)) {
					if (next_limit < p) break;
					power *= p;
					next_limit /= p;
					continue;
				}
				if (i + 1 < first.size() && primes[i + 1] * primes[i + 1] <= next_limit)
					answer += weight * powerful(base, i + 1, product * power, next_limit);
				else answer += weight * base[product * power <= large ? big(product * power) : small(next_limit)];
				if (next_limit < p) break;
				power *= p;
				next_limit /= p;
			}
		}
		return answer;
	}
	template<bool SquareFree> std::vector<T> build(const std::vector<T>* prefix, T inv3) const {
		const T before = SquareFree ? (*prefix)[large] : T(0);
		auto prime_large = [&](U d) {
			if constexpr (SquareFree) return (*prefix)[d - 1] - before;
			else return T(0);
		};
		const U cut = std::min(square_root(root), std::max<U>(12, 3 * square_root(square_root(root)) / 2));
		const auto pi_cut = pi(cut), pi_fourth = pi(square_root(root));
		std::vector<T> out(length, T(0));
		out[0] = T(1);
		for (std::size_t i = pi_cut; i < first.size(); ++i) out[small(primes[i])] = first[i];
		for (U i = 1; i < root; ++i) out[i] += out[i - 1];
		for (std::size_t i = pi_fourth, r = first.size(); i < first.size(); ++i) {
			const U p = primes[i], limit = n / p;
			while (r && U(r - 1) * primes[r - 1] > limit) --r;
			for (std::size_t j = i + SquareFree; j < r; ++j) out[big(limit / primes[j])] += first[i] * first[j];
			const U bound = std::min(primes[std::max(r, i + SquareFree)], root + 1);
			if (p <= large) out[big(large / p)] += first[i] * out[small(root)];
			if (bound <= limit) out[big(limit / bound)] -= first[i] * out[small(bound - 1)];
		}
		for (U i = large; i-- > 1;) out[big(i)] += out[big(i + 1)];
		for (std::size_t i = pi_fourth, r = first.size(); i < first.size(); ++i) {
			const U p = primes[i], limit = n / p;
			while (r && U(r - 1) * primes[r - 1] > limit) --r;
			const U bound = std::min(primes[std::max(r, i + SquareFree)], root + 1), split = large / p, end = limit / bound;
			for (U j = end; j > split; --j) out[big(j)] += first[i] * out[small(limit / j)];
			for (U j = split; j; --j) out[big(j)] += first[i] * prime_large(j * p);
		}
		const U bound_prime = primes[pi_fourth], bound_z = n / bound_prime / bound_prime / bound_prime;
		for (U i = 1; i <= bound_z; ++i) {
			const U limit = n / i;
			const auto bound1 = pi(large / i), bound2 = pi(square_root(limit / bound_prime)), bound3 = pi(cube_root(limit));
			T value(0);
			for (std::size_t j = pi_fourth; j < bound1; ++j) value += first[j] * out[big(i * primes[j])];
			for (std::size_t j = pi_fourth; j < bound2; ++j) {
				const T correction = first[j] * first[j] * (out[small(limit / primes[j] / primes[j])] - out[small(bound_prime - 1)]);
				if constexpr (SquareFree) value -= correction;
				else value += correction;
			}
			for (std::size_t j = pi_fourth; j < bound3; ++j) value += first[j] * first[j] * first[j];
			out[big(i)] += value * inv3;
		}
		for (U i = 1; i <= large; ++i) out[big(i)] += prime_large(i) + out[small(root)];
		grouped<SquareFree>(out, pi_cut, pi_fourth);
		for (std::size_t i = pi_cut; i--;) {
			const U p = primes[i], limit = n / p, split = large / p;
			if constexpr (SquareFree) {
				for (U j = 1; j <= split; ++j) out[big(j)] += first[i] * out[big(j * p)];
				for (U j = split + 1; j <= large; ++j) out[big(j)] += first[i] * out[small(limit / j)];
				U j = root;
				for (U q = root / p; q; --q) {
					const T delta = first[i] * out[small(q)];
					for (const U stop = q * p; j >= stop; --j) out[small(j)] += delta;
				}
			} else {
				U j = p;
				for (U q = 1; j <= root; ++q) {
					const T delta = first[i] * out[small(q)];
					for (const U stop = std::min(root + 1, (q + 1) * p); j < stop; ++j) out[small(j)] += delta;
				}
				for (U j = large; j > split; --j) out[big(j)] += first[i] * out[small(limit / j)];
				for (U j = split; j; --j) out[big(j)] += first[i] * out[big(j * p)];
			}
		}
		return out;
	}
  public:
	Backend(const FloorQuotients& quotients, const std::vector<std::size_t>& prime_list) : n(quotients.max_n()), root(quotients.root()), large(quotients.large_size()), length(quotients.size()), primes(prime_list.begin(), prime_list.end()) { primes.push_back(root + 1); }
	template<class F> T sum(const std::vector<T>& prefix, F& f, T inv3) {
		if (!n) return T(0);
		first.clear();
		first.reserve(primes.size() - 1);
		corrections.clear();
		corrections.reserve(primes.size());
		offsets.clear();
		offsets.reserve(primes.size() - 1);
		for (std::size_t i = 0; i + 1 < primes.size(); ++i) {
			const U p = primes[i];
			first.emplace_back(f(p, 1, p));
			offsets.push_back(corrections.size());
			T previous(0);
			U power = p * p, limit = n / power;
			for (unsigned e = 2;; ++e) {
				previous = f(p, e, power) - first[i] * previous;
				corrections.push_back(previous);
				if (limit < p) break;
				power *= p;
				limit /= p;
			}
		}
		auto out = build<true>(&prefix, inv3);
		return powerful(out, 0, 1, n);
	}
	template<class Prefix> std::vector<T> prime_sum(Prefix& integer_prefix, T inv3) {
		if (!n) return {};
		first.clear();
		for (std::size_t i = 0; i + 1 < primes.size(); ++i) first.emplace_back(integer_prefix(primes[i]) - integer_prefix(primes[i] - 1));
		const auto base = build<false>(nullptr, inv3);
		std::vector<T> result(length, T(0));
		for (U i = 1; i <= large; ++i) result[i - 1] = integer_prefix(n / i) - base[big(i)];
		for (std::size_t j = 0; j < first.size() && primes[j] <= large; ++j) {
			const U p = primes[j], end = large / p;
			for (U i = 1; i <= end; ++i) result[i - 1] -= first[j] * result[i * p - 1];
		}
		T cumulative(0);
		std::size_t j = 0;
		for (U i = 1; i <= root; ++i) {
			if (i == primes[j]) cumulative += first[j++];
			result[length - i] = cumulative;
		}
		for (U i = 0; i < large; ++i) result[i] += cumulative;
		return result;
	}
};
}


#line 1 "components/multiplicative_linear_sum.hpp"


#line 1 "math/prime_sieve.hpp"



#line 5 "math/prime_sieve.hpp"
#include <array>
#line 10 "math/prime_sieve.hpp"
#include <cstring>
#line 13 "math/prime_sieve.hpp"
#include <type_traits>
#if defined(__BMI2__) && defined(__x86_64__)
#include <immintrin.h>
#endif
#line 18 "math/prime_sieve.hpp"

namespace prime_sieve_detail {
struct Sample {
	std::size_t skip, stride;
	std::size_t &count;
	std::vector<std::size_t> &values;
	void operator()(std::size_t p) {
		if (skip) --skip;
		else values.push_back(p), skip = stride - 1;
		++count;
	}
	template<class At> void word(std::uint64_t word, At at) {
		unsigned remaining = std::popcount(word);
		count += remaining;
		if (skip >= remaining) { skip -= remaining; return; }
		do {
			const unsigned rank = unsigned(skip);
#if defined(__BMI2__) && defined(__x86_64__)
			word &= -_pdep_u64(std::uint64_t(1) << rank, word);
#else
			for (unsigned i = 0; i < rank; ++i) word &= word - 1;
#endif
			const unsigned bit = std::countr_zero(word);
			values.push_back(at(bit));
			word &= word - 1;
			remaining -= rank + 1;
			skip = stride - 1;
		} while (skip < remaining);
		skip -= remaining;
	}
};
template<class F> inline constexpr bool sampled = std::is_same_v<F, Sample>;
inline std::size_t estimate(std::size_t n) {
	return n < 1024 ? n / 2 : std::size_t(double(n) / (std::log(double(n)) - 1.1));
}
}

inline std::vector<std::size_t> prime_sieve(std::size_t n);

template<class F> void for_each_prime(std::size_t n, F emit) {
	if (n <= 2) return;
	emit(std::size_t(2));
	if (n <= 65537) {
		const std::size_t size = n / 2;
		std::vector<std::uint8_t> prime(size, 1);
		prime[0] = 0;
		for (std::size_t p = 3; p <= (n - 1) / p; p += 2) {
			if (!prime[p / 2]) continue;
			for (std::size_t j = p * p / 2; j < size; j += p) prime[j] = 0;
		}
		std::size_t i = 0;
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
		for (; i + 8 <= size; i += 8) {
			std::uint64_t word;
			std::memcpy(&word, prime.data() + i, sizeof(word));
			if constexpr (prime_sieve_detail::sampled<F>) emit.word(word, [&](unsigned bit) { return 2 * (i + bit / 8) + 1; });
			else {
				while (word) {
					emit(2 * (i + (std::countr_zero(word) >> 3)) + 1);
					word &= word - 1;
				}
			}
		}
#endif
		for (; i < size; ++i) if (prime[i]) emit(2 * i + 1);
		return;
	}
	emit(3), emit(5);
	constexpr std::array<unsigned, 8> residues{1, 7, 11, 13, 17, 19, 23, 29};
	constexpr auto index = [&] {
		std::array<unsigned, 30> index{};
		for (unsigned i = 0; i < 8; ++i) index[residues[i]] = i;
		return index;
	}();
	constexpr std::size_t period = 7 * 11 * 13;
	static const auto pattern = [&] {
		std::array<std::uint8_t, period> pattern{};
		for (std::size_t i = 0; i < period; ++i)
			for (unsigned d = 0; d < 8; ++d) {
				const auto x = 30 * i + residues[d];
				pattern[i] |= std::uint8_t(bool(x % 7 && x % 11 && x % 13) << d);
			}
		return pattern;
	}();
	std::size_t root = std::sqrt(static_cast<long double>(n - 1));
	while (root > (n - 1) / root) --root;
	while (root + 1 <= (n - 1) / (root + 1)) ++root;
	const std::size_t blocks = (root + period - 1) / period;
	const std::size_t carry = blocks * period;
	const std::size_t block_size = std::max<std::size_t>(4, (blocks + 7) / 8) * 8 * period;
	const auto primes = prime_sieve(root + 1);
	struct State {
		std::size_t p, next;
		std::array<std::uint32_t, 8> offset;
	};
	std::vector<State> state;
	state.reserve(primes.size());
	for (const auto p : primes) {
		if (p < 17) continue;
		State current;
		current.p = p;
		current.next = p * p / 30;
		for (auto r : residues) {
			const auto x = p * p % 30 + p * ((r + 30 - p % 30) % 30);
			current.offset[index[x % 30]] = x / 30;
		}
		state.push_back(current);
	}
	const std::size_t size = (n - 1) / 30 + 1;
	std::vector<std::uint8_t> prime(std::min(block_size, size) + carry);
	constexpr auto offsets = [&] {
		std::array<unsigned, 64> offsets{};
		for (unsigned i = 0; i < 64; ++i) offsets[i] = 30 * (i / 8) + residues[i % 8];
		return offsets;
	}();
	for (std::size_t base = 0; base < size;) {
		const std::size_t length = std::min(block_size, size - base);
		if (base) std::copy_n(prime.data() + block_size, carry, prime.data());
		for (std::size_t i = base ? carry : 0; i < length + carry; i += period)
			std::copy_n(pattern.data(), std::min(period, length + carry - i), prime.data() + i);
		if (base == 0) {
			prime[0] &= ~1u;
			prime[0] |= (1u << 1) | (1u << 2) | (1u << 3);
		}
		for (auto &current : state) {
			const auto p = current.p;
			const auto offset = current.offset;
			std::size_t j = current.next;
			for (; j < length; j += p) {
				auto *ptr = prime.data() + j;
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC unroll 8
#endif
				for (unsigned d = 0; d < 8; ++d) ptr[offset[d]] &= ~(1u << d);
			}
			current.next = j - length;
		}
		if (base + length == size) {
			const auto remaining = n - 30 * (size - 1);
			for (unsigned d = 0; d < 8; ++d) if (residues[d] >= remaining) prime[length - 1] &= ~(1u << d);
		}
		std::fill(prime.begin() + length, prime.begin() + ((length + 7) / 8 * 8), 0);
		for (std::size_t i = 0; i < length; i += 8) {
			std::uint64_t word = 0;
			std::memcpy(&word, prime.data() + i, sizeof(word));
			if constexpr (std::endian::native == std::endian::big) word = std::byteswap(word);
			else if constexpr (std::endian::native != std::endian::little) {
				word = 0;
				for (unsigned d = 0; d < 8; ++d) word |= std::uint64_t(prime[i + d]) << (8 * d);
			}
			if constexpr (prime_sieve_detail::sampled<F>) emit.word(word, [&](unsigned bit) { return 30 * (base + i) + offsets[bit]; });
			else {
				while (word) {
					const auto x = 30 * (base + i) + offsets[std::countr_zero(word)];
					emit(x);
					word &= word - 1;
				}
			}
		}
		base += length;
	}
}

inline std::vector<std::size_t> prime_sieve(std::size_t n) {
	std::vector<std::size_t> result;
	if (n >= 1024) result.reserve(prime_sieve_detail::estimate(n));
	for_each_prime(n, [&](std::size_t p) { result.push_back(p); });
	return result;
}

inline std::pair<std::size_t, std::vector<std::size_t>> prime_sieve_sample(std::size_t n, std::size_t stride, std::size_t offset = 0) {
	assert(stride > 0);
	std::pair<std::size_t, std::vector<std::size_t>> result;
	if (n <= 2) return result;
	if (offset < stride) result.second.reserve(prime_sieve_detail::estimate(n) / stride);
	if (stride <= 4) {
		std::size_t skip = offset;
		for_each_prime(n, [&](std::size_t p) {
			if (skip) --skip;
			else result.second.push_back(p), skip = stride - 1;
			++result.first;
		});
		return result;
	}
	for_each_prime(n, prime_sieve_detail::Sample{offset, stride, result.first, result.second});
	return result;
}


#line 9 "components/multiplicative_linear_sum.hpp"
#include <memory>
#include <numeric>
#line 13 "components/multiplicative_linear_sum.hpp"
#if defined(__AVX2__) && defined(__x86_64__)
#include <immintrin.h>
#if defined(__linux__)
#include <sys/mman.h>
#endif
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC push_options
#pragma GCC optimize("O3")
#endif
namespace multiplicative_linear_detail {
using I = std::uint32_t;
using L = std::uint64_t;
using floor_quotient_detail::square_root;
template <class T> auto buffer(std::size_t size) {
	auto a = std::make_unique_for_overwrite<T[]>(size);
#if defined(__linux__) && defined(MADV_HUGEPAGE)
	auto start = (std::uintptr_t(a.get()) + 4095) & ~std::uintptr_t(4095),
	     end = std::uintptr_t(a.get() + size) & ~std::uintptr_t(4095);
	if (end > start + 2097152) madvise((void *)start, end - start, MADV_HUGEPAGE);
#endif
	return a;
}
constexpr int wheel = 30;
constexpr int residues[] = {1, 7, 11, 13, 17, 19, 23, 29};
constexpr auto pos = []() {
	std::array<int, 30> Z{};
	for (int i = 0; i < 30; i++)
		for (int t : residues) Z[i] += t <= i;
	return Z;
}();
inline I rank(I v) { return v / wheel * 8 + pos[v % wheel]; }
constexpr int parts = 32, width = 1024, groups = 64, segment_size = width * groups / 8 * wheel;
struct Stat {
	L c, s, z;
};
template <I M> struct alignas(64) State {
	I flags[width * groups + width], values[width * groups + width], sums[parts * groups + parts],
	    sw[parts * groups + parts], high[groups + 1];
	L wide[groups + 1];
	Stat prefix[groups + 1];
	void add(I x, I val) {
		I i = x * 4 / 15, g = i / width;
		I d = (1u << 21) + x - g * (width / 8 * wheel);
		flags[i] = d;
		values[i] = val;
		sums[i / parts] += d;
		I v = sw[i / parts] + val;
		sw[i / parts] = std::min(v, v - M);
		high[g] += d;
		wide[g] += val;
	}
	void clear() { std::memset(this, 0, sizeof(*this)); }
	Stat scan(Stat prev, I base) {
		for (I g = 0; g < groups; g++) {
			prefix[g] = prev;
			I c = high[g] >> 21;
			prev.c += c;
			prev.s += L(base + g * (width / 8 * wheel)) * c + (high[g] & ((1 << 21) - 1));
			prev.z += wide[g];
		}
		return prefix[groups] = prev;
	}
	static inline __m256i acc(const I *a, I i) {
		__m256i s = _mm256_setzero_si256();
		auto l = _mm256_set1_epi32(i % 32);
		a += i / 32 * 32;
		for (int j = 0; j < 32; j += 8) {
			auto m = _mm256_cmpgt_epi32(l, _mm256_setr_epi32(j, j + 1, j + 2, j + 3, j + 4, j + 5, j + 6, j + 7));
			s = _mm256_add_epi32(s, _mm256_and_si256(m, _mm256_load_si256((const __m256i *)(a + j))));
		}
		return s;
	}
	static inline I add32(__m256i t) {
		auto a = _mm_add_epi32(_mm256_castsi256_si128(t), _mm256_extracti128_si256(t, 1));
		a = _mm_add_epi32(a, _mm_shuffle_epi32(a, 78));
		return _mm_cvtsi128_si32(_mm_add_epi32(a, _mm_shuffle_epi32(a, 177)));
	}
	inline std::pair<I, L> get(I x, I base) {
		I i = rank(x), g = i / width;
		I e = add32(_mm256_add_epi32(acc(sums, i / 32), acc(flags, i)));
		auto t = prefix[g];
		I c = e >> 21;
		return {I(t.c + c), t.s + L(base + g * (width / 8 * wheel)) * c + (e & ((1 << 21) - 1))};
	}
	inline L weight(I x) {
		I i = rank(x), g = i / width;
		auto t = _mm256_add_epi32(acc(sw, i / 32), acc(values, i));
		auto z = _mm256_add_epi64(_mm256_srli_epi64(t, 32), _mm256_and_si256(_mm256_set1_epi64x(0xffffffff), t));
		auto a = _mm_add_epi64(_mm256_castsi256_si128(z), _mm256_extracti128_si256(z, 1));
		return (prefix[g].z + L(_mm_extract_epi64(a, 0)) + L(_mm_extract_epi64(a, 1)));
	}
};
inline L horizontal(__m256i z) {
	auto a = _mm_add_epi64(_mm256_castsi256_si128(z), _mm256_extracti128_si256(z, 1));
	return L(_mm_extract_epi64(a, 0)) + L(_mm_extract_epi64(a, 1));
}
struct Pair {
	I c, s;
};
struct Tally {
	L c, m, s;
};
template <I M, class PrimePower> struct Solver {
	static constexpr I skip = 6, cutoff_p = 13, next_p = 17;
	PrimePower &prime_power;
	Solver(L n, I a, I b, PrimePower &func) : prime_power(func), n(n), a(a), b(b) {}
	L n, a, b;
	I d, y, root;
	std::vector<I> primes, largest, f;
	std::unique_ptr<L[]> upper;
	static constexpr I cutoff = 4194304;
	static constexpr auto low = []() {
		std::array<L, 256> a{};
		for (I i = 0; i < 256; i++)
			for (I j = 0; j < 8; j++)
				if (i >> j & 1) a[i] += 1 + (L(residues[j]) << 32);
		return a;
	}();
	L high_word(I x) const {
		I k = x / 30;
		L a = upper[k];
		I m = (I(a) >> 24) & ((1u << pos[x % 30]) - 1);
		L z = low[m];
		return (a & ~L(0xff000000)) + z + (L(I(z) * (k * 30)) << 32);
	}
	std::unique_ptr<L[]> table;
	std::vector<L> small_primes;
	std::vector<L> prime_reciprocal;
	struct Prefix {
		L sum, diag, prod;
	};
	std::vector<Prefix> prefix;
	L answer = 0;
	struct Coefficient {
		I p, next, u, w;
	};
	std::vector<Coefficient> changes;
	I prime_value(L p, I e = 1) {
		if (e == 1) return (a + b * p) % M;
		L q = p * p;
		for (I j = 2; j < e; j++) q *= p;
		return prime_power(p, e, q).val();
	}
	L tri(L x) { return ((x + 1) / 2 % M) * ((x | 1) % M) % M; }
	I pi(I t) const { return t < 2 ? 0 : t == 2 ? 1 : I(table[(t - 1) / 2]); }
	I prime_sum(I t) {
		L z = t < 2 ? 0 : t == 2 ? (2UL << 32 | 1) : table[(t - 1) / 2];
		return (a * I(z) + b * (z >> 32)) % M;
	}
	void prepare() {
		root = square_root(n);
		d = I(std::cbrt(double(n)) * 5);
		while (__uint128_t(d) * d * d * d * d > __uint128_t(n) * n) --d;
		y = n / (d + 1);
		primes.reserve(y / 12);
		for_each_prime(y + 1, [&](I p) { primes.push_back(p); });
		I bound = std::min(y, cutoff);
		table = buffer<L>(bound / 2 + 1);
		I m = 0;
		L c = 0, s = 0;
		for (I p : primes) {
			if (p > bound) break;
			while (m < p / 2) table[m++] = c + (s << 32);
			++c;
			s = (s + p) % M;
		}
		while (m <= bound / 2) table[m++] = c + (s << 32);
		if (y > bound) {
			upper = buffer<L>(y / 30 + 1);
			I l = 3;
			s = 10;
			for (I i = 0; i <= y / 30; i++) {
				L res = l + (1ULL << 32) * s;
				while (l < primes.size() && primes[l] < (i + 1) * 30) {
					I p = primes[l++];
					res += 1ULL << (24 + (p * 4 / 15) % 8);
					s += p;
				}
				upper[i] = res;
				s %= M;
			}
		}
		largest.resize(d + 1);
		f.resize(d + 1);
		f[1] = 1;
		for (I p : primes) {
			if (p > d) break;
			for (I j = p; j <= d; j += p) largest[j] = p;
		}
		for (I i = 2; i <= d; i++) {
			I p = largest[i], j = i / p, e = 1;
			while (largest[j] == p) {
				j /= p;
				e++;
			}
			f[i] = L(f[j]) * prime_value(p, e) % M;
		}
		small_primes.reserve(pi(root));
		prime_reciprocal.reserve(pi(root));
		prefix.reserve(pi(root) + 1);
		pair_prefix.reserve(pi(root) + 1);
		prefix.push_back({0, 0, 0});
		L fs = 0;
		for (I p : primes) {
			if (p > root) break;
			auto [sum, diag, prod] = prefix.back();
			L w = prime_value(p);
			prefix.push_back({(sum + p) % M, (diag + prime_value(p, 2)) % M, (prod + w * ((fs + w) % M)) % M});
			fs = (fs + w) % M;
			small_primes.push_back(p);
			prime_reciprocal.push_back(~L(0) / p + 1);
		}
	}
	template <bool both> __attribute__((noinline)) Tally moments(L v, I l, I r) {
		L cnt = 0, mix = 0, prod = 0;
		if (r - l > 4096) {
			while (l < r) {
				I m = std::min(l + 4096, r);
				auto z = moments<both>(v, l, m);
				cnt += z.c;
				mix += z.m;
				prod += z.s % M;
				l = m;
			}
			return {cnt, mix, prod};
		}
		for (; l < r && v >= L(cutoff + 1) * small_primes[l]; ++l) {
			L p = small_primes[l], z = high_word(v / p);
			cnt += I(z);
			mix += p * I(z) + (z >> 32);
			prod += p * (z >> 32);
		}
		auto z = _mm256_setzero_si256();
		auto xcnt = z, xmix = z, xprod = z;
		if (v >= (1ULL << 42)) {
			for (; l < r; l++) {
				L p = small_primes[l], z = table[(v / p - 1) / 2];
				cnt += I(z);
				mix += p * I(z) + (z >> 32);
				prod += p * (z >> 32);
			}
			return {cnt, mix, prod};
		}
		auto *tt = table.get();
		for (I last = l + ((r - l) & ~15u); l < last; l += 16) {
			for (int j = 0; j < 16; j += 4) {
				I b = l + j;
				auto at = [&](I n) { return I((L(__uint128_t(prime_reciprocal[n]) * v >> 64) - 1) / 2); };
				auto W = _mm256_setr_epi64x(tt[at(b)], tt[at(b + 1)], tt[at(b + 2)], tt[at(b + 3)]);
				auto P = _mm256_loadu_si256((__m256i *)(small_primes.data() + b));
				auto S = _mm256_srli_epi64(W, 32);
				xcnt = _mm256_add_epi64(xcnt, _mm256_and_si256(W, _mm256_set1_epi64x(0xffffffff)));
				if (both) xmix = _mm256_add_epi64(xmix, _mm256_add_epi64(S, _mm256_mul_epu32(P, W)));
				xprod = _mm256_add_epi64(xprod, _mm256_mul_epu32(P, S));
			}
		}
		cnt += horizontal(xcnt);
		mix += horizontal(xmix);
		prod += horizontal(xprod);
		for (; l < r; ++l) {
			L p = primes[l], z = table[(L(__uint128_t(prime_reciprocal[l]) * v >> 64) - 1) / 2];
			cnt += I(z);
			mix += p * I(z) + (z >> 32);
			prod += p * (z >> 32);
		}
		return {cnt, mix, prod};
	}
	void prime_pairs() {
		L aa = a * a % M, bb = b * b % M, ab = a * b % M;
		I lo = small_primes.size(), hi = lo;
		for (I i = 1; i <= d; i++) {
			L v = n / i;
			while (hi && small_primes[hi - 1] * small_primes[hi - 1] > v) --hi;
			while (lo && small_primes[lo - 1] > d / i &&
			       small_primes[lo - 1] * small_primes[lo - 1] > v / small_primes[lo - 1])
				--lo;
			L w = f[i];
			answer += w *
			          (L(1) + 2 * M - prime_sum(std::max({largest[i], d / i, cutoff_p})) + prefix[hi].diag -
			           prefix[std::min(hi, pi(std::max({largest[i], I(square_root(d / i)), cutoff_p})))].diag) %
			          M;
			auto block = [&](I l, I r, bool before, bool both) {
				if (l >= r) return;
				auto [c, mix, s] = (both ? moments<true>(v, l, r) : moments<false>(v, l, r));
				L count = (c + L(l) * (l - 1) / 2 - L(r) * (r - 1) / 2) % M;
				L tmp = (s % M + M - pair_prefix[r] + pair_prefix[l]) % M;
				L u = w, z = w;
				if (before) {
					L j = f[i / largest[i]];
					u += M - j;
					z += M - j * largest[i] % M;
				}
				answer += (4 * L(M) * M - a * count % M * u - b * tmp % M * z) % M;
				if (both)
					answer +=
					    w *
					    ((aa * (c % M) + ab * (mix % M) + bb * (s % M) + M - prefix[r].prod + prefix[l].prod) % M) %
					    M;
			};
			I t = pi(largest[i]);
			block(lo, std::min(t ? t - 1 : 0, hi), true, false);
			if (lo < t && t <= hi) block(t - 1, t, false, false);
			block(std::max(lo, t), hi, false, true);
		}
	}
	std::vector<L> pair_prefix;
	void prepare_pairs() {
		pair_prefix.push_back(0);
		for (I j = 0; j < small_primes.size(); j++)
			pair_prefix.push_back((pair_prefix.back() + small_primes[j] * prefix[j].sum) % M);
	}
	struct Event {
		I x, w;
	};
	std::vector<Event> events;
	void powers() {
		auto gen = [&](auto &&self, I k, L u, L w) -> void {
			if (k == skip) {
				if (u > d) {
					answer += w;
					if (n / u >= next_p) events.push_back({I(n / u), I(w)});
				}
				return;
			}
			self(self, k + 1, u, w);
			for (I e = 1; u <= n / primes[k]; ++e) {
				u *= primes[k];
				self(self, k + 1, u, w * prime_value(primes[k], e) % M);
			}
		};
		gen(gen, 0, 1, 1);
		std::sort(events.begin(), events.end(), [](auto x, auto y) { return x.x < y.x; });
		std::vector<L> powers = small_primes;
		std::vector<I> prime_sums;
		prime_sums.reserve(root / 2 + 1);
		for (I i = 0; i <= root / 2; i++) prime_sums.push_back((a * I(table[i]) + b * (table[i] >> 32)) % M);
		struct Value {
			L divisor;
			I w, pref3;
			L bias;
		};
		for (I e = 2; powers.size() > skip; e++) {
			I stop = skip;
			std::vector<Value> u(skip + 1);
			L sum = 0, sub = 0;
			while (stop < powers.size() && powers[stop] <= n / small_primes[stop] / small_primes[stop]) {
				L p = small_primes[stop];
				L q = (powers[stop] *= p);
				sum = (sum + prime_value(p, e + 1)) % M;
				L w = prime_value(p, e);
				sub = (sub + w * prime_sum(p)) % M;
				u[stop].divisor = q;
				u[stop].w = w;
				u[stop].bias = sub;
				u[stop].pref3 = sum;
				stop++;
				u.emplace_back();
			}
			if (stop == skip) break;
			I l = stop, r = l, t = l;
			I len = std::min<L>(d, n / powers[skip] / next_p);
			for (I i = 1; i <= len; i++) {
				L v = n / i;
				while (r > skip && powers[r - 1] * small_primes[r - 1] > v) --r;
				while (l > skip && powers[l - 1] * small_primes[l - 1] * small_primes[l - 1] > v) --l;
				while (t > skip && powers[t - 1] * small_primes[t - 1] > d / i) --t;
				I h0 = std::max<I>(skip, pi(largest[i]));
				if (h0 >= r) continue;
				I z = std::max(l, h0);
				L w = u[r - 1].pref3 + M - u[std::max(t, h0) - 1].pref3;
				if (z < r) {
					w += M - u[r - 1].bias + u[z - 1].bias;
					L tot = 0;
					for (I j = z; j < r; j++) {
						tot += L(u[j].w) * prime_sums[(v / u[j].divisor - 1) / 2];
						if (!(j & 63)) {
							w += tot % M;
							tot = 0;
						}
					}
					w += tot % M;
				}
				answer += w % M * f[i] % M;
			}
			powers.resize(stop);
		}
	}
	void segments() {
		I len = pi(square_root(y));
		std::vector<Stat> history(len);
		struct Row {
			I mul, coef, pos, start, extra;
		};
		std::vector<std::vector<Row>> lists(len);
		for (I k = skip; k < len; k++) {
			auto dfs = [&](auto &&self, I j, L u, L w) -> void {
				L v = primes[j];
				for (I e = 1; u * v * v <= y; e++) {
					u *= v;
					L c = w * prime_value(v, e) % M;
					lists[k].push_back({I(u), I(c), j + 1, I(u * v), I(w * prime_value(v, e + 1) % M)});
					for (I t = j + 1; u * L(primes[t]) * primes[t] <= y; t++) self(self, t, u, c);
				}
			};
			dfs(dfs, k, 1, 1);
			std::sort(lists[k].begin(), lists[k].end(), [](Row a, Row b) { return a.start < b.start; });
		}
		std::vector<I> prime_weights;
		for (I j = 0; j < primes.size() && primes[j] <= y / next_p; j++)
			prime_weights.push_back(prime_value(primes[j]));
		primes.push_back(y + 1);
		std::vector<L> reciprocal(d + 1);
		for (I i = 1; i <= d; i++) reciprocal[i] = ~L(0) / i + I(i > 1);
		auto ptr = std::make_unique<State<M>>();
		auto &s = *ptr;
		I pos = len, pos2 = 0;
		Stat zero{};
		L carried = 0;
		for (I base = 0; base < y; base += segment_size) {
			I last = std::min<I>(y, base + segment_size);
			s.clear();
			auto add = [&](I x, I w) { s.add(x - base, w); };
			while (pos < primes.size() && primes[pos] <= last) {
				I p = primes[pos++];
				add(p, prime_value(p));
			}
			s.scan(zero, base);
			for (I k = len; k-- > skip;) {
				L p = primes[k], v = n / p;
				if (p > last) continue;
				I begin = std::max<L>(d / p, v / (last + 1)), end = std::min({L(d), v / (base + 1), v / (p * p)});
				auto accumulate = [&](I l, I r, L v, L w) {
					if (l >= r) return;
					L add = 0;
					auto calc = [&](I i) {
						I x = (L(__uint128_t(reciprocal[i]) * v >> 64) + (i == 1)) - base;
						L val = (s.weight(x) + history[k].z) % M;
						add += L(f[i]) * val;
					};
					I i = l + 1;
					for (; i + 15 <= r; i += 16) {
						auto one = _mm256_set1_epi32(p);
						auto mask0 = _mm256_cmpgt_epi32(one, _mm256_loadu_si256((__m256i *)(largest.data() + i)));
						auto mask1 =
						    _mm256_cmpgt_epi32(one, _mm256_loadu_si256((__m256i *)(largest.data() + i + 8)));
						I mask = _mm256_movemask_ps(_mm256_castsi256_ps(mask0)) |
						         (_mm256_movemask_ps(_mm256_castsi256_ps(mask1)) << 8);
						while (mask) {
							calc(i + __builtin_ctz(mask));
							mask &= mask - 1;
						}
						if (i % 32 < 16) add %= M;
					}
					for (; i <= r; i++)
						if (largest[i] < p) calc(i);
					answer += add % M * w % M;
				};
				accumulate(begin, end, v, prime_value(p));
				for (L q = p * p, e = 2; q <= n / p / p; q *= p, ++e) {
					L r = n / q;
					I lo = std::max<L>(d / q, r / (last + 1)), hi = std::min({L(d), r / (base + 1), r / (p * p)});
					if (lo < hi) accumulate(lo, hi, r, prime_value(p, e));
				}
				history[k].z += s.prefix[groups].z;
				if (p * p <= last || p > base) {
					if (p > base) add(p, prime_value(p));
					for (auto &r : lists[k]) {
						if (r.start > last) break;
						if (r.start > base) add(r.start, r.extra);
						L w = r.coef, u = r.mul;
						I j = r.pos;
						for (; u * primes[j] <= last; j++) add(u * primes[j], w * prime_weights[j] % M);
						r.pos = j;
					}
					s.scan(zero, base);
				}
				L hc = history[k].c, hs = history[k].s % M;
				history[k].c += s.prefix[groups].c;
				history[k].s += s.prefix[groups].s;
				L sum = 0, weighted = 0;
				for (I i = begin + 1; i <= end; i++) {
					I x = L(__uint128_t(reciprocal[i]) * v >> 64) + (i == 1);
					auto [c, t] = s.get(x - base, base);
					auto &rec = changes[i];
					while (rec.p > p) rec = changes[rec.next];
					sum += L(c + hc) * rec.u;
					weighted += (t + hs) % M * rec.w;
					if (!(i & 63)) {
						weighted %= M;
						sum %= M;
					}
				}
				answer += 2 * L(M) - sum % M * a % M - weighted % M * (b * p % M) % M;
			}
			while (pos2 < events.size() && events[pos2].x <= last) {
				auto [x, w] = events[pos2++];
				answer += w * ((s.weight(x - base) + carried) % M) % M;
			}
			carried += s.prefix[groups].z;
		}
	}
	void coefficients() {
		changes.reserve(d * 3);
		changes.resize(d + 1);
		std::vector<I> tails(d + 1);
		for (I i = 1; i <= d; i++) {
			tails[i] = i;
			changes[i] = {0, 0, f[i], f[i]};
		}
		std::vector<Pair> weights(d + 1);
		for (I i = 1; i <= d; i++) weights[i] = {f[i], f[i]};
		for (I k = pi(std::max<I>(d, square_root(y))); k--;) {
			L p = primes[k];
			I start = d / p;
			I end = std::min<L>(d, n / p / p / p);
			std::vector<I> cnt, sm;
			L period = 1;
			if (k >= 3 && k < skip) {
				for (I j = 0; j < k; j++) period *= primes[j];
				cnt.resize(period + 1);
				sm.resize(period + 1);
				for (I i = 1; i <= period; i++) {
					I v = std::gcd(period, i) == 1;
					cnt[i] = cnt[i - 1] + v;
					sm[i] = (sm[i - 1] + i * v) % M;
				}
			}
			L tot = 0, totw = 0;
			if (k < skip)
				for (I i = start + 1; i <= end; ++i) {
					auto [u, w] = weights[i];
					L c = 0, s = 0;
					if (k >= 3) {
						L m = n / p / i, k0 = m / period, r = m % period;
						c = k0 * cnt[period] + cnt[r] - 1;
						s = (k0 * sm[period] + sm[r] + k0 * period * cnt[r] +
						     period * k0 * (k0 - 1) / 2 * cnt[period] + M - 1) %
						    M;
					} else {
						L x = n / p / i;
						c = x - 1;
						s = tri(x) + M - 1;
						if (k >= 1) {
							c -= x / 2;
							s += 2 * M - 2 * tri(x / 2);
						}
						if (k >= 2) {
							c -= x / 3 - x / 6;
							s += 3 * M - 3 * tri(x / 3) + 6 * tri(x / 6);
						}
						s %= M;
					}
					tot += c * u;
					totw += s * w;
					if ((i & 63) == 0) {
						tot %= M;
						totw %= M;
					}
				}
			answer += 2 * L(M) - tot % M * a % M - totw % M * (b * p % M) % M;
			L x = 0, z = 0;
			for (I i = start; i; i--) {
				auto [u, w] = weights[i];
				x += u;
				z += w;
				auto &v = weights[i * p];
				v.c = (v.c + M - u) % M;
				v.s = (v.s + M - p * w % M) % M;
				if (k > skip) {
					I &r = tails[i * p];
					changes[r].p = p;
					changes[r].next = changes.size();
					r = changes.size();
					changes.push_back({0, 0, v.c, v.s});
				}
			}
			answer += (x % M * k % M * a + z % M * p % M * prefix[k].sum % M * b) % M;
		}
		for (I i = 1; i <= d; i++) {
			auto [u, w] = weights[i];
			L v = n / i;
			answer += ((v - 1) % M * u % M * a + (tri(v) + M - 1) * w % M * b) % M;
		}
	}
	I solve() {
		prepare();
		prepare_pairs();
		prime_pairs();
		powers();
		coefficients();
		segments();
		return answer % M;
	}
};
}
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC pop_options
#endif
#endif

#line 15 "math/multiplicative_prefix_sum.hpp"

template<class T> class MultiplicativePrefixSum {
	FloorQuotients quotients_;
	std::vector<std::size_t> primes_;

	bool use_backend(T& inverse) const {
		if constexpr (requires { std::uint64_t(T::mod()); T(0) == T(0); }) {
			const auto modulus = std::uint64_t(T::mod());
			if (max_n() >= (UINT64_C(1) << 32) && modulus > 1 && modulus <= UINT32_MAX && modulus % 3) {
				inverse = T((modulus * (modulus % 3 == 1 ? 2 : 1) + 1) / 3);
				return T(3) * inverse == T(1);
			}
		}
		return false;
	}

	template<class R, class Prefix> std::vector<R> prime_sum_impl(Prefix&& integer_prefix) const {
		const std::uint64_t n = max_n(), root = quotients_.root();
		const std::size_t large = quotients_.large_size(), length = size(), half = (root + 1) / 2;
		const R two = n >= 2 ? integer_prefix(2) - integer_prefix(1) : R(0);
		std::vector<R> result, small;
		result.reserve(length), small.reserve(half);
		auto initial = [&](std::uint64_t x) { return x == 1 ? R(0) : integer_prefix(x) - two * integer_prefix(x / 2) - R(1); };
		for (std::size_t i = 0; i < large; ++i) result.push_back(initial(quotients()[i]));
		for (std::size_t i = 0; i < half; ++i) small.push_back(initial(2 * i + 1));
		for (std::uint64_t p : primes_) {
			if (p == 2) continue;
			const R weight = integer_prefix(p) - integer_prefix(p - 1), before = small[(p - 2) / 2];
			const auto end = std::min<std::uint64_t>(large, n / (p * p));
			const auto split = std::min<std::uint64_t>(end, large / p);
			std::uint64_t i = 1;
			for (; i <= split; ++i) result[i - 1] -= weight * (result[i * p - 1] - before);
			for (; i <= end; ++i) result[i - 1] -= weight * (small[(n / (i * p) - 1) / 2] - before);
			std::size_t x = half;
			for (std::uint64_t q = (root / p - 1) | 1; q >= p; q -= 2) {
				const R delta = weight * (small[(q - 1) / 2] - before);
				for (const auto stop = (q * p + 1) / 2; x >= stop; --x) small[x - 1] -= delta;
			}
		}
		for (auto& value : result) value += two;
		for (auto x = root; x; --x) result.push_back(small[(x - 1) / 2] + (x >= 2 ? two : R(0)));
		return result;
	}


  public:
	explicit MultiplicativePrefixSum(std::uint64_t n = 0) : quotients_(n), primes_(prime_sieve(quotients_.root() + 1)) {}
	MultiplicativePrefixSum(const MultiplicativePrefixSum&) = default;
	MultiplicativePrefixSum& operator=(const MultiplicativePrefixSum&) = default;
	MultiplicativePrefixSum(MultiplicativePrefixSum&& other) noexcept : MultiplicativePrefixSum() { swap(other); }
	MultiplicativePrefixSum& operator=(MultiplicativePrefixSum&& other) noexcept {
		if (this != &other) { MultiplicativePrefixSum empty; swap(empty); swap(other); }
		return *this;
	}
	void swap(MultiplicativePrefixSum& other) noexcept { quotients_.swap(other.quotients_); primes_.swap(other.primes_); }
	std::uint64_t max_n() const { return quotients_.max_n(); }
	std::size_t size() const { return quotients_.size(); }
	const std::vector<std::uint64_t>& quotients() const { return quotients_.values(); }
	std::size_t index(std::uint64_t x) const { return quotients_.index(x); }
	T get(const std::vector<T>& table, std::uint64_t x) const {
		assert(table.size() == size());
		return x ? table[index(x)] : T(0);
	}
	template<class Prefix> std::vector<T> prime_sum(Prefix integer_prefix) const {
		T inverse(0);
		if (use_backend(inverse)) return multiplicative_sum_detail::Backend<T>(quotients_, primes_).prime_sum(integer_prefix, inverse);
		return prime_sum_impl<T>(integer_prefix);
	}
	std::vector<T> prime_sum_linear(T constant, T linear) const {
		auto identity_prefix = [](std::uint64_t x) -> T {
			return x & 1 ? T(x) * (T(x / 2) + T(1)) : T(x / 2) * (T(x) + T(1));
		};
		T inverse(0);
		const bool split = use_backend(inverse);
		if constexpr (requires { linear == T(0); }) {
			if (linear == T(0)) {
				if (constant == T(0)) return std::vector<T>(size(), T(0));
				if (split) {
					auto prefix = [](std::uint64_t x) { return T(x); };
					auto result = multiplicative_sum_detail::Backend<T>(quotients_, primes_).prime_sum(prefix, inverse);
					for (auto& value : result) value *= constant;
					return result;
				}
				auto counts = prime_sum_impl<std::uint64_t>([](std::uint64_t x) { return x; });
				std::vector<T> result;
				result.reserve(size());
				for (auto value : counts) result.push_back(T(value) * constant);
				return result;
			}
			if (constant == T(0)) {
				auto result = prime_sum(identity_prefix);
				for (auto& value : result) value *= linear;
				return result;
			}
		}
		if (split) {
			using Weights = multiplicative_sum_detail::LinearWeights<T>;
			auto prefix = [&](std::uint64_t x) { return Weights(T(x), identity_prefix(x)); };
			auto sums = multiplicative_sum_detail::Backend<Weights>(quotients_, primes_).prime_sum(prefix, Weights(inverse));
			std::vector<T> result;
			result.reserve(size());
			for (const auto& value : sums) result.push_back(value.count * constant + value.weighted * linear);
			return result;
		}
		const std::uint64_t n = max_n(), root = quotients_.root();
		const std::size_t large = quotients_.large_size(), length = size(), half = (root + 1) / 2;
		std::vector<T> result, small;
		std::vector<std::uint64_t> count;
		std::vector<std::uint32_t> count_small;
		result.reserve(length), small.reserve(half);
		count.reserve(large), count_small.reserve(half);
		for (std::size_t i = 0; i < large; ++i) {
			const auto x = quotients()[i], c = x / 2 + (x & 1);
			count.push_back(std::uint64_t(c - 1));
			result.push_back(T(c) * T(c) - T(1));
		}
		for (std::size_t i = 0; i < half; ++i) {
			count_small.push_back(std::uint32_t(i));
			small.push_back(T(i + 1) * T(i + 1) - T(1));
		}
		for (std::uint64_t p : primes_) {
			if (p == 2) continue;
			const T weight = T(p), before = small[(p - 2) / 2];
			const std::uint64_t count_before = count_small[(p - 2) / 2];
			const auto end = std::min<std::uint64_t>(large, n / (p * p));
			const auto split = std::min<std::uint64_t>(end, large / p);
			std::uint64_t i = 1;
			for (; i <= split; ++i) {
				count[i - 1] -= count[i * p - 1] - count_before;
				result[i - 1] -= weight * (result[i * p - 1] - before);
			}
			for (; i <= end; ++i) {
				const auto at = (n / (i * p) - 1) / 2;
				count[i - 1] -= count_small[at] - count_before;
				result[i - 1] -= weight * (small[at] - before);
			}
			std::size_t x = half;
			for (std::uint64_t q = (root / p - 1) | 1; q >= p; q -= 2) {
				const std::uint64_t count_delta = count_small[(q - 1) / 2] - count_before;
				const T delta = weight * (small[(q - 1) / 2] - before);
				for (const auto stop = (q * p + 1) / 2; x >= stop; --x) {
					count_small[x - 1] -= count_delta;
					small[x - 1] -= delta;
				}
			}
		}
		for (std::size_t i = 0; i < large; ++i) result[i] = (T(count[i]) + T(1)) * constant + (result[i] + T(2)) * linear;
		for (auto x = root; x; --x) result.push_back((T(count_small[(x - 1) / 2]) + T(x >= 2)) * constant + (small[(x - 1) / 2] + T(x >= 2 ? 2 : 0)) * linear);
		return result;
	}
	template<class PrimePower> std::vector<T> prefix_sum(const std::vector<T>& prime_prefix, PrimePower prime_power) const {
		assert(prime_prefix.size() == size());
		std::vector<T> result = prime_prefix, weights;
		std::vector<std::uint64_t> powers;
		weights.reserve(64), powers.reserve(64);
		for (std::size_t j = primes_.size(); j--;) {
			const std::uint64_t p = primes_[j];
			const T before = prime_prefix[index(p)];
			weights.clear(), powers.clear();
			for (std::uint64_t power = p;; power *= p) {
				powers.push_back(power);
				weights.push_back(prime_power(p, static_cast<unsigned>(powers.size()), power));
				if (power > max_n() / p) break;
			}
			const T first = weights[0], second = weights[1];
			const auto length = size(), large = quotients_.large_size();
			const auto end = std::min<std::uint64_t>(large, max_n() / (p * p));
			std::size_t i = 0;
			if (powers.size() > 2) for (; i < end && quotients()[i] >= powers[2]; ++i) {
				const auto d0 = (i + 1) * p;
				T delta = first * (result[d0 <= large ? d0 - 1 : length - max_n() / d0] - before) + second;
				for (std::size_t e = 1; e + 1 < powers.size() && powers[e + 1] <= quotients()[i]; ++e) {
					const auto d = (i + 1) * powers[e];
					delta += weights[e] * (result[d <= large ? d - 1 : length - max_n() / d] - before) + weights[e + 1];
				}
				result[i] += delta;
			}
			const auto split = std::min<std::uint64_t>(end, large / p);
			for (; i < split; ++i)
				result[i] += first * (result[(i + 1) * p - 1] - before) + second;
			for (; i < end; ++i)
				result[i] += first * (result[length - max_n() / ((i + 1) * p)] - before) + second;
			std::uint64_t x = quotients_.root();
			while (x >= p * p) {
				const auto q = x / p, stop = q * p;
				T delta = first * (result[length - q] - before) + second;
				for (std::size_t e = 1; e + 1 < powers.size() && powers[e + 1] <= x; ++e)
					delta += weights[e] * (result[length - x / powers[e]] - before) + weights[e + 1];
				for (; x >= stop; --x) result[length - x] += delta;
			}
		}
		for (auto& value : result) value += T(1);
		return result;
	}
	template<class PrimePower>
	static T sum_linear(std::uint64_t n, T constant, T linear, PrimePower prime_power) {
#if defined(__AVX2__) && defined(__x86_64__)
		if constexpr (requires { std::integral_constant<std::uint64_t, T::mod()>{}; constant.val(); }) {
			if constexpr (T::mod() > 1 && T::mod() <= (1u << 29)) {
				if (n >= (UINT64_C(1) << 26) && n <= (UINT64_C(1) << 44)) {
					using Solver = multiplicative_linear_detail::Solver<T::mod(), PrimePower>;
					return T(Solver(n, constant.val(), linear.val(), prime_power).solve());
				}
			}
		}
#endif
		MultiplicativePrefixSum sieve(n);
		return sieve.sum(sieve.prime_sum_linear(constant, linear), std::move(prime_power));
	}
	template<class PrimePower> T sum(const std::vector<T>& prime_prefix, PrimePower prime_power) const {
		assert(prime_prefix.size() == size());
		if (!max_n()) return T(0);
		T inverse(0);
		if (use_backend(inverse)) return multiplicative_sum_detail::Backend<T>(quotients_, primes_).sum(prime_prefix, prime_power, inverse);
		std::vector<T> first, second, square_prefix{T(0)};
		first.reserve(primes_.size()), second.reserve(primes_.size()), square_prefix.reserve(primes_.size() + 1);
		for (std::uint64_t p : primes_) {
			first.push_back(prime_power(p, 1, p));
			second.push_back(prime_power(p, 2, p * p));
			square_prefix.push_back(square_prefix.back() + second.back());
		}
		T result = prime_prefix[0] + T(1);
		const auto length = size(), large = quotients_.large_size();
		auto dfs = [&](auto&& self, std::size_t i, unsigned e, std::uint64_t product, std::uint64_t power) -> T {
			const std::uint64_t p = primes_[i], limit = max_n() / product;
			T delta = e == 1 ? second[i] : prime_power(p, e + 1, power * p);
			if (p * p <= limit) delta += self(self, i, e + 1, product * p, power * p);
			T weight = e == 1 ? first[i] : e == 2 ? second[i] : prime_power(p, e, power);
			if constexpr (requires { weight == T(0); }) if (weight == T(0)) return delta;
			T tail = prime_prefix[product <= large ? product - 1 : length - limit] - prime_prefix[length - p];
			std::size_t j = i + 1;
			for (; j < primes_.size(); ++j) {
				const std::uint64_t q = primes_[j];
				if (__uint128_t(q) * q * q > limit) break;
				tail += self(self, j, 1, product * q, q);
			}
			const auto begin = j;
			for (; j < primes_.size(); ++j) {
				const std::uint64_t q = primes_[j];
				if (q * q > limit) break;
				tail += first[j] * (prime_prefix[product * q <= large ? product * q - 1 : length - limit / q] - prime_prefix[length - q]);
			}
			return delta + weight * (tail + square_prefix[j] - square_prefix[begin]);
		};
		for (std::size_t i = 0; i < primes_.size(); ++i) result += dfs(dfs, i, 1, primes_[i], primes_[i]);
		return result;
	}
};


#line 1 "components/fast_io.hpp"



#line 8 "components/fast_io.hpp"
#include <charconv>
#line 11 "components/fast_io.hpp"
#include <cstdio>
#line 14 "components/fast_io.hpp"
#include <stdexcept>
#include <string>
#include <string_view>
#line 18 "components/fast_io.hpp"
#if defined(__unix__) || defined(__APPLE__)
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

namespace fast_io_detail { struct BulkInput; struct BulkOutput; }

class FastInput {
	using byte = unsigned char;
	friend struct fast_io_detail::BulkInput;
	static constexpr std::size_t cap = 1 << 16;
	FILE *file = nullptr;
	std::unique_ptr<char[]> buf;
	const char *current = "", *end = current;
	std::string scratch;
	char local[64];
	void *map = nullptr;
	std::size_t mapped = 0;
	bool refill() {
		if (!file) return false;
		auto n = std::fread(buf.get(), 1, cap, file);
		current = buf.get();
		end = current + n;
		return n;
	}
	bool skip() {
		do {
			while (current != end && byte(*current) <= ' ') ++current;
			if (current != end) return true;
		} while (refill());
		return false;
	}
	static const char *scan(const char *p, const char *end) {
		while (end - p >= 8) {
			std::uint64_t x;
			std::memcpy(&x, p, 8);
			const auto mask = (x - 0x2121212121212121ULL) & ~x & 0x8080808080808080ULL;
			if (mask) {
				if constexpr (std::endian::native == std::endian::little) return p + std::countr_zero(mask) / 8;
				break;
			}
			p += 8;
		}
		while (p != end && byte(*p) > ' ') ++p;
		return p;
	}
public:
	explicit FastInput(FILE *input = stdin) {
#if defined(__unix__) || defined(__APPLE__)
		struct stat st;
		int fd = fileno(input);
		auto offset = ftello(input);
		if (fd >= 0 && offset >= 0 && !fstat(fd, &st) && S_ISREG(st.st_mode) && st.st_size > offset) {
			auto n = st.st_size - offset;
			if (n <= 16384) {
				if (n > off_t(sizeof local)) buf.reset(new char[n]);
				char *p = buf ? buf.get() : local;
				if (pread(fd, p, n, offset) == n) {
					current = p;
					end = p + n;
					return;
				}
			}
			mapped = st.st_size;
			map = mmap(nullptr, mapped, PROT_READ, MAP_PRIVATE, fd, 0);
			if (map != MAP_FAILED) {
				current = static_cast<const char *>(map) + offset;
				end = current + n;
				return;
			}
			map = nullptr;
		}
#endif
		file = input;
		buf.reset(new char[cap]);
	}
	explicit FastInput(std::string_view input) : current(input.empty() ? "" : input.data()), end(current + input.size()) {}
	FastInput(const FastInput &) = delete;
	FastInput &operator=(const FastInput &) = delete;
	~FastInput() {
#if defined(__unix__) || defined(__APPLE__)
		if (map) munmap(map, mapped);
#endif
	}
	std::string_view token() {
		if (!skip()) return {};
		const char *begin = current;
		current = scan(current, end);
		if (current != end || !file) return {begin, std::size_t(current - begin)};
		scratch.assign(begin, end);
		while (refill()) {
			current = scan(current, end);
			scratch.append(buf.get(), current - buf.get());
			if (current != end) break;
		}
		return scratch;
	}
	template <class T>
	bool read(T &value) {
		if constexpr (std::is_integral_v<T> && !std::is_same_v<T, bool>) {
			if (!skip()) return false;
			if constexpr (std::is_unsigned_v<T> && sizeof(T) == 4 && std::endian::native == std::endian::little) {
				if (end - current >= 11) {
					std::uint64_t x;
					std::memcpy(&x, current, 8);
					if (!(((x + 0x4646464646464646ULL) | (x - 0x3030303030303030ULL)) & 0x8080808080808080ULL)) {
						x &= 0x0f0f0f0f0f0f0f0fULL;
						x = (x * 10 + (x >> 8)) & 0x00ff00ff00ff00ffULL;
						x = (x * 100 + (x >> 16)) & 0x0000ffff0000ffffULL;
						std::uint64_t v = std::uint32_t(x * 10000 + (x >> 32));
						int n = 8;
						for (; n < 10 && byte(current[n]) - unsigned('0') < 10; ++n)
							v = v * 10 + (current[n] - '0');
						if (byte(current[n]) <= ' ' && v <= 0xffffffffULL) {
							current += n;
							value = T(v);
							return true;
						}
					}
				}
			}
			T v{};
			auto result = std::from_chars(current, end, v);
			if (result.ec == std::errc{} && (result.ptr != end ? byte(*result.ptr) <= ' ' : !file)) {
				current = result.ptr;
				value = v;
				return true;
			}
		}
		auto s = token();
		if (s.empty()) return false;
		if constexpr (std::is_same_v<T, bool>) {
			assert(s == "0" || s == "1");
			value = s[0] == '1';
		} else if constexpr (std::is_integral_v<T>) {
			auto result = std::from_chars(s.data(), s.data() + s.size(), value);
			assert(result.ec == std::errc{} && result.ptr == s.data() + s.size());
			(void)result;
		} else value = T(s);
		return true;
	}
};

class FastOutput {
	friend struct fast_io_detail::BulkOutput;
	inline static constexpr auto quads = [] {
		std::array<std::array<char, 4>, 10000> table{};
		for (int i = 0; i < 10000; ++i)
			table[i] = {char('0' + i / 1000), char('0' + i / 100 % 10), char('0' + i / 10 % 10), char('0' + i % 10)};
		return table;
	}();
	FILE *file;
	char local[128], *data = local;
	std::unique_ptr<char[]> heap;
	std::size_t cap = sizeof local, length = 0;
	char *reserve(std::size_t n) {
		if (n > cap - length) [[unlikely]] {
			if ((heap || n > 65536 - length) && !flush()) throw std::runtime_error("output failed");
			if (!heap || n > cap) {
				auto size = std::max(n, heap ? 2 * cap : std::size_t(65536) << (n > 65536));
				heap.reset(new char[size]);
				cap = size;
				if (length) std::memcpy(heap.get(), local, length);
				data = heap.get();
			}
		}
		return data + length;
	}

public:
	explicit FastOutput(FILE *output = stdout) : file(output) {}
	FastOutput(const FastOutput &) = delete;
	FastOutput &operator=(const FastOutput &) = delete;
	~FastOutput() { flush(); }
	bool flush() {
		std::size_t offset = 0;
		while (offset < length) {
			auto n = std::fwrite(data + offset, 1, length - offset, file);
			if (!n) {
				std::memmove(data, data + offset, length - offset);
				length -= offset;
				return false;
			}
			offset += n;
		}
		length = 0;
		return std::fflush(file) == 0;
	}
	void write(char c) { *reserve(1) = c; ++length; }
	void write(__uint128_t value) {
		if (value <= UINT64_MAX) return write(std::uint64_t(value));
		write(value / 10000);
		write(std::string_view(quads[value % 10000].data(), 4));
	}
	void write(__int128_t value) {
		__uint128_t mag = __uint128_t(value);
		if (value < 0) write('-'), mag = 0 - mag;
		write(mag);
	}
	void write(std::string_view s) {
		char *out = reserve(s.size());
		if (!s.empty()) std::memcpy(out, s.data(), s.size());
		length += s.size();
	}
	template <class T> requires std::is_integral_v<T>
	void write(T value) {
		char *out = reserve(32);
		if constexpr (std::is_same_v<T, bool>) *out = '0' + value, ++length;
		else if constexpr (std::is_unsigned_v<T> && sizeof(T) == 4) {
			char *p = out;
			if (value >= 100000000) {
				auto high = value / 100000000, low = value % 100000000;
				p = std::to_chars(p, p + 2, high).ptr;
				std::memcpy(p, quads[low / 10000].data(), 4);
				std::memcpy(p + 4, quads[low % 10000].data(), 4);
				p += 8;
			} else if (value >= 10000) {
				p = std::to_chars(p, p + 4, value / 10000).ptr;
				std::memcpy(p, quads[value % 10000].data(), 4);
				p += 4;
			} else p = std::to_chars(p, p + 4, value).ptr;
			length += p - out;
		} else length += std::to_chars(out, out + 32, value).ptr - out;
	}
	template <class T> requires requires(const T &value, char *out) { value.decimal_capacity(); value.to_chars(out); }
	void write(const T &value) {
		char *out = reserve(value.decimal_capacity());
		length += value.to_chars(out) - out;
	}
	template <class T>
	void println(const T &value) { write(value); write('\n'); }
};


#line 1 "test/fixtures/multiplicative_prefix_sum_types.hpp"



#line 5 "test/fixtures/multiplicative_prefix_sum_types.hpp"

template<unsigned Mod> struct MultiplicativeSumModint {
	unsigned v = 0;
	static constexpr unsigned mod() { return Mod; }
	MultiplicativeSumModint() = default;
	MultiplicativeSumModint(long long x) { auto r = x % Mod; v = r < 0 ? r + Mod : r; }
	unsigned val() const { return v; }
	MultiplicativeSumModint& operator+=(MultiplicativeSumModint b) { v += b.v; if (v >= Mod) v -= Mod; return *this; }
	MultiplicativeSumModint& operator-=(MultiplicativeSumModint b) { v = v >= b.v ? v - b.v : v + Mod - b.v; return *this; }
	MultiplicativeSumModint& operator*=(MultiplicativeSumModint b) { v = std::uint64_t(v) * b.v % Mod; return *this; }
	friend MultiplicativeSumModint operator+(MultiplicativeSumModint a, MultiplicativeSumModint b) { return a += b; }
	friend MultiplicativeSumModint operator-(MultiplicativeSumModint a, MultiplicativeSumModint b) { return a -= b; }
	friend MultiplicativeSumModint operator*(MultiplicativeSumModint a, MultiplicativeSumModint b) { return a *= b; }
	friend bool operator==(MultiplicativeSumModint a, MultiplicativeSumModint b) { return a.v == b.v; }
};


#line 5 "test/multiplicative_prefix_sum.test.cpp"

int main() {
	using M = MultiplicativeSumModint<469762049>;
	FastInput input;
	FastOutput output;
	int t = 0;
	input.read(t);
	while (t--) {
		std::uint64_t n = 0;
		unsigned a = 0, b = 0;
		input.read(n), input.read(a), input.read(b);
		MultiplicativePrefixSum<M> sieve(n);
		auto sum = sieve.prime_sum_linear(M(a), M(b));
		const auto value = sieve.sum(sum, [a, b](std::uint64_t p, unsigned e, std::uint64_t) { return M(a) * M(e) + M(b) * M(p); });
		output.println(value.val());
	}
}
