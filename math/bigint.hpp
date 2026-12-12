#ifndef BIGINT_HPP
#define BIGINT_HPP

#include "../components/bigint_magnitude.hpp"
#include <algorithm>
#include <array>
#include <bit>
#include <charconv>
#include <compare>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <ios>
#include <istream>
#include <limits>
#include <ostream>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

class [[gnu::warn_unused]] BigInt {
	using Word = bigint_detail::Word;
	using Magnitude = bigint_detail::Magnitude;
	using Wide = __uint128_t;
	static constexpr Word base = bigint_detail::base;
	static constexpr std::uint64_t double_base = std::uint64_t(base) * base;
	static constexpr Wide compact_limit = Wide(double_base) * double_base;
	Wide compact_ = 0;
	Magnitude digits_;
	int sign_ = 0;
	static constexpr auto pairs = [] {
		std::array<std::array<char, 2>, 100> result{};
		for (int i = 0; i < 100; ++i) result[i] = {char('0' + i / 10), char('0' + i % 10)};
		return result;
	}();

	static std::span<const Word> unpack(Wide value, std::array<Word, 5> &words) {
		std::size_t count = 0;
		while (value) {
			words[count++] = Word(value % base);
			value /= base;
		}
		return {words.data(), count};
	}
	void assign(Wide value, int sign) {
		if (value < compact_limit) {
			digits_.clear();
			compact_ = value;
		} else {
			std::array<Word, 5> buffer;
			auto words = unpack(value, buffer);
			digits_.assign(words.begin(), words.end());
			compact_ = 0;
		}
		sign_ = value ? sign : 0;
	}
	void compact_digits() {
		if (digits_.size() > 4) return;
		Wide value = 0;
		for (std::size_t i = digits_.size(); i--;) value = value * base + digits_[i];
		assign(value, sign_);
	}
	BigInt(Magnitude digits, int sign) : digits_(std::move(digits)), sign_(sign) { compact_digits(); }
	BigInt(Wide value, int sign) { assign(value, sign); }
	bool compact() const { return digits_.empty(); }
	const Magnitude &magnitude(Magnitude &buffer) const {
		if (!compact()) return digits_;
		std::array<Word, 5> words;
		auto used = unpack(compact_, words);
		buffer.assign(used.begin(), used.end());
		return buffer;
	}
	int compare_magnitude(const BigInt &other) const {
		if (compact() && other.compact()) return (compact_ > other.compact_) - (compact_ < other.compact_);
		if (compact() != other.compact()) return compact() ? -1 : 1;
		return bigint_detail::compare(digits_, other.digits_);
	}
	BigInt &add(const BigInt &other, int factor) {
		int sign = other.sign_ * factor;
		if (!sign) return *this;
		if (!sign_) {
			*this = other;
			sign_ = sign;
		} else if (compact() && other.compact()) {
			if (sign_ == sign) assign(compact_ + other.compact_, sign_);
			else if (compact_ >= other.compact_) assign(compact_ - other.compact_, sign_);
			else assign(other.compact_ - compact_, sign);
		} else if (compact()) {
			BigInt result(other);
			result.sign_ = sign;
			std::array<Word, 5> buffer;
			auto words = unpack(compact_, buffer);
			if (sign_ == sign) bigint_detail::add_words(result.digits_, words);
			else {
				bigint_detail::subtract_words(result.digits_, words);
				result.compact_digits();
			}
			*this = std::move(result);
		} else if (other.compact()) {
			std::array<Word, 5> buffer;
			auto words = unpack(other.compact_, buffer);
			if (sign_ == sign) bigint_detail::add_words(digits_, words);
			else {
				bigint_detail::subtract_words(digits_, words);
				compact_digits();
			}
		} else if (sign_ == sign) bigint_detail::add(digits_, other.digits_);
		else {
			int order = bigint_detail::compare(digits_, other.digits_);
			if (!order) assign(0, 0);
			else if (order > 0) {
				bigint_detail::subtract(digits_, other.digits_);
				compact_digits();
			} else {
				BigInt result(other);
				bigint_detail::subtract(result.digits_, digits_);
				result.sign_ = sign;
				result.compact_digits();
				*this = std::move(result);
			}
		}
		return *this;
	}
	BigInt &step(int direction) {
		if (compact()) {
			if (sign_ == -direction) assign(compact_ - 1, sign_);
			else assign(compact_ + 1, direction);
		} else if (sign_ == -direction) {
			bigint_detail::decrement(digits_);
			compact_digits();
		} else bigint_detail::increment(digits_);
		return *this;
	}
	[[gnu::always_inline]] static Word parse_word(const char *text, std::size_t count) {
		std::size_t i = 0;
		Word value = 0;
		if constexpr (std::endian::native == std::endian::little && '0' == 48) {
			if (count >= 8) {
				std::uint64_t bytes;
				std::memcpy(&bytes, text, 8);
				if (((bytes + 0x4646464646464646ULL) | (bytes - 0x3030303030303030ULL)) & 0x8080808080808080ULL)
					throw std::invalid_argument("BigInt decimal string");
				bytes &= 0x0f0f0f0f0f0f0f0fULL;
				bytes = (bytes * 10 + (bytes >> 8)) & 0x00ff00ff00ff00ffULL;
				bytes = (bytes * 100 + (bytes >> 16)) & 0x0000ffff0000ffffULL;
				value = Word(bytes * 10000 + (bytes >> 32));
				i = 8;
			}
		}
		for (; i < count; ++i) {
			unsigned digit = unsigned(text[i] - '0');
			if (digit > 9) throw std::invalid_argument("BigInt decimal string");
			value = value * 10 + digit;
		}
		return value;
	}
	static void format_word(char *out, Word value) {
		for (int j = 7; j > 0; j -= 2) {
			std::memcpy(out + j, pairs[value % 100].data(), 2);
			value /= 100;
		}
		out[0] = char('0' + value);
	}
	static Magnitude multiply_compact(Wide a, Wide b) {
		const auto a_high = std::uint64_t(a / double_base), a_low = std::uint64_t(a % double_base);
		const auto b_high = std::uint64_t(b / double_base), b_low = std::uint64_t(b % double_base);
		const Wide low = Wide(a_low) * b_low;
		const Wide middle = Wide(a_high) * b_low + Wide(a_low) * b_high + low / double_base;
		const Wide high = Wide(a_high) * b_high + middle / double_base;
		const std::array words{std::uint64_t(low % double_base), std::uint64_t(middle % double_base),
			std::uint64_t(high % double_base), std::uint64_t(high / double_base)};
		Magnitude result(8);
		for (std::size_t i = 0; i < words.size(); ++i) {
			result[2 * i] = Word(words[i] % base);
			result[2 * i + 1] = Word(words[i] / base);
		}
		bigint_detail::trim(result);
		return result;
	}
	static BigInt sum(const BigInt &a, const BigInt &b, int factor) {
		if (a.compact() && b.compact()) {
			const int sign = factor * b.sign_;
			if (a.sign_ == sign || !a.sign_ || !sign) return BigInt(a.compact_ + b.compact_, a.sign_ ? a.sign_ : sign);
			if (a.compact_ >= b.compact_) return BigInt(a.compact_ - b.compact_, a.sign_);
			return BigInt(b.compact_ - a.compact_, sign);
		}
		BigInt result(a);
		result.add(b, factor);
		return result;
	}

public:
	BigInt() = default;
	BigInt(const BigInt &) = default;
	BigInt &operator=(const BigInt &) = default;
	BigInt(BigInt &&other) noexcept : compact_(std::exchange(other.compact_, 0)), digits_(std::move(other.digits_)), sign_(std::exchange(other.sign_, 0)) { other.digits_.clear(); }
	BigInt &operator=(BigInt &&other) noexcept {
		if (this != &other) {
			digits_ = std::move(other.digits_);
			compact_ = std::exchange(other.compact_, 0);
			sign_ = std::exchange(other.sign_, 0);
			other.digits_.clear();
		}
		return *this;
	}
	template <class T> requires (std::numeric_limits<T>::is_integer && sizeof(T) <= 16)
	BigInt(T value) {
		using U = std::conditional_t<(sizeof(T) <= 8), std::uint64_t, __uint128_t>;
		U magnitude = U(value);
		if constexpr (std::numeric_limits<T>::is_signed)
			if (value < 0) magnitude = U(0) - magnitude, sign_ = -1;
		assign(magnitude, sign_ ? sign_ : 1);
	}
	explicit BigInt(std::string_view text) {
		if (text.empty()) throw std::invalid_argument("BigInt decimal string");
		std::size_t first = text.front() == '+' || text.front() == '-';
		if (first == text.size()) throw std::invalid_argument("BigInt decimal string");
		bool negative = text.front() == '-';
		while (first < text.size() && text[first] == '0') ++first;
		if (first == text.size()) return;
		const auto length = text.size() - first;
		const auto leading = (length - 1) % 9 + 1;
		if (length <= 36) {
			compact_ = parse_word(text.data() + first, leading);
			for (std::size_t i = first + leading; i < text.size(); i += 9)
				compact_ = compact_ * base + parse_word(text.data() + i, 9);
		} else {
			digits_.reserve((length - 1) / 9 + 1);
			for (std::size_t end = text.size(); end > first + leading; end -= 9)
				digits_.push_back(parse_word(text.data() + end - 9, 9));
			digits_.push_back(parse_word(text.data() + first, leading));
		}
		sign_ = negative ? -1 : 1;
	}
	[[nodiscard]] int sign() const { return sign_; }
	[[nodiscard]] explicit operator bool() const { return sign_ != 0; }
	[[nodiscard]] std::string to_string() const {
		if (!sign_) return "0";
		if (compact()) {
			char output[37], *end = output;
			if (sign_ < 0) *end++ = '-';
			if (compact_ < base) end = std::to_chars(end, output + 37, Word(compact_)).ptr;
			else if (compact_ < double_base) {
				const auto value = std::uint64_t(compact_);
				end = std::to_chars(end, output + 37, Word(value / base)).ptr;
				format_word(end, Word(value % base));
				end += 9;
			} else {
				const std::uint64_t higher = compact_ / double_base, lower = compact_ % double_base;
				if (higher < base) end = std::to_chars(end, output + 37, Word(higher)).ptr;
				else {
					end = std::to_chars(end, output + 37, Word(higher / base)).ptr;
					format_word(end, Word(higher % base));
					end += 9;
				}
				format_word(end, Word(lower / base));
				format_word(end + 9, Word(lower % base));
				end += 18;
			}
			return std::string(output, end);
		}
		char top[10];
		std::size_t length = std::to_chars(top, top + 10, digits_.back()).ptr - top;
		std::string result((sign_ < 0) + length + 9 * (digits_.size() - 1), '0');
		if (sign_ < 0) result[0] = '-';
		std::copy_n(top, length, result.begin() + (sign_ < 0));
		char *end = result.data() + result.size();
		for (std::size_t i = 0; i + 1 < digits_.size(); ++i) {
			end -= 9;
			format_word(end, digits_[i]);
		}
		return result;
	}
	[[nodiscard]] BigInt operator+() const { return *this; }
	[[nodiscard]] BigInt operator-() const {
		BigInt result(*this);
		result.sign_ = -result.sign_;
		return result;
	}
	BigInt &operator+=(const BigInt &other) { return add(other, 1); }
	BigInt &operator-=(const BigInt &other) { return add(other, -1); }
	BigInt &operator*=(const BigInt &other) { return *this = *this * other; }
	BigInt &operator/=(const BigInt &other) { return *this = divmod(*this, other).first; }
	BigInt &operator%=(const BigInt &other) { return *this = *this % other; }
	BigInt &operator++() { return step(1); }
	BigInt &operator--() { return step(-1); }
	BigInt operator++(int) { BigInt old(*this); ++*this; return old; }
	BigInt operator--(int) { BigInt old(*this); --*this; return old; }
	[[nodiscard]] friend BigInt operator+(const BigInt &a, const BigInt &b) { return sum(a, b, 1); }
	[[nodiscard]] friend BigInt operator-(const BigInt &a, const BigInt &b) { return sum(a, b, -1); }
	[[nodiscard]] friend BigInt operator+(BigInt &&a, const BigInt &b) { BigInt result(std::move(a)); result += b; return result; }
	[[nodiscard]] friend BigInt operator-(BigInt &&a, const BigInt &b) { BigInt result(std::move(a)); result -= b; return result; }
	[[nodiscard]] friend BigInt operator*(const BigInt &a, const BigInt &b) {
		if (!a || !b) return {};
		if (a.compact() && b.compact()) {
			Wide product;
			if (!__builtin_mul_overflow(a.compact_, b.compact_, &product)) return BigInt(product, a.sign_ * b.sign_);
			return BigInt(multiply_compact(a.compact_, b.compact_), a.sign_ * b.sign_);
		}
		if (a.compact() && !b.compact() && a.compact_ < base) return BigInt(bigint_detail::multiply_word(b.digits_, Word(a.compact_)), a.sign_ * b.sign_);
		if (b.compact() && !a.compact() && b.compact_ < base) return BigInt(bigint_detail::multiply_word(a.digits_, Word(b.compact_)), a.sign_ * b.sign_);
		if (a.compact() || b.compact()) {
			std::array<Word, 5> a_buffer, b_buffer;
			std::span<const Word> x = a.compact() ? unpack(a.compact_, a_buffer) : std::span<const Word>(a.digits_);
			std::span<const Word> y = &a == &b ? x : b.compact() ? unpack(b.compact_, b_buffer) : std::span<const Word>(b.digits_);
			return BigInt(bigint_detail::multiply_schoolbook<std::uint64_t>(x, y), a.sign_ * b.sign_);
		}
		return BigInt(bigint_detail::multiply(a.digits_, b.digits_), a.sign_ * b.sign_);
	}
	[[nodiscard]] friend BigInt operator/(const BigInt &a, const BigInt &b) { return divmod(a, b).first; }
	[[nodiscard]] friend BigInt operator%(const BigInt &a, const BigInt &b) {
		if (!a.compact() && b.compact() && b.compact_ && b.compact_ < base) {
			return BigInt(bigint_detail::remainder_word(a.digits_, Word(b.compact_)), a.sign_);
		}
		return divmod(a, b).second;
	}
	[[nodiscard]] friend std::pair<BigInt, BigInt> divmod(const BigInt &a, const BigInt &b) {
		if (!b) throw std::domain_error("BigInt division by zero");
		if (a.compact()) {
			if (!b.compact()) return {BigInt(), a};
			if (a.compact_ <= UINT64_MAX) {
				auto x = std::uint64_t(a.compact_), y = std::uint64_t(b.compact_);
				if (b.compact_ > UINT64_MAX) return {BigInt(), a};
				return {BigInt(Wide(x / y), a.sign_ * b.sign_), BigInt(Wide(x % y), a.sign_)};
			}
			return {BigInt(a.compact_ / b.compact_, a.sign_ * b.sign_), BigInt(a.compact_ % b.compact_, a.sign_)};
		}
		if (b.compact() && b.compact_ < base) {
			auto quotient = a.digits_;
			auto remainder = bigint_detail::divide_word(quotient, Word(b.compact_));
			return {BigInt(std::move(quotient), a.sign_ * b.sign_), BigInt(remainder, a.sign_)};
		}
		Magnitude b_buffer;
		auto [quotient, remainder] = bigint_detail::divide(a.digits_, b.magnitude(b_buffer));
		return {BigInt(std::move(quotient), a.sign_ * b.sign_), BigInt(std::move(remainder), a.sign_)};
	}
	[[nodiscard]] friend BigInt abs(BigInt value) { if (value.sign_ < 0) value.sign_ = 1; return value; }
	[[nodiscard]] friend bool operator==(const BigInt &a, const BigInt &b) { return a.sign_ == b.sign_ && a.compact_ == b.compact_ && a.digits_ == b.digits_; }
	[[nodiscard]] friend std::strong_ordering operator<=>(const BigInt &a, const BigInt &b) {
		if (a.sign_ != b.sign_) return a.sign_ <=> b.sign_;
		return (a.sign_ * a.compare_magnitude(b)) <=> 0;
	}
	friend std::ostream &operator<<(std::ostream &out, const BigInt &value) { return out << value.to_string(); }
	friend std::istream &operator>>(std::istream &in, BigInt &value) {
		std::string text;
		if (!(in >> text)) return in;
		try { value = BigInt(text); }
		catch (const std::invalid_argument &) { in.setstate(std::ios::failbit); }
		return in;
	}
};

#endif
