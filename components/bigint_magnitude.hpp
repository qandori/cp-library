#ifndef BIGINT_MAGNITUDE_HPP
#define BIGINT_MAGNITUDE_HPP

#include "../convolution/convolution_mod.hpp"
#include "small_vector.hpp"
#include <algorithm>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>
#if defined(__x86_64__) || defined(__i386__)
#include <immintrin.h>
#endif

namespace bigint_detail {
using Word = std::uint32_t;
using Magnitude = std::vector<Word>;
inline constexpr Word base = 1000000000;

inline void trim(Magnitude &a) {
	while (!a.empty() && !a.back()) a.pop_back();
}

inline int compare_words(std::span<const Word> a, std::span<const Word> b) {
	if (a.size() != b.size()) return a.size() < b.size() ? -1 : 1;
	for (std::size_t i = a.size(); i--;) if (a[i] != b[i]) return a[i] < b[i] ? -1 : 1;
	return 0;
}

inline int compare(const Magnitude &a, const Magnitude &b) { return compare_words(a, b); }

inline Magnitude multiply_word(const Magnitude &a, Word b) {
	assert(b < base);
	if (!b || a.empty()) return {};
	if (b == 1) return a;
	Magnitude result(a.size() + 1);
	std::uint64_t carry = 0;
	for (std::size_t i = 0; i < a.size(); ++i) {
		std::uint64_t value = std::uint64_t(a[i]) * b + carry;
		result[i] = Word(value % base);
		carry = value / base;
	}
	result.back() = Word(carry);
	trim(result);
	return result;
}

inline Word remainder_word(const Magnitude &v, Word divisor) {
	assert(divisor && divisor < base);
	if (divisor == 1) return 0;
	std::size_t i = v.size();
	std::uint64_t r = 0;
	if (i >= 16) {
		static_assert(9ULL * base * base <= UINT64_MAX);
		std::uint64_t powers[9]{1};
		for (int j = 1; j <= 8; ++j) powers[j] = powers[j - 1] * base % divisor;
		while (i >= 8) {
			i -= 8;
			std::uint64_t sum = r * powers[8];
			for (int j = 0; j < 8; ++j) sum += v[i + j] * powers[j];
			r = sum % divisor;
		}
	}
	while (i) r = (r * base + v[--i]) % divisor;
	return Word(r);
}

inline Word divide_word(Magnitude &a, Word b) {
	assert(b && b < base);
	if (b == 1) { trim(a); return 0; }
	const std::uint64_t inverse = UINT64_MAX / b;
	std::uint64_t remainder = 0;
	for (std::size_t i = a.size(); i--;) {
		std::uint64_t value = remainder * base + a[i];
		Word q = Word((__uint128_t(value) * inverse) >> 64);
		Word r = Word(value) - q * b;
		a[i] = q + (r >= b);
		remainder = r >= b ? r - b : r;
	}
	trim(a);
	return Word(remainder);
}

#if defined(__x86_64__) || defined(__i386__)
template <bool subtract>
__attribute__((target("avx512f"))) inline Word carry_blocks_512(Word *a, const Word *b, std::size_t &offset, std::size_t n, Word carry) {
	const auto limit = _mm512_set1_epi32(base - 1), modulus = _mm512_set1_epi32(base);
	const auto one = _mm512_set1_epi32(1);
	for (; n - offset >= 16; offset += 16) {
		const auto x = _mm512_loadu_si512(a + offset), y = _mm512_loadu_si512(b + offset);
		__m512i value;
		__mmask16 generate, propagate;
		if constexpr (subtract) {
			value = _mm512_sub_epi32(x, y);
			generate = _mm512_cmpgt_epi32_mask(y, x);
			propagate = _mm512_cmpeq_epi32_mask(x, y);
		} else {
			value = _mm512_add_epi32(x, y);
			generate = _mm512_cmpgt_epi32_mask(value, limit);
			propagate = _mm512_cmpeq_epi32_mask(value, limit);
		}
		const Word incoming = (propagate + (Word(generate) << 1) + carry) ^ propagate;
		if constexpr (subtract) {
			value = _mm512_mask_sub_epi32(value, __mmask16(incoming), value, one);
			value = _mm512_mask_add_epi32(value, __mmask16(incoming >> 1), value, modulus);
		} else {
			value = _mm512_mask_add_epi32(value, __mmask16(incoming), value, one);
			value = _mm512_mask_sub_epi32(value, __mmask16(incoming >> 1), value, modulus);
		}
		_mm512_storeu_si512(a + offset, value);
		carry = incoming >> 16;
	}
	return carry;
}

template <bool subtract>
__attribute__((target("avx2"))) inline Word carry_blocks(Word *a, const Word *b, std::size_t &offset, std::size_t n, Word carry) {
	const auto limit = _mm256_set1_epi32(base - 1), modulus = _mm256_set1_epi32(base);
	const auto one = _mm256_set1_epi32(1), zero = _mm256_setzero_si256();
	const auto indices = _mm256_setr_epi32(0, 1, 2, 3, 4, 5, 6, 7);
	for (; n - offset >= 32; offset += 32) {
		__m256i values[4];
		std::uint64_t generate = 0, propagate = 0;
		for (int j = 0; j < 4; ++j) {
			auto x = _mm256_loadu_si256(reinterpret_cast<const __m256i *>(a + offset + 8 * j));
			auto y = _mm256_loadu_si256(reinterpret_cast<const __m256i *>(b + offset + 8 * j));
			__m256i g, p;
			if constexpr (subtract) {
				values[j] = _mm256_sub_epi32(x, y);
				g = _mm256_cmpgt_epi32(y, x);
				p = _mm256_cmpeq_epi32(x, y);
			} else {
				values[j] = _mm256_add_epi32(x, y);
				g = _mm256_cmpgt_epi32(values[j], limit);
				p = _mm256_cmpeq_epi32(values[j], limit);
			}
			generate |= std::uint64_t(_mm256_movemask_ps(_mm256_castsi256_ps(g))) << (8 * j);
			propagate |= std::uint64_t(_mm256_movemask_ps(_mm256_castsi256_ps(p))) << (8 * j);
		}
		std::uint64_t incoming = (propagate + (generate << 1) + carry) ^ propagate;
		for (int j = 0; j < 4; ++j) {
			auto in = _mm256_and_si256(_mm256_srlv_epi32(_mm256_set1_epi32(int(incoming >> (8 * j))), indices), one);
			auto out = _mm256_and_si256(_mm256_srlv_epi32(_mm256_set1_epi32(int(incoming >> (8 * j + 1))), indices), one);
			auto correction = _mm256_and_si256(_mm256_sub_epi32(zero, out), modulus);
			auto value = subtract ? _mm256_add_epi32(_mm256_sub_epi32(values[j], in), correction)
								 : _mm256_sub_epi32(_mm256_add_epi32(values[j], in), correction);
			_mm256_storeu_si256(reinterpret_cast<__m256i *>(a + offset + 8 * j), value);
		}
		carry = Word(incoming >> 32);
	}
	return carry;
}
#endif

inline void add_words(Magnitude &a, std::span<const Word> b) {
	std::size_t n = b.size();
	if (a.size() < n) a.resize(n);
	std::size_t i = 0;
	Word carry = 0;
#if defined(__x86_64__) || defined(__i386__)
	if (n >= 16 && __builtin_cpu_supports("avx512f")) carry = carry_blocks_512<false>(a.data(), b.data(), i, n, carry);
	else if (n >= 32 && __builtin_cpu_supports("avx2")) carry = carry_blocks<false>(a.data(), b.data(), i, n, carry);
#endif
	for (; i < n; ++i) {
		Word value = a[i] + b[i] + carry;
		carry = value >= base;
		a[i] = value - carry * base;
	}
	while (carry && i < a.size()) {
		Word value = a[i] + carry;
		carry = value >= base;
		a[i++] = value - carry * base;
	}
	if (carry) a.push_back(carry);
}

inline void add(Magnitude &a, const Magnitude &b) { add_words(a, b); }

inline void subtract_words(Magnitude &a, std::span<const Word> b) {
	assert(compare_words(a, b) >= 0);
	std::size_t n = b.size(), i = 0;
	Word borrow = 0;
#if defined(__x86_64__) || defined(__i386__)
	if (n >= 16 && __builtin_cpu_supports("avx512f")) borrow = carry_blocks_512<true>(a.data(), b.data(), i, n, borrow);
	else if (n >= 32 && __builtin_cpu_supports("avx2")) borrow = carry_blocks<true>(a.data(), b.data(), i, n, borrow);
#endif
	for (; i < n; ++i) {
		Word value = b[i] + borrow;
		borrow = a[i] < value;
		a[i] = a[i] + borrow * base - value;
	}
	while (borrow && i < a.size()) {
		Word value = a[i];
		borrow = !value;
		a[i++] = value + borrow * base - 1;
	}
	assert(!borrow);
	trim(a);
}

inline void subtract(Magnitude &a, const Magnitude &b) { subtract_words(a, b); }

inline void increment(Magnitude &a) {
	std::size_t i = 0;
	while (i < a.size() && a[i] == base - 1) a[i++] = 0;
	if (i == a.size()) a.push_back(1);
	else ++a[i];
}

inline void decrement(Magnitude &a) {
	assert(!a.empty());
	std::size_t i = 0;
	while (!a[i]) a[i++] = base - 1;
	--a[i];
	if (!a.back()) a.pop_back();
}

template<class Accumulator>
Magnitude multiply_schoolbook(std::span<const Word> a, std::span<const Word> b) {
	SmallVector<Accumulator, 16> coefficients(a.size() + b.size() - 1);
	auto *values = coefficients.data();
	if (a.data() == b.data()) {
		for (std::size_t i = 0; i < a.size(); ++i) {
			values[2 * i] += std::uint64_t(a[i]) * a[i];
			for (std::size_t j = 0; j < i; ++j) values[i + j] += (std::uint64_t(a[i]) * a[j]) * 2;
		}
	} else {
		const auto &shorter = a.size() < b.size() ? a : b;
		const auto &longer = a.size() < b.size() ? b : a;
		for (std::size_t i = 0; i < shorter.size(); ++i)
			for (std::size_t j = 0; j < longer.size(); ++j) values[i + j] += std::uint64_t(shorter[i]) * longer[j];
	}
	Magnitude result(coefficients.size() + 1);
	Accumulator carry = 0;
	for (std::size_t i = 0; i < coefficients.size(); ++i) {
		carry += values[i];
		result[i] = Word(carry % base);
		carry /= base;
	}
	result.back() = Word(carry);
	trim(result);
	return result;
}

inline Magnitude multiply_packed(const Magnitude &a, const Magnitude &b) {
	using DoubleWord = std::uint64_t;
	constexpr DoubleWord double_base = DoubleWord(base) * base;
	static_assert(~__uint128_t(0) / double_base / double_base >= 128);
	auto pack = [](const Magnitude &words) {
		SmallVector<DoubleWord, 64> packed;
		packed.resize_for_overwrite((words.size() + 1) / 2);
		for (std::size_t i = 0; i + 1 < words.size(); i += 2) packed[i / 2] = words[i] + DoubleWord(words[i + 1]) * base;
		if (words.size() % 2) packed.back() = words.back();
		return packed;
	};
	const auto &shorter = a.size() < b.size() ? a : b;
	const auto &longer = a.size() < b.size() ? b : a;
	auto x = pack(shorter);
	const bool square = &a == &b;
	auto y = square ? SmallVector<DoubleWord, 64>{} : pack(longer);
	const auto *left = x.data(), *right = y.data();
	std::vector<__uint128_t> coefficients(x.size() + (square ? x.size() : y.size()) - 1);
	if (square) {
		for (std::size_t i = 0; i < x.size(); ++i) {
			coefficients[2 * i] += __uint128_t(left[i]) * left[i];
			for (std::size_t j = 0; j < i; ++j) coefficients[i + j] += (__uint128_t(left[i]) * left[j]) * 2;
		}
	} else {
		for (std::size_t i = 0; i < x.size(); ++i)
			for (std::size_t j = 0; j < y.size(); ++j) coefficients[i + j] += __uint128_t(left[i]) * right[j];
	}
	Magnitude result(2 * (coefficients.size() + 1));
	__uint128_t carry = 0;
	for (std::size_t i = 0; i < coefficients.size(); ++i) {
		carry += coefficients[i];
		const auto word = DoubleWord(carry % double_base);
		carry /= double_base;
		result[2 * i] = Word(word % base);
		result[2 * i + 1] = Word(word / base);
	}
	result[result.size() - 2] = Word(carry % base);
	result.back() = Word(carry / base);
	trim(result);
	return result;
}

inline Magnitude multiply(const Magnitude &a, const Magnitude &b) {
	if (a.empty() || b.empty()) return {};
	if (a.size() == 1) return multiply_word(b, a[0]);
	if (b.size() == 1) return multiply_word(a, b[0]);
	if (std::min(a.size(), b.size()) <= 16) {
		static_assert(__uint128_t(16) * base * base < UINT64_MAX);
		return multiply_schoolbook<std::uint64_t>(a, b);
	}
	if (std::min(a.size(), b.size()) <= 128 || std::max(a.size(), b.size()) <= 256) return multiply_packed(a, b);
	constexpr std::size_t limit = std::size_t(1) << 24;
	if (a.size() > limit || b.size() > limit - a.size() + 1) throw std::length_error("BigInt multiplication length");
	constexpr Word p = 167772161, q = 469762049, r = 754974721;
	constexpr std::uint64_t pq = std::uint64_t(p) * q;
	constexpr __uint128_t modulus = __uint128_t(pq) * r;
	static_assert(modulus > __uint128_t(limit / 2) * (base - 1) * (base - 1));
	static_assert(pq + modulus / (base - 1) + std::uint64_t(r) * (pq % base) <= UINT64_MAX);
	auto [x, y, z] = convolution_mod_detail::multiply_three<convolution_mod_detail::FullBackend, p, 3, q, 3, r, 11>(a, b);
	Magnitude result(x.size() + 1);
	std::uint64_t carry = 0;
	for (std::size_t i = 0; i < x.size(); ++i) {
		auto [low, high] = convolution_mod_detail::reconstruct<p, q, r>(x[i], y[i], z[i]);
		const auto digit = low + carry + std::uint64_t(high) * (pq % base);
		result[i] = Word(digit % base);
		carry = digit / base + std::uint64_t(high) * (pq / base);
	}
	result.back() = Word(carry);
	trim(result);
	return result;
}

#if defined(__x86_64__) || defined(__i386__)
__attribute__((target("avx512f,avx512dq"))) inline Word subtract_product_512(Word *a, const Word *b, std::size_t &i, std::size_t n, Word digit) {
	const auto modulus = _mm512_set1_epi64(base), limit = _mm512_set1_epi64(base - 1);
	const auto factor = _mm512_set1_epi64(digit), one = _mm512_set1_epi64(1);
	const auto zero = _mm512_setzero_si512();
	const auto scale = _mm512_set1_pd(1.0 / base), upward_bias = _mm512_set1_pd(0x1p-20);
	const auto preceding = _mm512_setr_epi64(0, 0, 1, 2, 3, 4, 5, 6);
	Word carry = 0;
	for (; n - i >= 8; i += 8) {
		const auto x = _mm512_cvtepu32_epi64(_mm256_loadu_si256(reinterpret_cast<const __m256i *>(a + i)));
		const auto y = _mm512_cvtepu32_epi64(_mm256_loadu_si256(reinterpret_cast<const __m256i *>(b + i)));
		const auto product = _mm512_add_epi64(_mm512_mul_epu32(factor, y), _mm512_sub_epi64(limit, x));
		auto high = _mm512_cvttpd_epu64(_mm512_fmadd_pd(_mm512_cvtepu64_pd(product), scale, upward_bias));
		auto low = _mm512_sub_epi64(product, _mm512_mul_epu32(high, modulus));
		const auto lower = _mm512_cmplt_epi64_mask(low, zero);
		high = _mm512_mask_sub_epi64(high, lower, high, one);
		low = _mm512_mask_add_epi64(low, lower, low, modulus);
		auto previous = _mm512_mask_set1_epi64(_mm512_permutexvar_epi64(preceding, high), 1, carry);
		auto value = _mm512_add_epi64(low, previous);
		const Word generate = _mm512_cmpge_epi64_mask(value, modulus), propagate = _mm512_cmpeq_epi64_mask(value, limit);
		const Word incoming = (propagate + (generate << 1)) ^ propagate;
		value = _mm512_mask_add_epi64(value, __mmask8(incoming), value, one);
		value = _mm512_mask_sub_epi64(value, __mmask8(incoming >> 1), value, modulus);
		_mm256_storeu_si256(reinterpret_cast<__m256i *>(a + i), _mm512_cvtepi64_epi32(_mm512_sub_epi64(limit, value)));
		carry = Word(_mm512_cvtsi512_si32(_mm512_permutexvar_epi64(_mm512_set1_epi64(7), high))) + (incoming >> 8);
	}
	return carry;
}
#endif

inline std::pair<Magnitude, Magnitude> divide_schoolbook(const Magnitude &a, const Magnitude &b) {
	assert(!b.empty());
	if (compare(a, b) < 0) return {{}, a};
	if (b.size() == 1) {
		Magnitude quotient = a;
		Word remainder = divide_word(quotient, b[0]);
		return {std::move(quotient), remainder ? Magnitude{remainder} : Magnitude{}};
	}
	std::size_t n = a.size(), m = b.size();
	Word normalization = base / (b.back() + 1);
	Magnitude u = multiply_word(a, normalization), v = multiply_word(b, normalization);
	u.resize(n + 1);
	Magnitude quotient(n - m + 1);
#if defined(__x86_64__) || defined(__i386__)
	const bool vectorized = m >= 16 && __builtin_cpu_supports("avx512dq");
#endif
	for (std::size_t j = quotient.size(); j--;) {
		std::uint64_t numerator = std::uint64_t(u[j + m]) * base + u[j + m - 1];
		std::uint64_t digit = numerator / v[m - 1], remainder = numerator % v[m - 1];
		if (digit >= base) { digit = base - 1; remainder = numerator - digit * v[m - 1]; }
		while (remainder < base && digit * v[m - 2] > remainder * base + u[j + m - 2]) {
			--digit;
			remainder += v[m - 1];
		}
		if (!digit) continue;
		Word carry = 0;
		std::size_t i = 0;
#if defined(__x86_64__) || defined(__i386__)
		if (vectorized) carry = subtract_product_512(u.data() + j, v.data(), i, m, Word(digit));
#endif
		for (; i < m; ++i) {
			const std::uint64_t product = digit * v[i] + (base - 1 - u[j + i]);
			const Word value = Word(product % base) + carry;
			const Word borrow = value >= base;
			carry = Word(product / base) + borrow;
			u[j + i] = base - 1 - value + borrow * base;
		}
		bool negative = u[j + m] < carry;
		u[j + m] = u[j + m] + (negative ? base : 0) - carry;
		if (negative) {
			--digit;
			Word overflow = 0;
			for (std::size_t i = 0; i < m; ++i) {
				Word sum = u[j + i] + v[i] + overflow;
				overflow = sum >= base;
				u[j + i] = sum - overflow * base;
			}
			u[j + m] += overflow;
			if (u[j + m] >= base) u[j + m] -= base;
		}
		quotient[j] = Word(digit);
	}
	u.resize(m);
	divide_word(u, normalization);
	trim(quotient);
	return {std::move(quotient), std::move(u)};
}

inline constexpr std::size_t reciprocal_threshold = 128;

inline Magnitude reciprocal_lower_bound(const Magnitude &a) {
	assert(!a.empty() && a.back() >= base / 2);
	std::size_t n = a.size();
	if (n <= reciprocal_threshold) {
		Magnitude numerator(2 * n + 1);
		numerator.back() = 1;
		return divide_schoolbook(numerator, a).first;
	}
	std::size_t half = n / 2 + 1;
	Magnitude upper(a.end() - half, a.end());
	Magnitude x = reciprocal_lower_bound(upper);
	Magnitude error(n + half + 1);
	error.back() = 2;
	subtract(error, multiply(a, x));
	error.erase(error.begin(), error.begin() + half - 1);
	Magnitude result = multiply(x, error);
	result.erase(result.begin(), result.begin() + half + 1);
	trim(result);
	return result;
}

inline Magnitude reciprocal(const Magnitude &a) {
	auto result = reciprocal_lower_bound(a);
	if (a.size() <= reciprocal_threshold) return result;
	Magnitude difference(2 * a.size() + 1);
	difference.back() = 1;
	subtract(difference, multiply(a, result));
	while (compare(difference, a) >= 0) { increment(result); subtract(difference, a); }
	return result;
}

inline std::pair<Magnitude, Magnitude> divide(const Magnitude &a, const Magnitude &b) {
	if (b.empty()) throw std::domain_error("BigInt division by zero");
	if (compare(a, b) < 0) return {{}, a};
	if (b.size() <= 64 || a.size() - b.size() <= 64 || (b.size() <= 512 && a.size() - b.size() <= 512)) return divide_schoolbook(a, b);
	const std::size_t precision = a.size() - b.size() + 2;
	if (precision <= b.size() / 2) {
		const std::size_t skip = b.size() - precision;
		auto quotient = divide(Magnitude(a.begin() + skip, a.end()), Magnitude(b.begin() + skip, b.end())).first;
		auto product = multiply(quotient, b);
		if (compare(product, a) > 0) {
			decrement(quotient);
			subtract(product, b);
		}
		auto remainder = a;
		subtract(remainder, product);
		return {std::move(quotient), std::move(remainder)};
	}
	Word normalization = base / (b.back() + 1);
	Magnitude u = multiply_word(a, normalization), v = multiply_word(b, normalization);
	Magnitude inverse = reciprocal_lower_bound(v), quotient(u.size() - v.size() + 1), remainder;
	std::size_t n = v.size(), blocks = (u.size() - 1) / n + 1;
	for (std::size_t block = blocks; block--;) {
		std::size_t first = block * n, count = std::min(n, u.size() - first);
		remainder.insert(remainder.begin(), count, 0);
		std::copy_n(u.begin() + first, count, remainder.begin());
		trim(remainder);
		if (compare(remainder, v) < 0) continue;
		Magnitude high(remainder.begin() + n - 1, remainder.end());
		Magnitude digit = multiply(high, inverse);
		digit.erase(digit.begin(), digit.begin() + n + 1);
		subtract(remainder, multiply(digit, v));
		while (compare(remainder, v) >= 0) { increment(digit); subtract(remainder, v); }
		assert(compare(remainder, v) < 0 && first + digit.size() <= quotient.size());
		std::copy(digit.begin(), digit.end(), quotient.begin() + first);
	}
	divide_word(remainder, normalization);
	trim(quotient);
	return {std::move(quotient), std::move(remainder)};
}
}

#endif
