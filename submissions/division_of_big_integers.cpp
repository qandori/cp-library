#line 1 "test/bigint_divide.test.cpp"
#define PROBLEM "https://judge.yosupo.jp/problem/division_of_big_integers"
#line 1 "math/bigint_divmod.hpp"



#line 1 "math/bigint_add.hpp"



#include <algorithm>
#include <array>
#include <bit>
#line 1 "components/assert.hpp"



#include <cassert>
#ifndef assert
// oj-bundle may omit a repeated <cassert>.
#include <assert.h>
#endif


#line 8 "math/bigint_add.hpp"
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#if defined(__AVX2__)
#include <immintrin.h>
#endif

namespace bigint_add_detail {
template <int base>
constexpr char encode(int x) {
	if constexpr (base == 16) return "0123456789ABCDEF"[x];
	return char('0' + x);
}

template <int base>
constexpr int decode(char c) {
	return c - '0' - (base == 16 && c > '9' ? 7 : 0);
}

#if defined(__AVX2__)
using Mask = std::uint32_t;
using Block = __m256i;

inline Block load(const void *p) { return _mm256_loadu_si256(static_cast<const Block *>(p)); }
inline void store(void *p, Block x) { _mm256_storeu_si256(static_cast<Block *>(p), x); }
inline Block repeat(int x) { return _mm256_set1_epi8(char(x)); }
inline Mask mask(Block x) { return Mask(_mm256_movemask_epi8(x)); }

template <int base, bool zero>
inline bool uniform_digits(const char *p) {
	auto merge = [](Block a, Block b) {
		if constexpr (zero) return _mm256_max_epu8(a, b);
		return _mm256_min_epu8(a, b);
	};
	const auto value = merge(merge(load(p + 96), load(p + 64)), merge(load(p + 32), load(p)));
	constexpr char digit = zero ? '0' : encode<base>(base - 1);
	return mask(_mm256_cmpeq_epi8(value, repeat(digit))) == ~Mask(0);
}

inline Block reverse_lanes(Block x) {
	const auto order = _mm256_setr_epi8(15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0,
	                                    15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0);
	return _mm256_shuffle_epi8(x, order);
}

template <int base>
inline Block decode_digits(Block x) {
	if constexpr (base == 16) return _mm256_sub_epi8(x, _mm256_and_si256(_mm256_cmpgt_epi8(x, repeat(9)), repeat(7)));
	return x;
}

template <int base>
inline Block encode_digits(Block x) {
	if constexpr (base == 16) return _mm256_shuffle_epi8(load("0123456789ABCDEF0123456789ABCDEF"), x);
	return _mm256_add_epi8(x, repeat('0'));
}

template <int base>
struct Carries {
	Mask generate, propagate;

	explicit Carries(Block digits) {
		const auto x = reverse_lanes(digits);
		generate = std::rotl(mask(_mm256_cmpgt_epi8(x, repeat(base - 1))), 16);
		propagate = std::rotl(mask(_mm256_cmpeq_epi8(x, repeat(base - 1))), 16);
	}
};

template <int base>
inline Block encode_sum(Block digits, Mask incoming, Mask reverse) {
	alignas(64) static constexpr auto alphabet = [] {
		std::array<char, 64> table{};
		for (int i = 0; i < 16; ++i) {
			table[i] = table[i + 16] = encode<base>(i % base);
			table[i + 32] = table[i + 48] = encode<base>(base - 1 - i % base);
		}
		return table;
	}();
	const auto index = _mm256_setr_epi8(3, 3, 3, 3, 3, 3, 3, 3, 2, 2, 2, 2, 2, 2, 2, 2,
	                                   1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0);
	const auto bit = _mm256_set1_epi64x(0x0102040810204080LL);
	const auto bytes = _mm256_shuffle_epi8(_mm256_set1_epi32(int(incoming)), index);
	const auto carry = _mm256_cmpeq_epi8(_mm256_and_si256(bytes, bit), bit);
	if constexpr (base == 10) digits = _mm256_min_epu8(digits, _mm256_sub_epi8(digits, repeat(10)));
	const auto value = _mm256_sub_epi8(digits, carry);
	return _mm256_shuffle_epi8(load(alphabet.data() + 32 * reverse), value);
}

template <int base>
inline Block short_digits(Block input, unsigned length) {
	alignas(64) static constexpr auto padding = [] {
		std::array<unsigned char, 64> table{};
		for (int i = 0; i < 64; ++i) table[i] = i < 32 ? 255 : '0';
		return table;
	}();
	return decode_digits<base>(_mm256_subs_epu8(input, load(padding.data() + length)));
}

template <int base>
[[gnu::always_inline]] inline char *add_short(const char *end, unsigned right, unsigned total, Block last, char *out) {
	const auto a = short_digits<base>(load(end - right - 33), total - right - 1);
	const auto b = short_digits<base>(last, right);
	const Mask negative = *(end - total) == '-';
	const Mask subtract = negative ^ (*(end - right) == '-');
	const auto flip = repeat((base - 1) * subtract);
	const auto digits = _mm256_add_epi8(a, base == 16 ? _mm256_xor_si256(b, flip) : _mm256_abs_epi8(_mm256_sub_epi8(b, flip)));
	const Carries<base> c(digits);
	const Mask sum = c.propagate + 2 * c.generate + subtract;
	const Mask reverse = sum >> 31;
	const Mask incoming = (sum - reverse) ^ c.propagate;
	const auto text = encode_sum<base>(digits, incoming, reverse);
	const Mask nonzero = mask(_mm256_cmpgt_epi8(text, repeat('0')));
	store(out - 32, text);
	out = out - 32 + std::countr_zero(nonzero | 0x80000000u);
	out[-1] = '-';
	return out - ((negative ^ reverse) & (nonzero != 0));
}

inline Mask separators(Block x) { return mask(_mm256_cmpgt_epi8(repeat(' ' + 1), x)); }
inline Mask reverse_separators(Block x) { return std::rotl(separators(reverse_lanes(x)), 16); }

template <int base>
[[gnu::always_inline]] inline bool short_pair(const char *&p, Block last, std::uint64_t &bits, char *&out, char separator) {
	const unsigned right = std::countl_zero(bits);
	if (right - 1 >= 30) return false;
	bits <<= right + 1;
	const unsigned left = std::countl_zero(bits);
	if (left - 1 >= 30) return false;
	bits <<= left + 1;
	const unsigned total = left + right + 1;
	*--out = separator;
	out = add_short<base>(p, right, total, last, out);
	p -= total + 1;
	return true;
}
#endif

template <int base, bool subtract>
inline char *combine(std::string_view a, std::string_view b, bool negative, char *out) {
	const char *end = out;
	std::size_t n = a.size(), m = b.size();
	unsigned carry = 0;
#if defined(__AVX2__)
	if (m >= 32) {
		auto block = [&](std::size_t width, unsigned first) __attribute__((always_inline)) {
			n -= width;
			m -= width;
			out -= width;
			const auto x = decode_digits<base>(_mm256_sub_epi8(load(a.data() + n), repeat('0')));
			const auto y = decode_digits<base>(_mm256_sub_epi8(load(b.data() + m), repeat('0')));
			const auto digits = subtract ? _mm256_add_epi8(_mm256_sub_epi8(y, x), repeat(base - 1)) : _mm256_add_epi8(x, y);
			const Carries<base> c(digits);
			const auto incoming = (c.propagate + 2 * std::uint64_t(c.generate) + first) ^ c.propagate;
			store(out, encode_sum<base>(digits, Mask(incoming), subtract));
			return incoming;
		};
		std::uint64_t incoming = 0;
		if (m & 32) incoming = block(32, 0);
		while (m >= 64) {
			incoming = block(32, unsigned(incoming >> 32));
			incoming = block(32, unsigned(incoming >> 32));
		}
		if (m) incoming = block(m, unsigned(incoming >> m) & 1);
		carry = unsigned(incoming >> 32);
	}
#endif
	while (m) {
		const int y = decode<base>(b[--m]) + int(carry);
		const int x = decode<base>(a[--n]) + (subtract ? -y : y);
		carry = subtract ? x < 0 : x >= base;
		*--out = encode<base>(x + (subtract ? base : -base) * int(carry));
	}
	if (carry) {
		constexpr char last = encode<base>(base - 1), from = subtract ? '0' : last, to = subtract ? last : '0';
		const auto start = n;
#if defined(__AVX2__)
		while (n >= 128 && uniform_digits<base, subtract>(a.data() + n - 128)) n -= 128;
		while (n >= 32) {
			const auto keep = ~mask(_mm256_cmpeq_epi8(load(a.data() + n - 32), repeat(from)));
			n -= std::countl_zero(keep);
			if (keep) break;
		}
		if (n && n < 32 && a.size() >= 32) {
			const auto keep = ~mask(_mm256_cmpeq_epi8(load(a.data()), repeat(from)));
			n = std::bit_width(keep & ((Mask(1) << n) - 1));
		} else
#endif
		{
			while (n && a[n - 1] == from) --n;
		}
		if (n != start) {
			out -= start - n;
			std::memset(out, to, start - n);
		}
		if (n) *--out = encode<base>(decode<base>(a[--n]) + (subtract ? -1 : 1));
		else *--out = '1';
	}
	if (n) {
		out -= n;
		std::memcpy(out, a.data(), n);
	}
	if constexpr (subtract) {
		if (!n) {
#if defined(__AVX2__)
			while (end - out > 128 && uniform_digits<base, true>(out)) out += 128;
			while (end - out >= 32) {
				const auto next = ~mask(_mm256_cmpeq_epi8(load(out), repeat('0')));
				out += std::countr_zero(next);
				if (next) break;
			}
#endif
			while (out + 1 < end && *out == '0') ++out;
		}
		if (negative) *--out = '-';
	} else if (negative && (out + 1 != end || *out != '0')) *--out = '-';
	return out;
}

inline bool strip_sign(std::string_view &s) {
	assert(!s.empty());
	const bool negative = s.front() == '-';
	if (negative || s.front() == '+') s.remove_prefix(1);
	assert(!s.empty());
	while (s.size() > 1 && s.front() == '0') s.remove_prefix(1);
	return negative;
}

template <int base>
inline char *add(std::string_view a, std::string_view b, char *out) {
	bool negative = strip_sign(a), other = strip_sign(b);
	const bool subtract = negative != other;
	const int order = subtract && a.size() == b.size() ? a.compare(b) : 1;
	if (!order) {
		*--out = '0';
		return out;
	}
	if (a.size() < b.size() || order < 0) {
		std::swap(a, b);
		negative = other;
	}
	return subtract ? combine<base, true>(a, b, negative, out) : combine<base, false>(a, b, negative, out);
}

inline void skip(const char *begin, const char *&p) {
	while (p != begin && p[-1] <= ' ') --p;
}

inline std::string_view token(const char *begin, const char *&p) {
	const char *end = p;
#if defined(__AVX2__)
	while (p - begin >= 128) {
		const auto a = _mm256_min_epu8(load(p - 32), load(p - 64));
		const auto b = _mm256_min_epu8(load(p - 96), load(p - 128));
		if (separators(_mm256_min_epu8(a, b))) break;
		p -= 128;
	}
	while (p - begin >= 32) {
		const auto bits = separators(load(p - 32));
		if (bits) {
			p -= std::countl_zero(bits);
			return {p, end};
		}
		p -= 32;
	}
#endif
	while (p != begin && p[-1] > ' ') --p;
	return {p, end};
}

template <int base>
inline char *batch(const char *begin, const char *p, char *out, char separator) {
	skip(begin, p);
	while (p != begin) {
#if defined(__AVX2__)
		while (p - begin >= 96) {
			const auto last = load(p - 32);
			auto bits = (std::uint64_t(separators(last)) << 32) | separators(load(p - 64));
			if (!short_pair<base>(p, last, bits, out, separator)) break;
			short_pair<base>(p, load(p - 32), bits, out, separator);
		}
		skip(begin, p);
		if (p == begin) break;
#endif
		const auto b = token(begin, p);
		skip(begin, p);
		const auto a = token(begin, p);
		*--out = separator;
		out = add<base>(a, b, out);
		skip(begin, p);
	}
	return out;
}

template <int base>
inline std::string sum(std::string_view a, std::string_view b) {
	std::size_t size = std::max(a.size(), b.size()) + 1;
	if (size >= 64) {
		const auto first = [](std::string_view s) {
			return s.front() == '+' ? 0 : decode<base>(s[s.front() == '-']);
		};
		if ((a.front() == '-') != (b.front() == '-')) --size;
		else if ((a.size() >= b.size() ? first(a) : 0) + (a.size() <= b.size() ? first(b) : 0) < base - 1) --size;
	}
#if defined(__cpp_lib_string_resize_and_overwrite)
	std::string result;
	result.resize_and_overwrite(size, [&](char *data, std::size_t n) {
		char *end = data + n;
		char *first = add<base>(a, b, end);
		if (first != data) std::memmove(data, first, end - first);
		return std::size_t(end - first);
	});
#else
	std::string result(size, '0');
	const auto first = add<base>(a, b, result.data() + size);
	result.erase(0, first - result.data());
#endif
	return result;
}

template <int base>
inline std::string_view sum_batch(std::string_view input, std::span<char> buffer, char separator) {
	assert(buffer.size() >= input.size());
	if (input.empty()) return {};
	char *end = buffer.data() + buffer.size();
	return {batch<base>(input.data(), input.data() + input.size(), end, separator), end};
}
}

[[nodiscard]] inline std::string bigint_add(std::string_view a, std::string_view b) {
	return bigint_add_detail::sum<10>(a, b);
}

[[nodiscard]] inline std::string_view bigint_add_batch(std::string_view input, std::span<char> buffer, char separator = '\n') {
	return bigint_add_detail::sum_batch<10>(input, buffer, separator);
}

[[nodiscard]] inline std::string bigint_add_hex(std::string_view a, std::string_view b) {
	return bigint_add_detail::sum<16>(a, b);
}

[[nodiscard]] inline std::string_view bigint_add_hex_batch(std::string_view input, std::span<char> buffer, char separator = '\n') {
	return bigint_add_detail::sum_batch<16>(input, buffer, separator);
}


#line 1 "math/bigint.hpp"



#line 1 "components/bigint_magnitude.hpp"



#line 1 "components/bigint_division.hpp"



#line 1 "components/bigint_fft.hpp"



#line 1 "components/convolution_mod_fft.hpp"



#line 1 "components/compiler_features.hpp"



#if defined(__x86_64__) || defined(__i386__)
#define CP_X86 1
#else
#define CP_X86 0
#endif
#if CP_X86 && defined(__GNUC__) && !defined(__clang__)
#define CP_GCC_X86 1
#else
#define CP_GCC_X86 0
#endif
#if CP_X86 && (defined(__GNUC__) || defined(__clang__))
#define CP_GNU_X86 1
#else
#define CP_GNU_X86 0
#endif
#if CP_GCC_X86 && defined(__linux__) && defined(__x86_64__)
#define CP_GCC_LINUX64 1
#else
#define CP_GCC_LINUX64 0
#endif


#line 7 "components/convolution_mod_fft.hpp"

#if CP_GCC_LINUX64
#include <immintrin.h>
#pragma GCC push_options
_Pragma("GCC target(\"avx2,fma\")")
#pragma GCC optimize("O3", "no-fast-math", "fp-contract=off")
#pragma GCC optimize("no-unroll-loops")
namespace convolution_mod_detail::mixed::fft {
#if defined(__AVX512F__) && defined(__AVX512DQ__)
using Vec = __m512d;
#else
using Vec = __m256d;
#endif
inline constexpr unsigned lanes = sizeof(Vec) / sizeof(double);
struct Complex {
	Vec r, i;
};
struct Root {
	double r, i;
};
[[gnu::always_inline]] inline Vec broadcast(double val) { return Vec{} + val; }
[[gnu::always_inline]] inline Complex broadcast(Root a) { return {broadcast(a.r), broadcast(a.i)}; }
[[gnu::always_inline]] inline Complex operator+(Complex a, Complex b) { return {a.r + b.r, a.i + b.i}; }
[[gnu::always_inline]] inline Complex operator-(Complex a, Complex b) { return {a.r - b.r, a.i - b.i}; }
#if defined(__AVX512F__) && defined(__AVX512DQ__)
[[gnu::always_inline]] inline Complex multiply(Complex a, Complex b) {
	return {_mm512_fmsub_pd(a.r, b.r, a.i * b.i), _mm512_fmadd_pd(a.r, b.i, a.i * b.r)};
}
[[gnu::always_inline]] inline Complex mul_conj(Complex a, Complex b) {
	return {_mm512_fmadd_pd(a.r, b.r, a.i * b.i), _mm512_fmsub_pd(a.i, b.r, a.r * b.i)};
}
#else
[[gnu::always_inline]] inline Complex multiply(Complex a, Complex b) {
	return {_mm256_fmsub_pd(a.r, b.r, a.i * b.i), _mm256_fmadd_pd(a.r, b.i, a.i * b.r)};
}
[[gnu::always_inline]] inline Complex mul_conj(Complex a, Complex b) {
	return {_mm256_fmadd_pd(a.r, b.r, a.i * b.i), _mm256_fmsub_pd(a.i, b.r, a.r * b.i)};
}
#endif
[[gnu::always_inline]] inline Root multiply(Root a, Root b) {
	return {__builtin_fma(a.r, b.r, -a.i * b.i), __builtin_fma(a.r, b.i, a.i * b.r)};
}
struct Buffer {
	unsigned *words;
	Buffer operator+(unsigned i) const { return {words + 2 * i}; }
	Vec load() const {
		Vec v;
		__builtin_memcpy(&v, __builtin_assume_aligned(words, sizeof(v)), sizeof(v));
		return v;
	}
	void store(Vec v) const { __builtin_memcpy(__builtin_assume_aligned(words, sizeof(v)), &v, sizeof(v)); }
};
[[gnu::always_inline]] inline Complex get(Buffer x) { return {x.load(), (x + lanes).load()}; }
[[gnu::always_inline]] inline void put(Buffer x, Complex a) {
	x.store(a.r);
	(x + lanes).store(a.i);
}
[[gnu::always_inline]] inline Vec get(const unsigned *x) {
#if defined(__AVX512F__) && defined(__AVX512DQ__)
	return _mm512_cvtepi32_pd(_mm256_load_si256(reinterpret_cast<const __m256i *>(x)));
#else
	return _mm256_cvtepi32_pd(_mm_load_si128(reinterpret_cast<const __m128i *>(x)));
#endif
}
struct Factors {
	Complex a, b, c;
};
struct Roots {
	Root a, b, c;
};

constexpr double phase(unsigned v) {
	unsigned h = std::bit_floor(v);
	unsigned x = v + h;
	x = ((x & 0x5555u) << 1) | ((x >> 1) & 0x5555u);
	x = ((x & 0x3333u) << 2) | ((x >> 2) & 0x3333u);
	x = ((x & 0x0f0fu) << 4) | ((x >> 4) & 0x0f0fu);
	x = ((x & 255u) << 8) | (x >> 8);
	return x * 0x1p-16;
}

constexpr Root cis(double x) {
	const int q = int(x + 0.5);
	const long double a = (x - q) * 1.57079632679489661923132169163975144L, b = -a * a;
	long double c = 1, s = 1;
	for (int k = 20; k >= 2; k -= 2) {
		c = 1 + c * b / (k * (k - 1));
		s = 1 + s * b / (k * (k + 1));
	}
	s *= a;
	return q == 0	? Root{double(c), double(s)}
		   : q == 1 ? Root{double(-s), double(c)}
		   : q == 2 ? Root{double(-c), double(-s)}
					: Root{double(s), double(-c)};
}
constexpr Roots roots(double x) { return {cis(x), cis(2 * x), cis(3 * x)}; }
[[gnu::always_inline]] inline Factors broadcast(Roots x) {
	return {broadcast(x.a), broadcast(x.b), broadcast(x.c)};
}

template <int kind> constexpr auto angles() {
	std::array<Roots, kind == 2 ? 1024 : 512> t{};
	for (unsigned i = kind != 0; i < t.size(); ++i) {
		if constexpr (!kind) t[i] = roots(phase(i + 512) - 0.25 / 512);
		if constexpr (kind == 1) t[i] = roots(phase(i) / 512);
		if constexpr (kind == 2) t[i] = roots(phase(i));
	}
	return t;
}
inline constexpr auto big = angles<0>();
inline constexpr auto small = angles<1>();
inline constexpr auto direct = angles<2>();

struct Table {
	Factors packed[512 / lanes];
	Table() {
		for (unsigned i = 0; i < 512 / lanes; ++i) {
			auto combine = [&](Root Roots::*p) __attribute__((target("avx2,fma"))) {
				Complex t{};
				for (unsigned j = 0; j < lanes; ++j) {
					const Root &v = big[i * lanes + j].*p;
					t.r[j] = v.r;
					t.i[j] = v.i;
				}
				return t;
			};
			packed[i] = {combine(&Roots::a), combine(&Roots::b), combine(&Roots::c)};
		}
	}
	[[gnu::always_inline]] inline Factors at(unsigned j) const {
		if (j < 1024) return broadcast(direct[j]);
		const Roots &s = small[j >> 9], &b = big[j & 511];
		return broadcast({multiply(s.a, b.a), multiply(s.b, b.b), multiply(s.c, b.c)});
	}
	[[gnu::always_inline]] inline Factors group(unsigned j) const {
		const Roots &s = small[j >> 9];
		const Factors &b = packed[(j & 511) / lanes];
		return {multiply(b.a, broadcast(s.a)), multiply(b.b, broadcast(s.b)), multiply(b.c, broadcast(s.c))};
	}
};

struct Quad {
	Complex a, b, c, d;
};
[[gnu::always_inline]] inline Quad butterfly(Complex a, Complex b, Complex c, Complex d) {
	Complex u = a + c, v = a - c, w = b + d, z = b - d;
	return {u + w, u - w, {v.r - z.i, v.i + z.r}, {v.r + z.i, v.i - z.r}};
}
[[gnu::always_inline]] inline Quad forward(Quad q, Factors t) {
	return butterfly(q.a, multiply(q.b, t.a), multiply(q.c, t.b), multiply(q.d, t.c));
}
[[gnu::always_inline]] inline Quad inverse(Quad q, Factors t) {
	Complex u = q.a + q.b, v = q.a - q.b, w = q.c + q.d, z = q.c - q.d;
	return {u + w, mul_conj({v.r + z.i, v.i - z.r}, t.a), mul_conj(u - w, t.b),
			mul_conj({v.r - z.i, v.i + z.r}, t.c)};
}
#if defined(__AVX512F__) && defined(__AVX512DQ__)
[[gnu::always_inline]] inline void transpose4(Vec &a, Vec &b, Vec &c, Vec &d) {
	Vec u = _mm512_unpacklo_pd(a, b), v = _mm512_unpackhi_pd(a, b), w = _mm512_unpacklo_pd(c, d),
		x = _mm512_unpackhi_pd(c, d);
	a = _mm512_permutex2var_pd(u, _mm512_setr_epi64(0, 1, 8, 9, 4, 5, 12, 13), w);
	b = _mm512_permutex2var_pd(v, _mm512_setr_epi64(0, 1, 8, 9, 4, 5, 12, 13), x);
	c = _mm512_permutex2var_pd(u, _mm512_setr_epi64(2, 3, 10, 11, 6, 7, 14, 15), w);
	d = _mm512_permutex2var_pd(v, _mm512_setr_epi64(2, 3, 10, 11, 6, 7, 14, 15), x);
}
#else
[[gnu::always_inline]] inline void transpose4(Vec &a, Vec &b, Vec &c, Vec &d) {
	Vec u = _mm256_unpacklo_pd(a, b), v = _mm256_unpackhi_pd(a, b), w = _mm256_unpacklo_pd(c, d),
		x = _mm256_unpackhi_pd(c, d);
	a = _mm256_permute2f128_pd(u, w, 0x20);
	b = _mm256_permute2f128_pd(v, x, 0x20);
	c = _mm256_permute2f128_pd(u, w, 0x31);
	d = _mm256_permute2f128_pd(v, x, 0x31);
}
#endif
[[gnu::always_inline]] inline Quad transpose(Quad q) {
	transpose4(q.a.r, q.b.r, q.c.r, q.d.r);
	transpose4(q.a.i, q.b.i, q.c.i, q.d.i);
	return q;
}
[[gnu::always_inline]] inline Quad get4(Buffer x, unsigned step) {
	return {get(x), get(x + step), get(x + 2 * step), get(x + 3 * step)};
}
[[gnu::always_inline]] inline void put4(Buffer x, unsigned step, Quad q) {
	put(x, q.a);
	put(x + step, q.b);
	put(x + 2 * step, q.c);
	put(x + 3 * step, q.d);
}
[[gnu::always_inline]] inline void forward_stage(Buffer x, unsigned len, Factors t) {
#pragma GCC unroll 1
	for (unsigned k = 0; k < len / 2; k += 2 * lanes) put4(x + k, len / 2, forward(get4(x + k, len / 2), t));
}
[[gnu::always_inline]] inline void inverse_stage(Buffer x, unsigned len, Factors t) {
#pragma GCC unroll 1
	for (unsigned k = 0; k < len / 2; k += 2 * lanes) put4(x + k, len / 2, inverse(get4(x + k, len / 2), t));
}
[[gnu::always_inline]] inline Quad mult(Quad a, Quad b) {
	return {multiply(a.a, b.a), multiply(a.b, b.b), multiply(a.c, b.c), multiply(a.d, b.d)};
}
#if defined(__AVX512F__) && defined(__AVX512DQ__)
inline Complex blend(Complex x, Complex y) {
	return {_mm512_mask_blend_pd(0xf0, x.r, y.r), _mm512_mask_blend_pd(0xf0, x.i, y.i)};
}
inline Factors blend(Factors x, Factors y) { return {blend(x.a, y.a), blend(x.b, y.b), blend(x.c, y.c)}; }
template <int ctrl> inline Complex join(Complex x, Complex y) {
	return {_mm512_shuffle_f64x2(x.r, y.r, ctrl), _mm512_shuffle_f64x2(x.i, y.i, ctrl)};
}
inline Quad split(Quad t) {
	return {join<0x44>(t.a, t.c), join<0xee>(t.a, t.c), join<0x44>(t.b, t.d), join<0xee>(t.b, t.d)};
}
inline Quad merge(Quad t) {
	return {join<0x44>(t.a, t.b), join<0x44>(t.c, t.d), join<0xee>(t.a, t.b), join<0xee>(t.c, t.d)};
}
inline void leaf(Buffer x, Buffer y, unsigned j, const Table &p) {
	Factors a = blend(p.at(j), p.at(j + 1)), b = p.group(4 * j);
	Quad q = forward(transpose(forward(split(get4(x, 16)), a)), b);
	Quad r = forward(transpose(forward(split(get4(y, 16)), a)), b);
	put4(x, 16, merge(inverse(transpose(inverse(mult(q, r), b)), a)));
}
#else
[[gnu::always_inline]] inline void leaf(Buffer x, Buffer y, unsigned j, const Table &p) {
	Factors a = p.at(j), b = p.group(4 * j);
	Quad q = forward(transpose(forward(get4(x, 8), a)), b);
	Quad r = forward(transpose(forward(get4(y, 8), a)), b);
	put4(x, 8, inverse(transpose(inverse(mult(q, r), b)), a));
}
#endif
[[gnu::always_inline]] inline Complex accumulate(Complex x, Complex y, Complex z) {
#if defined(__AVX512F__) && defined(__AVX512DQ__)
	return {_mm512_fnmadd_pd(x.i, y.i, _mm512_fmadd_pd(x.r, y.r, z.r)),
			_mm512_fmadd_pd(x.i, y.r, _mm512_fmadd_pd(x.r, y.i, z.i))};
#else
	return {_mm256_fnmadd_pd(x.i, y.i, _mm256_fmadd_pd(x.r, y.r, z.r)),
			_mm256_fmadd_pd(x.i, y.r, _mm256_fmadd_pd(x.r, y.i, z.i))};
#endif
}
[[gnu::always_inline]] inline Complex dot4(Quad x, Complex a, Complex b, Complex c, Complex d) {
	return accumulate(x.d, d, accumulate(x.c, c, accumulate(x.b, b, multiply(x.a, a))));
}
[[gnu::always_inline]] inline Quad cyclic4(Quad x, Quad y, Complex w) {
	const auto b = multiply(y.b, w), c = multiply(y.c, w), d = multiply(y.d, w);
	return {dot4(x, y.a, d, c, b), dot4(x, y.b, y.a, d, c), dot4(x, y.c, y.b, y.a, d),
			dot4(x, y.d, y.c, y.b, y.a)};
}
#if defined(__AVX512F__) && defined(__AVX512DQ__)
template <int c> inline Quad pair_rows(Quad a, Quad b) {
	return {join<c>(a.a, b.a), join<c>(a.b, b.b), join<c>(a.c, b.c), join<c>(a.d, b.d)};
}
#endif
template <bool inv> [[gnu::always_inline]] inline void rows(Buffer x, Factors r) {
#pragma GCC unroll 1
	for (unsigned i = 0; i < 32; i += 2 * lanes) {
		const auto a = x + i;
		auto u = get4(a, 32);
#if defined(__AVX512F__) && defined(__AVX512DQ__)
		auto v = get4(a + 128, 32);
		if constexpr (inv) {
			u = inverse(transpose(u), r);
			v = inverse(transpose(v), r);
			put4(a, 32, pair_rows<0x44>(u, v));
			put4(a + 128, 32, pair_rows<0xee>(u, v));
		} else {
			put4(a, 32, transpose(forward(pair_rows<0x44>(u, v), r)));
			put4(a + 128, 32, transpose(forward(pair_rows<0xee>(u, v), r)));
		}
#else
		if constexpr (inv) put4(a, 32, inverse(transpose(u), r));
		else
			put4(a, 32, transpose(forward(u, r)));
#endif
	}
}
constexpr unsigned column(unsigned k) {
	if constexpr (lanes == 4) return 8 * k;
	return 128 * (k % 2) + 16 * (k / 2);
}
template <bool inv> [[gnu::always_inline]] inline void columns(Buffer x, Factors t) {
#pragma GCC unroll 1
	for (unsigned i = 0; i < 128; i += 32) {
		auto a = x + i;
		Quad q = {get(a), get(a + column(1)), get(a + column(2)), get(a + column(3))};
		if constexpr (inv) q = inverse(q, t);
		else
			q = forward(q, t);
		put(a, q.a);
		put(a + column(1), q.b);
		put(a + column(2), q.c);
		put(a + column(3), q.d);
	}
}
[[gnu::noinline]] inline void packed_product(Buffer x, Buffer y, unsigned j, const Table &p) {
	Factors r = p.at(j);
#if defined(__AVX512F__) && defined(__AVX512DQ__)
	r = blend(r, p.at(j + 1));
#endif
	rows<false>(x, r);
	rows<false>(y, r);
	Factors t = p.group(4 * j);
	columns<false>(x, t);
	columns<false>(y, t);
	const Complex w[4] = {t.a, {-t.a.r, -t.a.i}, {-t.a.i, t.a.r}, {t.a.i, -t.a.r}};
#pragma GCC unroll 1
	for (unsigned i = 0; i < 4; i++) {
		unsigned k = column(i);
		put4(x + k, 32, cyclic4(get4(x + k, 32), get4(y + k, 32), w[i]));
	}
	columns<true>(x, t);
	rows<true>(x, r);
}
template <unsigned n, bool packed = false> inline void solve(Buffer x, Buffer y, unsigned j, const Table &p) {
	constexpr unsigned stop = packed ? 256 : 64;
	const Factors a = p.at(j);
	forward_stage(x, n, a);
	forward_stage(y, n, a);
	for (unsigned i = 0; i < 4; i += n == stop ? lanes / 4 : 1) {
		const unsigned offset = i * (n / 2);
		if constexpr (n > stop) solve<n / 4, packed>(x + offset, y + offset, 4 * j + i, p);
		else if constexpr (packed)
			packed_product(x + offset, y + offset, 4 * j + i, p);
		else
			leaf(x + offset, y + offset, 4 * j + i, p);
	}
	inverse_stage(x, n, a);
}
inline void top8(const unsigned *a, Buffer x, unsigned n, Factors u, Vec k) {
	unsigned s = n / 8;
	for (unsigned j = 0; j < s; j += lanes) {
		auto part = [&](unsigned k0) __attribute__((target("avx2,fma"))) {
			Vec c = get(a + j + k0 + n / 2) * k;
			return Complex{get(a + j + k0) + c, c};
		};
		put4(x + 2 * j, 2 * s, forward({part(0), part(s), part(2 * s), part(3 * s)}, u));
	}
}

inline const Table &table() {
	static const Table instance;
	return instance;
}
template <bool product> [[gnu::noinline]] void transform_block(Buffer x, Buffer y, unsigned n) {
	const Table &p = table();
	for (unsigned len = n; len > 16; len /= 4)
		for (unsigned i = 0; i < n; i += len) forward_stage(x + 2 * i, len, p.at((n + i) / len));
	for (unsigned i = 0; i < n; i += 4 * lanes) {
		unsigned j = (n + i) / 16;
		Buffer a = x + 2 * i;
		Factors t = p.at(j), u = p.group(j * 4);
		Quad l = get4(a, 2 * lanes);
#if defined(__AVX512F__) && defined(__AVX512DQ__)
		t = blend(t, p.at(j + 1));
		l = split(l);
#endif
		l = forward(transpose(forward(l, t)), u);
		if constexpr (product) {
			l = inverse(transpose(inverse(mult(l, get4(y + 2 * i, 2 * lanes)), u)), t);
#if defined(__AVX512F__) && defined(__AVX512DQ__)
			l = merge(l);
#endif
		}
		put4(a, 2 * lanes, l);
	}
	if constexpr (product)
		for (unsigned len = 64; len <= n; len *= 4)
			for (unsigned i = 0; i < n; i += len) inverse_stage(x + 2 * i, len, p.at((n + i) / len));
}

[[gnu::noinline]] inline void expand_last(const unsigned *a, Buffer x, unsigned n, Factors u, Vec k) {
	unsigned s = n / 8;
	auto copy = [&](unsigned i, unsigned t) __attribute__((target("avx2,fma"))) {
		auto dst = x.words + (4 * t + 2) * s;
		for (unsigned j = 0; j < s; j += lanes) {
			__builtin_memcpy(dst + 2 * j, a + i * s + j, 4 * lanes);
			__builtin_memcpy(dst + 2 * j + lanes, a + (i + 4) * s + j, 4 * lanes);
		}
	};
	copy(2, 0);
	copy(3, 1);
	copy(0, 2);
	copy(1, 3);
	for (unsigned j = 0; j < s; j += lanes) {
		auto part = [&](unsigned t) __attribute__((target("avx2,fma"))) {
			auto v = x.words + (4 * t + 2) * s + 2 * j;
			Vec c = get(v + lanes) * k;
			return Complex{get(v) + c, c};
		};
		put4(x + 2 * j, 2 * s, forward({part(2), part(3), part(0), part(1)}, u));
	}
}

template <bool compact = false>
inline void approximate(const unsigned *a, const unsigned *b, Buffer out, Buffer work, unsigned n) {
	const Table &p = table();
	for (unsigned i = 0; i < 2; ++i) {
		Buffer x = work + n * i * (compact ? 2 : 1), y = compact ? (i ? out : work + 2 * n) : out + 64;
		Factors r = p.at(2 + i);
		Vec k = broadcast(i ? -0.7071067811865475244 : 0.7071067811865475244);
		top8(a, x, n, r, k);
		if (compact && i) expand_last(b, y, n, r, k);
		else
			top8(b, y, n, r, k);
		for (unsigned t = 0; t < 4; ++t) {
			const unsigned offset = t * (n / 4), j = 8 + 4 * i + t;
			if (n == (1u << 19)) solve<65536, true>(x + offset, y + offset, j, p);
			else if (n == (1u << 17))
				solve<16384, true>(x + offset, y + offset, j, p);
			else
				solve<4096, true>(x + offset, y + offset, j, p);
		}
		inverse_stage(x, n / 2, r);
	}
}
}
#pragma GCC pop_options
#endif

#line 1 "components/fps_workspace.hpp"



#line 6 "components/fps_workspace.hpp"
#include <limits>
#include <memory>
#include <new>
#if defined(__linux__)
#include <sys/mman.h>
#endif

namespace fps_detail {

struct FpsWordsDelete {
	void *region = nullptr;
	std::size_t bytes = 0;
	void operator()(unsigned int *p) const {
#if defined(__linux__)
		if (region) {
			munmap(region, bytes);
			return;
		}
#endif
		::operator delete[](p, std::align_val_t(64));
	}
};

using FpsWords = std::unique_ptr<unsigned int[], FpsWordsDelete>;

inline FpsWords allocate_fps_words(std::size_t count) {
#if defined(__linux__) && defined(MADV_HUGEPAGE)
	constexpr std::size_t page = 1 << 21;
	if (count >= page / sizeof(unsigned int) &&
		count <= (std::numeric_limits<std::size_t>::max() - 2 * page) / sizeof(unsigned int)) {
		const std::size_t bytes = (count * sizeof(unsigned int) + page - 1) / page * page;
		void *region = mmap(nullptr, bytes + page, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
		if (region != MAP_FAILED) {
			const auto address = (reinterpret_cast<std::uintptr_t>(region) + page - 1) & ~(page - 1);
			auto *p = ::new (reinterpret_cast<void *>(address)) unsigned int[count];
			madvise(p, bytes, MADV_HUGEPAGE);
			return FpsWords(p, FpsWordsDelete{region, bytes + page});
		}
	}
#endif
	return FpsWords(new (std::align_val_t(64)) unsigned int[count]);
}

}


#line 11 "components/bigint_fft.hpp"
#include <vector>

#if CP_GCC_LINUX64 && !defined(__FAST_MATH__) && __LDBL_MANT_DIG__ >= 64 && __DBL_MANT_DIG__ == 53
#pragma GCC push_options
_Pragma("GCC target(\"avx2,fma\")")
#pragma GCC optimize("O3", "no-fast-math", "fp-contract=off")
namespace bigint_detail::fft_product {
namespace kernel = convolution_mod_detail::mixed::fft;
using kernel::Buffer;
using kernel::Complex;
using kernel::Factors;
using kernel::Table;
using kernel::Vec;
using kernel::lanes;
using Words = std::vector<std::uint32_t>;

inline constexpr unsigned max_length = 1 << 19;
inline constexpr double rounding_bias = 0x1.8p52;
inline constexpr std::uint64_t coefficient_bound = (max_length + 1ULL) * 5000 * 5000;
static_assert(coefficient_bound * (320 * 0x1p-53) < 0.5);

inline void split(const Words &a, unsigned char *p, unsigned n) {
	int carry = 0;
	auto put = [&](unsigned x) {
		const int next = x >= 5000;
		const std::int16_t digit = int(x) + carry - 10000 * next;
		std::memcpy(p, &digit, 2);
		p += 2;
		carry = next;
	};
	unsigned i = 0;
	constexpr auto scale = 1ULL << 45, reciprocal = (scale + 9999) / 10000;
	static_assert((reciprocal * 10000 - scale) * 100000000 < scale);
	const auto factor = _mm_set1_epi32(int(reciprocal));
	for (; i + 4 <= a.size(); i += 4) {
		const unsigned u = a[i], v = a[i + 1], w = a[i + 2], z = a[i + 3];
		const auto pairs = _mm_setr_epi32(u % 100000000, u / 100000000 + v % 10000000 * 10,
			v / 10000000 + w % 1000000 * 100, w / 1000000 + z % 100000 * 1000);
		const auto even = _mm_mul_epu32(pairs, factor), odd = _mm_mul_epu32(_mm_srli_epi64(pairs, 32), factor);
		const auto high = _mm_blend_epi16(_mm_srli_epi64(even, 45), _mm_srli_epi64(odd, 13), 0xcc);
		const auto digits = _mm_add_epi32(pairs, _mm_mullo_epi32(high, _mm_set1_epi32(65536 - 10000)));
		const auto mask = _mm_cmpgt_epi16(digits, _mm_set1_epi16(4999));
		const auto centered = _mm_sub_epi16(digits, _mm_and_si128(mask, _mm_set1_epi16(10000)));
		const auto prev = _mm_insert_epi16(_mm_slli_si128(mask, 2), -carry, 0);
		_mm_storeu_si128(reinterpret_cast<__m128i *>(p), _mm_sub_epi16(centered, prev));
		p += 16;
		carry = _mm_extract_epi16(mask, 7) & 1;
		put(z / 100000);
	}
	unsigned weight = 1, rest = 0;
	for (; i < a.size(); ++i) {
		const auto x = std::uint64_t(a[i]) * weight + rest;
		put(x % 10000);
		put(x / 10000 % 10000);
		rest = x / 100000000;
		weight *= 10;
	}
	if (weight > 1) put(rest);
	const std::int16_t last = carry;
	std::memcpy(p, &last, 2);
	std::memset(p + 2, 0, 2 * (n - 1 - (9 * a.size() + 3) / 4));
}

inline Vec load_digits(const unsigned char *p) {
#if defined(__AVX512F__) && defined(__AVX512DQ__)
	return _mm512_cvtepi32_pd(_mm256_cvtepi16_epi32(_mm_loadu_si128(reinterpret_cast<const __m128i *>(p))));
#else
	return _mm256_cvtepi32_pd(_mm_cvtepi16_epi32(_mm_loadl_epi64(reinterpret_cast<const __m128i *>(p))));
#endif
}

template<unsigned blocks, bool full>
void start(const unsigned char *a, Buffer x, unsigned n, Factors roots, Vec k) {
	const unsigned step = n / blocks;
	for (unsigned j = 0; j < step; j += lanes) {
		auto part = [&](unsigned i) __attribute__((always_inline, target("avx2,fma"))) {
			const auto *p = a + 2 * (i + j);
			const auto u = load_digits(p);
			if constexpr (blocks == 4) return Complex{u, full ? load_digits(p + 2 * n) : Vec{}};
			else if constexpr (full) {
				const auto v = load_digits(p + n), w = load_digits(p + 3 * n);
				return Complex{u + (v - w) * k, load_digits(p + 2 * n) + (v + w) * k};
			} else {
				const auto v = load_digits(p + n) * k;
				return Complex{u + v, v};
			}
		};
		put4(x + 2 * j, 2 * step, forward({part(0), part(step), part(2 * step), part(3 * step)}, roots));
	}
}

inline void product(Buffer x, Buffer y, unsigned j, unsigned n, const Table &table) {
	if (n == 4096) return kernel::solve<4096>(x, y, j, table);
	if (n == 1024) return kernel::solve<1024>(x, y, j, table);
	if (n == 256) return kernel::solve<256>(x, y, j, table);
	const auto roots = table.at(j);
	forward_stage(x, n, roots);
	forward_stage(y, n, roots);
	for (unsigned i = 0; i < 4; ++i) {
		const unsigned offset = i * (n / 2);
		product(x + offset, y + offset, 4 * j + i, n / 4, table);
	}
	inverse_stage(x, n, roots);
}

template<unsigned blocks>
void transform(const unsigned char *a, const unsigned char *b, Buffer out, Buffer work, unsigned n, bool full, const Table &table) {
	constexpr unsigned halves = blocks / 4;
	const unsigned step = n / blocks;
	constexpr double diagonal = 0.7071067811865475244;
	for (unsigned i = 0; i < halves; ++i) {
		Buffer x = work + 2 * (n / halves) * i, y = work + 3 * n + 32;
		const auto roots = table.at(halves + i);
		const auto k = kernel::broadcast(i ? -diagonal : diagonal);
		if (full) start<blocks, true>(a, x, n, roots, k);
		else start<blocks, false>(a, x, n, roots, k);
		start<blocks, false>(b, y, n, roots, k);
		for (unsigned t = 0; t < 4; ++t) {
			const unsigned offset = 2 * step * t;
			product(x + offset, y + offset, blocks + 4 * i + t, step, table);
		}
		inverse_stage(x, n / halves, roots);
	}
	const auto scale = kernel::broadcast(1. / n), bias = kernel::broadcast(rounding_bias);
	if constexpr (blocks == 8) {
		const auto k = kernel::broadcast(diagonal / n);
		for (unsigned j = 0; j < n / 2; j += lanes) {
			const auto x = get(work + 2 * j), y = get(work + n + 2 * j);
			const auto u = x + y, v = x - y;
			(out + j).store(u.r * scale + bias);
			(out + j + n).store(u.i * scale + bias);
			(out + j + n / 2).store((v.r + v.i) * k + bias);
			(out + j + n + n / 2).store((v.i - v.r) * k + bias);
		}
	} else {
		for (unsigned j = 0; j < n; j += lanes) {
			const auto x = get(work + 2 * j);
			(out + j).store(x.r * scale + bias);
			(out + j + n).store(x.i * scale + bias);
		}
	}
}

inline Words collect(Buffer out, unsigned size) {
	Words result(size);
	constexpr std::uint64_t bias = 2000000000, radix = 100000000;
	static_assert(coefficient_bound * 10001 <= bias * (radix - 1));
	static_assert(2 * bias * radix < UINT64_MAX);
	std::uint64_t carry = bias;
	auto pair = [&]() __attribute__((always_inline, target("avx2,fma"))) {
		std::uint64_t d[2];
		std::memcpy(d, out.words, sizeof d);
		out = out + 2;
		constexpr auto offset = std::bit_cast<std::uint64_t>(rounding_bias);
		const auto value = d[0] - offset + (d[1] - offset) * 10000 + carry + bias * (radix - 1);
		carry = value / radix;
		return std::uint32_t(value % radix);
	};
	auto *p = result.data();
	for (; size >= 8; size -= 8, p += 8) {
		unsigned a[9];
#pragma GCC unroll 9
		for (int j = 0; j < 9; ++j) a[j] = pair();
		unsigned d = 1;
#pragma GCC unroll 8
		for (int j = 0; j < 8; ++j) {
			p[j] = a[j] / d + a[j + 1] % (10 * d) * (100000000 / d);
			d *= 10;
		}
	}
	if (size) {
		auto x = pair();
		for (unsigned j = 0, d = 1; j < size; ++j, d *= 10) {
			const auto y = pair();
			p[j] = x / d + y % (10 * d) * (100000000 / d);
			x = y;
		}
	}
	while (!result.empty() && !result.back()) result.pop_back();
	return result;
}

inline Words multiply(const Words &a, const Words &b) {
	assert(a.size() >= b.size() && !b.empty());
	static const Table table;
	const unsigned left = (a.size() * 9 + 3) / 4 + 1, right = (b.size() * 9 + 3) / 4 + 1;
	const unsigned n = std::max(2048u, std::bit_ceil((left + right) / 2));
	assert(n <= max_length);
	const bool odd = std::countr_zero(n) % 2;
	auto storage = fps_detail::allocate_fps_words((odd ? 8 : 10) * n + 64);
	const Buffer work{storage.get()}, out = work + 2 * n;
	auto *x = reinterpret_cast<unsigned char *>(out.words), *y = x + 4 * n;
	split(a, x, left > n ? 2 * n : n);
	split(b, y, n);
	if (odd) transform<8>(x, y, out, work, n, left > n, table);
	else transform<4>(x, y, out, work, n, left > n, table);
	return collect(out, a.size() + b.size());
}
}
#pragma GCC pop_options
#endif

namespace bigint_detail::fft_product {
inline std::vector<std::uint32_t> try_multiply(const std::vector<std::uint32_t> &a, const std::vector<std::uint32_t> &b) {
#if CP_GCC_LINUX64 && !defined(__FAST_MATH__) && __LDBL_MANT_DIG__ >= 64 && __DBL_MANT_DIG__ == 53
	const auto &large = a.size() < b.size() ? b : a;
	const auto &small = a.size() < b.size() ? a : b;
	if (large.size() < 16 * small.size() && a.size() + b.size() <= (8 * max_length - 16) / 9 &&
		__builtin_cpu_supports("avx2") && __builtin_cpu_supports("fma") && _MM_GET_ROUNDING_MODE() == _MM_ROUND_NEAREST)
		return multiply(large, small);
#else
	(void)a;
	(void)b;
#endif
	return {};
}
}

#line 15 "components/bigint_division.hpp"

namespace bigint_detail::block_division {
using Word = std::uint32_t;
using Wide = std::uint64_t;
using Words = std::vector<Word>;

template <Word R>
inline Word divide_one(const Word *a, Word *q, std::size_t count, Word divisor, Wide rem) {
	static_assert(1 < R && R <= 1000000000);
	if (divisor == 1) {
		if (q != a) std::copy_n(a, count, q);
		return 0;
	}
	const unsigned shift = std::bit_width(divisor) - 2;
	const Wide inv = ((__uint128_t(1) << (64 + shift)) - 1) / divisor + 1;
	for (std::size_t i = count; i--;) {
		const Wide t = rem * R + a[i];
		const Wide high = (__uint128_t(t) * inv) >> 64;
		const Wide digit = high >> shift;
		q[i] = digit;
		rem = Word(t) - Word(digit) * divisor;
	}
	return Word(rem);
}

template <Word R>
inline Wide divide_two(const Word *a, Word *q, std::size_t count, Wide divisor, Wide rem) {
	static_assert(1 < R && R <= 1000000000);
	const Wide inv = ((__uint128_t(R) << 64) - 1) / divisor;
	for (std::size_t i = count; i--;) {
		const Wide digit = (__uint128_t(rem) * inv) >> 64;
		const Wide t = rem * R + a[i] - digit * divisor;
		const bool up = t >= divisor;
		q[i] = digit + up;
		rem = up ? t - divisor : t;
	}
	return rem;
}

struct Workspace {
	fps_detail::FpsWords data;
	std::size_t capacity = 0;

	unsigned *get(std::size_t count) {
		if (capacity < count) {
			data = fps_detail::allocate_fps_words(count);
			capacity = count;
		}
		return data.get();
	}
};

inline std::pair<std::string_view, std::string_view> split_digits(std::string_view a, std::string_view b) {
	if (a.size() < b.size()) return {"0", a};
	if (a.size() == b.size()) {
		const int order = a.compare(b);
		if (order < 0) return {"0", a};
		if (!order) return {"1", "0"};
	}
	if (b.front() != '1' || b.find_first_not_of('0', 1) != b.npos) return {};
	const auto cut = a.size() - b.size() + 1;
	const auto first = a.find_first_not_of('0', cut);
	return {a.substr(0, cut), first == a.npos ? std::string_view("0") : a.substr(first)};
}

#if CP_GCC_LINUX64 && !defined(__FAST_MATH__) && __LDBL_MANT_DIG__ >= 64 && __DBL_MANT_DIG__ == 53
#pragma GCC push_options
_Pragma("GCC target(\"avx2,fma\")")
#pragma GCC optimize("O3", "no-fast-math", "fp-contract=off")

namespace kernel = convolution_mod_detail::mixed::fft;
using kernel::Buffer;
using kernel::Complex;
using kernel::lanes;
using kernel::Table;
using kernel::Vec;
using Signed = std::int64_t;

struct SmallTable {
	kernel::Factors data[512 / lanes];

	SmallTable() {
		for (unsigned i = 0; i < 512; i += lanes) {
			auto build = [&](kernel::Root kernel::Roots::*p) {
				Complex s{};
				for (unsigned j = 0; j < lanes; ++j) {
					auto q = kernel::direct[i + j].*p;
					s.r[j] = q.r;
					s.i[j] = q.i;
				}
				return s;
			};
			data[i / lanes] = {build(&kernel::Roots::a), build(&kernel::Roots::b), build(&kernel::Roots::c)};
		}
	}
};

inline kernel::Factors group_roots(const Table &t, unsigned j) {
	if (j >= 512) return t.group(j);
	static const SmallTable small;
	return small.data[j / lanes];
}

template <bool prepare>
[[gnu::always_inline]] inline void leaf(Buffer x, Buffer y, unsigned j, const Table &p) {
#if defined(__AVX512F__) && defined(__AVX512DQ__)
	auto a = blend(p.at(j), p.at(j + 1)), b = group_roots(p, 4 * j);
	auto q = forward(transpose(forward(split(get4(x, 16)), a)), b);
	if constexpr (prepare)
		put4(x, 16, q);
	else
		put4(x, 16, merge(inverse(transpose(inverse(mult(q, get4(y, 16)), b)), a)));
#else
	auto a = p.at(j), b = group_roots(p, 4 * j);
	auto q = forward(transpose(forward(get4(x, 8), a)), b);
	if constexpr (prepare)
		put4(x, 8, q);
	else
		put4(x, 8, inverse(transpose(inverse(mult(q, get4(y, 8)), b)), a));
#endif
}

template <unsigned n, bool prepare>
inline void subtransform(Buffer x, Buffer y, unsigned j, const Table &t) {
	auto roots = t.at(j);
	forward_stage(x, n, roots);
	for (unsigned i = 0; i < 4; i += n == 64 ? lanes / 4 : 1) {
		const unsigned offset = i * (n / 2);
		if constexpr (n == 64)
			leaf<prepare>(x + offset, y + offset, 4 * j + i, t);
		else
			subtransform<n / 4, prepare>(x + offset, y + offset, 4 * j + i, t);
	}
	if constexpr (!prepare) inverse_stage(x, n, roots);
}

template <bool prepare>
void stage(Buffer x, Buffer y, unsigned j, unsigned n, const Table &t) {
	if (n == 4096) return subtransform<4096, prepare>(x, y, j, t);
	if (n == 1024) return subtransform<1024, prepare>(x, y, j, t);
	if (n == 256) return subtransform<256, prepare>(x, y, j, t);
	if (n == 64) return subtransform<64, prepare>(x, y, j, t);
	const auto roots = t.at(j);
	forward_stage(x, n, roots);
	for (unsigned i = 0; i < 4; ++i) {
		const unsigned offset = i * (n / 2);
		stage<prepare>(x + offset, y + offset, 4 * j + i, n / 4, t);
	}
	if constexpr (!prepare) inverse_stage(x, n, roots);
}

struct Triple {
	Complex a, b, c;
};

template <bool reverse>
[[gnu::always_inline]] inline Triple butterfly3(Triple x, Complex w) {
	const auto k = kernel::broadcast(0.86602540378443864676), half = kernel::broadcast(0.5);
	if constexpr (reverse) {
		x.b = mul_conj(x.b, w);
		x.c = multiply(x.c, w);
	}
	const auto s = x.b + x.c, d = x.b - x.c;
	const Complex z{x.a.r - half * s.r, x.a.i - half * s.i};
	const Complex u{z.r - k * d.i, z.i + k * d.r}, v{z.r + k * d.i, z.i - k * d.r};
	if constexpr (reverse) return {x.a + s, v, u};
	else return {x.a + s, multiply(u, w), mul_conj(v, w)};
}

template <bool odd, bool prepare>
void transform_radix3(const unsigned char *a, Buffer x, Buffer y, Buffer out, unsigned n, bool full, const Table &table) {
	static const auto roots = [] {
		std::array<Complex, 3> t{};
		constexpr double k = 0.86602540378443864676;
		for (unsigned j = 0; j < 3; ++j) {
			for (unsigned i = 0; i < lanes; ++i) {
				const unsigned p = (j * lanes + i) * (odd ? 2 : 1) % 3;
				t[j].r[i] = p ? -0.5 : 1.;
				t[j].i[i] = p == 0 ? 0. : (p == 1 ? k : -k);
			}
		}
		return t;
	}();
	const unsigned step = n / 3;
	for (unsigned j = 0; j < step; j += lanes) {
		auto read = [&](unsigned k) __attribute__((always_inline, target("avx2,fma"))) {
			return fft_product::load_digits(a + 2 * (j + k * step));
		};
		const Triple v{ {read(0), full ? -read(3) : Vec{}},
		                {full ? read(4) : Vec{}, read(1)},
		                {-read(2), full ? read(5) : Vec{}} };
		const auto z = butterfly3<false>(v, roots[j / lanes % 3]);
		put(x + 2 * j, z.a);
		put(x + 2 * (j + step), z.b);
		put(x + 2 * (j + 2 * step), z.c);
	}
	const auto k = kernel::broadcast(0.7071067811865475244);
	for (unsigned t = 0; t < 3; ++t) {
		auto u = x + 2 * step * t, v = y + 2 * step * t;
		if constexpr (!odd) stage<prepare>(u, v, 1, step, table);
		else {
			for (unsigned j = 0; j < step; j += 2 * lanes) {
				const auto a = get(u + j), b = get(u + step + j);
				const Complex r{(b.r - b.i) * k, (b.r + b.i) * k};
				put(u + j, a + r);
				put(u + step + j, a - r);
			}
			stage<prepare>(u, v, 2, step / 2, table);
			stage<prepare>(u + step, v + step, 3, step / 2, table);
			if constexpr (!prepare) {
				for (unsigned j = 0; j < step; j += 2 * lanes) {
					const auto a = get(u + j), b = get(u + step + j), d = a - b;
					put(u + j, a + b);
					put(u + step + j, {(d.r + d.i) * k, (d.i - d.r) * k});
				}
			}
		}
	}
	if constexpr (!prepare) {
		const auto bias = kernel::broadcast(fft_product::rounding_bias), scale = kernel::broadcast(1. / n);
		for (unsigned j = 0; j < step; j += lanes) {
			const Triple v{get(x + 2 * j), get(x + 2 * (j + step)), get(x + 2 * (j + 2 * step))};
			const auto z = butterfly3<true>(v, roots[j / lanes % 3]);
			(out + j).store(bias + scale * z.a.r);
			(out + j + step).store(bias + scale * z.b.i);
			(out + j + 2 * step).store(bias - scale * z.c.r);
			(out + j + 3 * step).store(bias - scale * z.a.i);
			(out + j + 4 * step).store(bias + scale * z.b.r);
			(out + j + 5 * step).store(bias + scale * z.c.i);
		}
	}
}

template <unsigned blocks, bool prepare>
void transform_blocks(const unsigned char *a, Buffer work, Buffer constant, Buffer out, unsigned n, bool full, const Table &table) {
	constexpr unsigned halves = blocks / 4;
	const unsigned step = n / blocks;
	constexpr double c = 0.7071067811865475244;
	for (unsigned i = 0; i < halves; ++i) {
		const auto roots = table.at(halves + i);
		const auto d = kernel::broadcast(i ? -c : c);
		const auto x = work + 2 * (n / halves) * i;
		const auto y = constant + 2 * (n / halves) * i;
		if (full)
			fft_product::start<blocks, true>(a, x, n, roots, d);
		else
			fft_product::start<blocks, false>(a, x, n, roots, d);
		for (unsigned t = 0; t < 4; ++t) {
			const unsigned offset = 2 * step * t;
			stage<prepare>(x + offset, y + offset, blocks + 4 * i + t, step, table);
		}
		if constexpr (!prepare) inverse_stage(x, n / halves, roots);
	}
	if constexpr (!prepare) {
		auto scale = kernel::broadcast(1. / n), bias = kernel::broadcast(fft_product::rounding_bias);
		if constexpr (blocks == 8) {
			auto k = kernel::broadcast(c / n);
			for (unsigned j = 0; j < n / 2; j += lanes) {
				const auto x = get(work + 2 * j), y = get(work + n + 2 * j);
				const auto u = x + y, v = x - y;
				(out + j).store(u.r * scale + bias);
				(out + j + n).store(u.i * scale + bias);
				(out + j + n / 2).store((v.r + v.i) * k + bias);
				(out + j + n + n / 2).store((v.i - v.r) * k + bias);
			}
		} else {
			for (unsigned j = 0; j < n; j += lanes) {
				const auto x = get(work + 2 * j);
				(out + j).store(x.r * scale + bias);
				(out + j + n).store(x.i * scale + bias);
			}
		}
	}
}

template <unsigned radix>
struct Engine {
	static constexpr unsigned B = radix, R = B * B;
	static constexpr Wide bias = 2000000000;

	static_assert((fft_product::max_length + 1ULL) * (B / 2) * (B / 2) * (B + 1) < bias * (R - 1));
	Buffer work, out;

	static void split(const Word *a, Word count, unsigned char *p, Word capacity) {
		assert(count < capacity);
		int carry = 0;
		Word i = 0;
		for (; i + 8 <= count; i += 8) {
			auto x = _mm256_loadu_si256(reinterpret_cast<const __m256i *>(a + i));
			__m256i digits;
			if constexpr (B == 10000) {
				constexpr Wide factor = ((1ull << 45) + 9999) / 10000;
				const auto mult = _mm256_set1_epi32(int(factor));
				const auto even = _mm256_mul_epu32(x, mult), odd = _mm256_mul_epu32(_mm256_srli_epi64(x, 32), mult);
				const auto high = _mm256_blend_epi16(_mm256_srli_epi64(even, 45), _mm256_srli_epi64(odd, 13), 0xcc);
				digits = _mm256_add_epi32(x, _mm256_mullo_epi32(high, _mm256_set1_epi32(65536 - 10000)));
			} else {
				constexpr auto shift = std::countr_zero(B);
				digits = _mm256_or_si256(_mm256_and_si256(x, _mm256_set1_epi32(B - 1)),
				                         _mm256_slli_epi32(_mm256_srli_epi32(x, shift), 16));
			}
			auto mask = _mm256_cmpgt_epi16(digits, _mm256_set1_epi16(B / 2 - 1));
			auto centered = _mm256_sub_epi16(digits, _mm256_and_si256(mask, _mm256_set1_epi16(B)));
			auto prior = _mm256_permute2x128_si256(mask, mask, 8);
			auto prev = _mm256_alignr_epi8(mask, prior, 14);
			prev = _mm256_insert_epi16(prev, -carry, 0);
			_mm256_storeu_si256(reinterpret_cast<__m256i *>(p + 4 * i), _mm256_sub_epi16(centered, prev));
			carry = _mm256_extract_epi16(mask, 15) & 1;
		}
		for (; i < count; ++i) {
			unsigned a0 = a[i] % B, a1 = a[i] / B;
			int c0 = a0 >= B / 2, c1 = a1 >= B / 2;
			std::int16_t d[2] = {std::int16_t(a0 + carry - B * c0), std::int16_t(a1 + c0 - B * c1)};
			std::memcpy(p + 4 * i, d, 4);
			carry = c1;
		}
		std::memcpy(p + 4 * count, &carry, 4);
		std::memset(p + 4 * count + 4, 0, 4 * (capacity - count - 1));
	}

	template <bool prepare>
	void transform(const Word *a, Word count, Word n, Buffer data) const {
		static const Table table;
		assert(n >= 256 && std::has_single_bit(n) && n <= (1u << 18));
		bool full = count >= n / 2;
		auto p = reinterpret_cast<unsigned char *>(out.words);
		split(a, count, p, full ? n : n / 2);
		auto x = prepare ? data : work;
		if (std::countr_zero(n) & 1)
			transform_blocks<8, prepare>(p, x, data, out, n, full, table);
		else
			transform_blocks<4, prepare>(p, x, data, out, n, full, table);
	}

	Signed value(Word i) const {
		constexpr Wide off = std::bit_cast<Wide>(fft_product::rounding_bias);
		Wide v[2];
		std::memcpy(v, out.words + 4 * i, sizeof v);
		return Signed((v[0] - off) + (v[1] - off) * B);
	}
};

template <unsigned B>
struct Division : Engine<B> {
	static_assert(B == 10000 || B == 8192);
	using E = Engine<B>;
	using E::bias;
	using E::R;
	using E::value;
	Buffer divisor_fft, inverse_fft;

	static const Table &factors() {
		static const Table table;
		return table;
	}

	template <bool prepare>
	void transform(const Word *a, Word count, Word n, Buffer data) const {
		if (std::has_single_bit(n)) return E::template transform<prepare>(a, count, n, data);
		assert(n >= 3072 && n <= (1u << 18) && n % 3 == 0 && std::has_single_bit(n / 3));
		auto p = reinterpret_cast<unsigned char *>(this->out.words);
		const bool full = count >= n / 2;
		E::split(a, count, p, full ? n : n / 2);
		auto x = prepare ? data : this->work;
		if (std::countr_zero(n) & 1) return transform_radix3<true, prepare>(p, x, data, this->out, n, full, factors());
		transform_radix3<false, prepare>(p, x, data, this->out, n, full, factors());
	}

	static void decrement(Word *v) {
		while (!*v) *v++ = R - 1;
		--*v;
	}

	static void increment(Word *v) {
		while (*v == R - 1) *v++ = 0;
		++*v;
	}

	static int compare(const Word *a, const Word *b, Word n) {
		while (n--)
			if (a[n] != b[n]) return a[n] > b[n] ? 1 : -1;
		return 0;
	}

	static void trim(Words &v) {
		while (!v.empty() && !v.back()) v.pop_back();
	}

	template <bool large = false>
	static void divide_delayed(Word *a, Word *q, const Word *d, Word n, Word count) {
		assert(count <= 256 && n >= 2);
		alignas(64) Signed scratch[768];
		Signed *v = scratch + 1;
		const Word split = large ? n - 4 : 0;
		const Word top = n - split;
		assert(large ? n >= 512 && count <= 48 : n + count < 768);
		v[-1] = 0;
		for (Word i = 0; i < top + count; ++i) v[i] = a[split + i];
		const double inv = 1. / (d[n - 1] * double(R) + d[n - 2] + (n >= 3 ? double(d[n - 3]) / R : 0.));
		for (Word j = count; j--;) {
			const Signed high = v[j + top] * R + v[j + top - 1];
			const double num = double(high) * R + double(v[j + top - 2]) + double(v[Signed(j) + top - 3]) * (1. / R);
			const int digit = _mm_cvtsd_si32(_mm_set_sd(num * inv));
			assert(digit >= -int(R) && digit <= int(R));
			q[j] = Word(digit);
			v[j + top - 1] = high - Signed(digit) * d[n - 1];
			if (!digit) continue;
			const Word first = large ? split - j : 0;
			Signed *dst = v + (large ? 0 : j);
			const Word *src = d + first;
#pragma GCC ivdep
			for (Word i = 0; i < n - 1 - first; ++i) dst[i] -= Signed(digit) * int(src[i]);
		}
		constexpr Signed offset = 300 * Signed(R);
		Signed carry = 0;
		auto collect = [&](Word *dst, const Signed *src, Word length) __attribute__((always_inline, target("avx2,fma"))) {
			for (Word i = 0; i < length; ++i) {
				const Wide z = Wide(src[i] + carry + offset * R);
				dst[i] = z % R;
				carry = Signed(z / R) - offset;
			}
		};
		for (Word base = 0; base < split;) {
			const Word len = std::min(split - base, 512u);
			auto t = scratch + 64;
			for (Word i = 0; i < len; ++i) t[i] = a[base + i];
			for (Word j = 0; j < count; ++j) {
				const int digit = int(q[j]);
				if (!digit) continue;
				const Word start = j > base ? j - base : 0;
				const Word *src = d + (base + start - j);
#pragma GCC ivdep
				for (Word i = 0; i < len - start; ++i) (t + start)[i] -= Signed(digit) * int(src[i]);
			}
			collect(a + base, t, len);
			base += len;
		}
		collect(a + split, v, top);
		assert(carry == 0 || carry == -1);
		if (carry) {
			Word up = 0;
			for (Word i = 0; i < n; ++i) {
				Word t = a[i] + d[i] + up;
				up = t >= R;
				a[i] = t - R * up;
			}
			assert(up);
		}
		assert(compare(a, d, n) < 0);
		int neg = int(carry);
		for (Word i = 0; i < count; ++i) {
			int t = int(q[i]) + neg;
			neg = t >> 31;
			q[i] = Word(t) + (R & Word(neg));
			assert(q[i] < R);
		}
		assert(!neg);
	}

	static void divide_schoolbook(Word *a, Word *q, const Word *d, Word n, Word count) {
		if (n == 1) {
			a[0] = divide_one<R>(a, q, count, d[0], a[count]);
			return;
		}
		if (n == 2) {
			const Wide divisor = d[1] * Wide(R) + d[0];
			const Wide rem = divide_two<R>(a, q, count, divisor, a[count + 1] * Wide(R) + a[count]);
			a[0] = rem % R;
			a[1] = rem / R;
			return;
		}
		if (n >= 512) return divide_delayed<true>(a, q, d, n, count);
		while (count) {
			const Word block = std::min(count, 256u);
			count -= block;
			divide_delayed(a + count, q + count, d, n, block);
		}
	}

	static Word digit(Signed v, Wide &carry) {
		Wide t = Wide(v) + bias * (R - 1) + carry;
		carry = t / R;
		return Word(t % R);
	}

	static Signed wrap(Signed last, Signed prior) {
		return (last + prior / Signed(R) + Signed(bias * R + R / 2)) / Signed(R) - Signed(bias);
	}

	static Word transform_size(Word required) {
		const Word p = std::max(256u, std::bit_ceil(required));
		return p >= 4096 && required <= 3 * p / 4 ? 3 * p / 4 : p;
	}

	Words inverse(const Word *d, Word n, Word k) const {
		const Word h = std::min(n, k + 4);
		auto top = d + n - h;
		if (k <= 128) {
			Words a(h + k + 2), q(k + 2);
			a[h + k] = 1;
			divide_delayed(a.data(), q.data(), top, h, k + 2);
			decrement(q.data());
			q.resize(k + 1);
			return q;
		}
		const Word r = (k + 1) / 2 + 2, s = k - r + 3;
		assert(h >= s);
		const Words z = inverse(d, n, r);
		const Word m = transform_size(k + 8);
		this->template transform<true>(z.data(), r + 1, m, divisor_fft);
		this->template transform<false>(top, h, m, divisor_fft);
		const Word pos = (h + r) % m;
		const Signed sign = h + r >= m ? -1 : 1;
		auto at = [&](Word i) {
			return (i == pos ? sign : 0) - value(i);
		};
		Wide carry = bias - wrap(at(m - 1), at(m - 2));
		Words t(s + 1);
		for (Word i = 0; i < h - s; ++i) digit(at(i), carry);
		for (Word i = h - s; i <= h; ++i) t[i - (h - s)] = digit(at(i), carry);
		assert(t[s] < 5);
		this->template transform<false>(t.data(), s + 1, m, divisor_fft);
		const Word cut = s + 2 * r - k;
		Words q(k + 1);
		carry = bias;
		for (Word i = 0; i < cut; ++i) digit(value(i), carry);
		for (Word i = 0; i < k - r; ++i) q[i] = digit(value(i + cut), carry);
		for (Word i = 0; i < r + 1; ++i) {
			Signed extra = i < 2 ? value(k - r + cut + i) : 0;
			q[k - r + i] = digit(extra + z[i], carry);
		}
		assert(carry == bias);
		decrement(q.data());
		return q;
	}

	void estimate_quotient(const Word *high, Word *q, Word size, Word k, Word l) const {
		this->template transform<false>(high, size + 2, l, inverse_fft);
		const Word cut = k + 4;
		Wide carry = 0;
		for (Word i = cut - 3; i < cut; ++i) digit(value(i), carry);
		for (Word i = 0; i < size; ++i) q[i] = digit(value(cut + i), carry);
	}

	void remainder(Word *a, const Word *d, Word *q, Word n, Word size, Word m) const {
		this->template transform<false>(q, size, m, divisor_fft);
		const Word length = n + size;
		auto at = [&](Word i) {
			return Signed(i < length ? a[i] : 0) - (i + m < length ? a[i + m] : 0) - value(i);
		};
		Wide carry = bias - wrap(at(m - 1), at(m - 2));
		Word i = 0;
		for (; i + m < length; ++i) a[i] = digit(Signed(a[i]) - a[i + m] - value(i), carry);
		for (; i <= n; ++i) a[i] = digit(Signed(a[i]) - value(i), carry);
		if (a[n] || compare(a, d, n) >= 0) {
			increment(q);
			Word borrow = 0;
			for (Word i = 0; i < n; ++i) {
				Word t = d[i] + borrow;
				borrow = a[i] < t;
				a[i] += R * borrow - t;
			}
			a[n] -= borrow;
		}
		assert(!a[n] && compare(a, d, n) < 0);
	}

	static Word block_count(Word n, Word count, Word m) {
		if (m < 4096) {
			const Word bound = std::min(n - 4, m / 2 - 4);
			const Word chunks = (count + bound - 1) / bound;
			const Word wide = (count + m - 11) / (m - 10);
			return n >= 128 && 2 * chunks > 3 * wide + 2 ? wide : chunks;
		}
		Word best = 0;
		Wide cost = ~Wide(0);
		for (Word p = m; p >= m / 4; p /= 2) {
			for (Word width : {p, 3 * p / 4}) {
				if (width > 1u << 17) continue;
				const Word chunks = (count + width - 11) / (width - 10);
				const Word k = (count + chunks - 1) / chunks;
				const Word product = transform_size(2 * k + 6), reciprocal = transform_size(k + 10);
				const Word rem = transform_size(std::max(n + 2, k + 10));
				const Wide estimate = Wide(rem + product) * (2 * chunks + 1) + 14 * Wide(reciprocal);
				if (estimate < cost) {
					best = chunks;
					cost = estimate;
				}
			}
		}
		return best;
	}

	static std::pair<Words, Words> divide(Words a, const Words &b, Workspace *workspace = nullptr) {
		const Word n = b.size();
		assert(n > 0);
		if (a.size() < n) return {{}, std::move(a)};
		Word count = a.size() - n + 1;
		if (compare(a.data() + count - 1, b.data(), n) < 0) --count;
		if (!count) return {{}, std::move(a)};
		Words q(count);
		a.resize(count + n);
		if (n <= 80 || count <= 48 || (n < 512 && Wide(n) * count <= 40000))
			divide_schoolbook(a.data(), q.data(), b.data(), n, count);
		else {
			const Word bound = std::max(256u, std::bit_ceil(n + 2));
			const Word chunks = block_count(n, count, bound);
			const Word k = (count + chunks - 1) / chunks;
			const Word m = transform_size(std::max(n + 2, k + 10));
			const Word l = transform_size(2 * k + 6);
			assert(k + 10 <= m && l <= 2 * m);
			const Word cap = std::max(l, m);
			Workspace local;
			Buffer buf{(workspace ? *workspace : local).get(8 * cap + 4 * (m + l))};
			Division eng{{buf, buf + 2 * cap}, buf + 4 * cap, buf + 4 * cap + 2 * m};
			Words inv = eng.inverse(b.data(), n, k + 2);
			eng.template transform<true>(b.data(), n, m, eng.divisor_fft);
			eng.template transform<true>(inv.data(), k + 3, l, eng.inverse_fft);
			for (Word first = count; first;) {
				const Word part = std::min(k, first);
				first -= part;
				Word *v = a.data() + first;
				Word length = n + part;
				while (length > n && !v[length - 1]) --length;
				if (length == n && compare(v, b.data(), n) < 0) continue;
				eng.estimate_quotient(v + n - 2, q.data() + first, part, k, l);
				eng.remainder(v, b.data(), q.data() + first, n, part, m);
			}
		}
		a.resize(n);
		trim(a);
		trim(q);
		return {std::move(q), std::move(a)};
	}
};

inline Words to_base_1e8(const Words &a) {
	constexpr Word R = 100000000;
	Word n = a.size(), u = 0, v = 0;
	Words w(n + (n + 7) / 8);
	for (; u + 8 <= n; u += 8, v += 9) {
		Word rem = 0, power = 1;
#pragma GCC unroll 8
		for (Word j = 0; j < 8; ++j) {
			Wide t = Wide(a[u + j]) * power + rem;
			w[v + j] = t % R;
			rem = t / R;
			power *= 10;
		}
		w[v + 8] = rem;
	}
	if (u < n) {
		Word rem = 0, power = 1;
		for (; u < n; ++u, ++v) {
			Wide t = Wide(a[u]) * power + rem;
			w[v] = t % R;
			rem = t / R;
			power *= 10;
		}
		w[v] = rem;
	}
	Division<10000>::trim(w);
	return w;
}

inline Words to_base_1e9(const Words &w) {
	Word n = w.size(), u = 0, v = 0;
	Words a(n - n / 9);
	for (; u + 9 <= n; u += 9, v += 8) {
		Word power = 1;
#pragma GCC unroll 8
		for (Word i = 0; i < 8; ++i) {
			a[v + i] = w[u + i] / power + (w[u + i + 1] % (power * 10)) * (100000000 / power);
			power *= 10;
		}
	}
	for (Word power = 1; u < n; ++u, ++v, power *= 10)
		a[v] = w[u] / power + (u + 1 < n ? w[u + 1] % (power * 10) * (100000000 / power) : 0);
	Division<10000>::trim(a);
	return a;
}

inline std::pair<Words, Words> decimal(const Words &a, const Words &b) {
	auto [q, r] = Division<10000>::divide(to_base_1e8(a), to_base_1e8(b));
	return {to_base_1e9(q), to_base_1e9(r)};
}

#pragma GCC pop_options
#endif

inline std::pair<Words, Words> try_divide(const Words &a, const Words &b) {
#if CP_GCC_LINUX64 && !defined(__FAST_MATH__) && __LDBL_MANT_DIG__ >= 64 && __DBL_MANT_DIG__ == 53
	if (b.size() < 3 || (b.size() < 6 && a.size() < 192)) return {};
	if (a.size() >= b.size() + 5 && b.size() <= ((1u << 18) - 2) * 8 / 9 && a.size() <= (1u << 24) &&
	    __builtin_cpu_supports("avx2") && __builtin_cpu_supports("fma") && _MM_GET_ROUNDING_MODE() == _MM_ROUND_NEAREST)
		return decimal(a, b);
#else
	(void)a;
	(void)b;
#endif
	return {};
}
}


#line 1 "components/convolution_mod_backend.hpp"



namespace convolution_mod_detail { struct FullBackend; }
#ifndef CP_CONVOLUTION_MOD_BACKEND
#define CP_CONVOLUTION_MOD_BACKEND 1
namespace convolution_mod_detail { using DefaultBackend = FullBackend; }
#endif

#line 1 "components/convolution_mod_core.hpp"



#line 1 "components/ntt_mod_core.hpp"



#line 11 "components/ntt_mod_core.hpp"
#if defined(__x86_64__) || defined(__i386__)
#include <immintrin.h>
#endif

namespace ntt_mod_detail {
inline constexpr std::size_t naive_limit = 32;

struct ConvolutionShape {
	std::size_t length, n, block;
	bool blocked;
	ConvolutionShape(std::size_t small, std::size_t large) : length(small + large - 1) {
		blocked = small > naive_limit && large / small >= 8;
		n = std::bit_ceil(blocked ? 2 * small - 1 : length);
		if (blocked && large >= 32768 && 64 < small && small <= 1024 && large / small >= 32) n = 8 * std::bit_ceil(small);
		block = n - small + 1;
	}
};

template <class T>
constexpr std::uint32_t residue(T value, std::uint32_t mod) {
	if constexpr (std::numeric_limits<T>::is_signed) {
		auto r = std::int64_t(value) % mod;
		return r < 0 ? r + mod : r;
	} else return value % mod;
}

#if defined(__x86_64__) || defined(__i386__)
__attribute__((target("avx2"), always_inline))
inline __m256i load256(const void *p) { return _mm256_loadu_si256(static_cast<const __m256i *>(p)); }
__attribute__((target("avx2"), always_inline))
inline void store256(void *p, __m256i x) { _mm256_storeu_si256(static_cast<__m256i *>(p), x); }

#endif

template <std::uint32_t mod> struct Vector;

template <std::uint32_t mod>
constexpr std::uint32_t power(std::uint32_t a, std::uint32_t k) {
	std::uint32_t result = 1;
	for (; k; k >>= 1, a = std::uint64_t(a) * a % mod)
		if (k & 1) result = std::uint64_t(result) * a % mod;
	return result;
}

template <std::uint32_t mod>
std::uint32_t shoup(std::uint32_t value, std::uint32_t factor, std::uint32_t quotient) {
	std::uint32_t q = std::uint64_t(value) * quotient >> 32;
	std::uint32_t result = value * factor - q * mod;
	return result < mod ? result : result - mod;
}

template <std::uint32_t mod, bool inverse = true>
void butterfly(std::uint32_t *a, std::size_t n, std::size_t half,
		const std::uint32_t *roots, const std::uint32_t *quotients) {
	for (std::size_t start = 0; start < n; start += 2 * half)
		for (std::size_t j = 0; j < half; ++j) {
			std::uint32_t x = a[start + j], y = a[start + j + half];
			if constexpr (inverse) y = shoup<mod>(y, roots[j], quotients[j]);
			a[start + j] = x + y < mod ? x + y : x + y - mod;
			std::uint32_t difference = x >= y ? x - y : x + mod - y;
			if constexpr (!inverse) difference = shoup<mod>(difference, roots[j], quotients[j]);
			a[start + j + half] = difference;
		}
}

#if defined(__x86_64__) || defined(__i386__)
template <std::uint32_t mod, bool inverse = true>
[[gnu::target("avx2")]]
void butterfly_avx2(std::uint32_t *a, std::size_t n, std::size_t half,
		const std::uint32_t *roots, const std::uint32_t *quotients) {
	using V = Vector<mod>;
	for (std::size_t start = 0; start < n; start += 2 * half)
		for (std::size_t j = 0; j < half; j += 8) {
			auto x = load256(a + start + j);
			auto y = load256(a + start + j + half);
			auto r = load256(roots + j);
			auto q = load256(quotients + j);
			if constexpr (inverse) y = V::multiply(y, r, q);
			store256(a + start + j, V::add(x, y));
			auto difference = V::subtract(x, y);
			if constexpr (!inverse) difference = V::multiply(difference, r, q);
			store256(a + start + j + half, difference);
		}
}

template <std::uint32_t mod>
struct Vector {
	static constexpr std::uint32_t range = mod < (std::uint32_t(1) << 30) ? 2 * mod : mod;
	__attribute__((target("avx2"), always_inline))
	static inline __m256i add(__m256i x, __m256i y) {
		auto sum = _mm256_add_epi32(x, y);
		return _mm256_min_epu32(sum, _mm256_sub_epi32(sum, _mm256_set1_epi32(range)));
	}
	__attribute__((target("avx2"), always_inline))
	static inline __m256i subtract(__m256i x, __m256i y) {
		auto difference = _mm256_sub_epi32(x, y);
		return _mm256_min_epu32(difference, _mm256_add_epi32(difference, _mm256_set1_epi32(range)));
	}
	__attribute__((target("avx2"), always_inline))
	static inline __m256i multiply(__m256i x, __m256i factor, __m256i quotient) {
		auto even = _mm256_mul_epu32(x, quotient);
		auto odd = _mm256_mul_epu32(_mm256_srli_epi64(x, 32), _mm256_srli_epi64(quotient, 32));
		auto q = _mm256_blend_epi32(_mm256_srli_epi64(even, 32), odd, 0xaa);
		auto result = _mm256_sub_epi32(_mm256_mullo_epi32(x, factor), _mm256_mullo_epi32(q, _mm256_set1_epi32(mod)));
		if constexpr (range == 2 * mod) return result;
		return _mm256_min_epu32(result, _mm256_sub_epi32(result, _mm256_set1_epi32(mod)));
	}
};

template <std::uint32_t mod, bool inverse>
[[gnu::target("avx2")]]
void leaf_avx2(std::uint32_t *a, std::size_t n, const std::uint32_t *roots, const std::uint32_t *quotients) {
	using V = Vector<mod>;
	auto r4 = _mm256_broadcastsi128_si256(_mm_loadu_si128(reinterpret_cast<const __m128i *>(roots + 4)));
	auto q4 = _mm256_broadcastsi128_si256(_mm_loadu_si128(reinterpret_cast<const __m128i *>(quotients + 4)));
	auto r2 = _mm256_setr_epi32(roots[2], roots[3], roots[2], roots[3], roots[2], roots[3], roots[2], roots[3]);
	auto q2 = _mm256_setr_epi32(quotients[2], quotients[3], quotients[2], quotients[3], quotients[2], quotients[3], quotients[2], quotients[3]);
	for (std::size_t i = 0; i < n; i += 8) {
		auto x = load256(a + i);
		if constexpr (!inverse) {
			auto y = _mm256_permute2x128_si256(x, x, 1);
			x = _mm256_blend_epi32(V::add(x, y), V::multiply(V::subtract(y, x), r4, q4), 0xf0);
			y = _mm256_shuffle_epi32(x, 0x4e);
			x = _mm256_blend_epi32(V::add(x, y), V::multiply(V::subtract(y, x), r2, q2), 0xcc);
			y = _mm256_shuffle_epi32(x, 0xb1);
			x = _mm256_blend_epi32(V::add(x, y), V::subtract(y, x), 0xaa);
		} else {
			auto y = _mm256_shuffle_epi32(x, 0xb1);
			x = _mm256_blend_epi32(V::add(x, y), V::subtract(y, x), 0xaa);
			x = _mm256_blend_epi32(x, V::multiply(x, r2, q2), 0xcc);
			y = _mm256_shuffle_epi32(x, 0x4e);
			x = _mm256_blend_epi32(V::add(x, y), V::subtract(y, x), 0xcc);
			x = _mm256_blend_epi32(x, V::multiply(x, r4, q4), 0xf0);
			y = _mm256_permute2x128_si256(x, x, 1);
			x = _mm256_blend_epi32(V::add(x, y), V::subtract(y, x), 0xf0);
		}
		store256(a + i, x);
	}
}

template <std::uint32_t mod, bool inverse>
[[gnu::target("avx2")]]
void pair_avx2(std::uint32_t *a, std::size_t n, std::size_t h, const std::uint32_t *roots, const std::uint32_t *quotients) {
	using V = Vector<mod>;
	for (std::size_t start = 0; start < n; start += 4 * h)
		for (std::size_t j = 0; j < h; j += 8) {
			auto x0 = load256(a + start + j);
			auto x1 = load256(a + start + j + h);
			auto x2 = load256(a + start + j + 2 * h);
			auto x3 = load256(a + start + j + 3 * h);
			auto r0 = load256(roots + 2 * h + j);
			auto q0 = load256(quotients + 2 * h + j);
			auto r1 = load256(roots + 3 * h + j);
			auto q1 = load256(quotients + 3 * h + j);
			auto r2 = load256(roots + h + j);
			auto q2 = load256(quotients + h + j);
			if constexpr (!inverse) {
				auto y0 = V::add(x0, x2), y1 = V::add(x1, x3);
				auto y2 = V::multiply(V::subtract(x0, x2), r0, q0);
				auto y3 = V::multiply(V::subtract(x1, x3), r1, q1);
				x0 = V::add(y0, y1); x1 = V::multiply(V::subtract(y0, y1), r2, q2);
				x2 = V::add(y2, y3); x3 = V::multiply(V::subtract(y2, y3), r2, q2);
			} else {
				x1 = V::multiply(x1, r2, q2); x3 = V::multiply(x3, r2, q2);
				auto y0 = V::add(x0, x1), y1 = V::subtract(x0, x1);
				auto y2 = V::multiply(V::add(x2, x3), r0, q0);
				auto y3 = V::multiply(V::subtract(x2, x3), r1, q1);
				x0 = V::add(y0, y2); x2 = V::subtract(y0, y2);
				x1 = V::add(y1, y3); x3 = V::subtract(y1, y3);
			}
			store256(a + start + j, x0);
			store256(a + start + j + h, x1);
			store256(a + start + j + 2 * h, x2);
			store256(a + start + j + 3 * h, x3);
		}
}

template <std::uint32_t mod>
[[gnu::target("avx2")]]
void build_roots_avx2(std::uint32_t *roots, std::uint32_t *quotients, std::size_t half, std::uint32_t step) {
	std::uint32_t initial[8], w = 1;
	for (int i = 0; i < 8; ++i) {
		initial[i] = w;
		w = std::uint64_t(w) * step % mod;
	}
	auto x = load256(initial);
	auto factor = _mm256_set1_epi32(w), quotient = _mm256_set1_epi32((std::uint64_t(w) << 32) / mod);
	for (std::size_t j = 0; j < half; j += 8) {
		x = _mm256_min_epu32(x, _mm256_sub_epi32(x, _mm256_set1_epi32(mod)));
		store256(roots + j, x);
		for (int k = 0; k < 8; ++k) quotients[j + k] = (std::uint64_t(roots[j + k]) << 32) / mod;
		x = Vector<mod>::multiply(x, factor, quotient);
	}
}
#endif

template <std::uint32_t mod, std::uint32_t root>
struct Plan {
	std::vector<std::uint32_t> roots, quotients;
	explicit Plan(std::size_t n, [[maybe_unused]] bool vectorized = false) : roots(n), quotients(n) {
		static_assert(mod > 2 && mod < (std::uint32_t(1) << 31));
		assert(std::has_single_bit(n) && (mod - 1) % n == 0);
		if (n == 1) return;
		std::size_t half = n / 2;
		std::uint32_t step = power<mod>(root, (mod - 1) / n), w = 1;
#if defined(__x86_64__) || defined(__i386__)
		if (vectorized && half >= 8) build_roots_avx2<mod>(roots.data() + half, quotients.data() + half, half, step);
		else
#endif
		for (std::size_t j = 0; j < half; ++j) {
			roots[half + j] = w;
			quotients[half + j] = (std::uint64_t(w) << 32) / mod;
			w = std::uint64_t(w) * step % mod;
		}
		for (half /= 2; half; half /= 2)
			for (std::size_t j = 0; j < half; ++j) {
				roots[half + j] = roots[2 * half + 2 * j];
				quotients[half + j] = quotients[2 * half + 2 * j];
			}
	}
};

template <std::uint32_t mod, std::uint32_t root>
void forward(std::vector<std::uint32_t> &a, const Plan<mod, root> &plan, [[maybe_unused]] bool vectorized) {
	std::size_t half = a.size() / 2;
#if defined(__x86_64__) || defined(__i386__)
	if (vectorized && a.size() >= 8) {
		for (; half >= 16; half /= 4) pair_avx2<mod, false>(a.data(), a.size(), half / 2, plan.roots.data(), plan.quotients.data());
		if (half == 8) butterfly_avx2<mod, false>(a.data(), a.size(), half, plan.roots.data() + half, plan.quotients.data() + half);
		leaf_avx2<mod, false>(a.data(), a.size(), plan.roots.data(), plan.quotients.data());
		return;
	}
#endif
	for (; half; half /= 2) butterfly<mod, false>(a.data(), a.size(), half, plan.roots.data() + half, plan.quotients.data() + half);
}

template <std::uint32_t mod, std::uint32_t root>
void backward(std::vector<std::uint32_t> &a, const Plan<mod, root> &plan, [[maybe_unused]] bool vectorized) {
	std::size_t half = 1;
#if defined(__x86_64__) || defined(__i386__)
	if (vectorized && a.size() >= 8) {
		leaf_avx2<mod, true>(a.data(), a.size(), plan.roots.data(), plan.quotients.data());
		half = 8;

		for (; 2 * half < a.size(); half *= 4) pair_avx2<mod, true>(a.data(), a.size(), half, plan.roots.data(), plan.quotients.data());
		if (half < a.size()) butterfly_avx2<mod>(a.data(), a.size(), half, plan.roots.data() + half, plan.quotients.data() + half);
		return;
	}
#endif
	for (; half < a.size(); half *= 2) butterfly<mod>(a.data(), a.size(), half, plan.roots.data() + half, plan.quotients.data() + half);
}

#if defined(__x86_64__) || defined(__i386__)
template <std::uint32_t mod>
[[gnu::target("avx2")]]
void scale_avx2(std::uint32_t *a, std::size_t n, std::uint32_t factor, std::uint32_t quotient) {
	auto r = _mm256_set1_epi32(factor), q = _mm256_set1_epi32(quotient);
	for (std::size_t i = 0; i < n; i += 8) {
		auto x = load256(a + i);
		auto y = Vector<mod>::multiply(x, r, q);
		store256(a + i, _mm256_min_epu32(y, _mm256_sub_epi32(y, _mm256_set1_epi32(mod))));
	}
}
#endif

template <std::uint32_t mod>
void scale(std::vector<std::uint32_t> &a, std::uint32_t factor, [[maybe_unused]] bool vectorized) {
	std::uint32_t quotient = (std::uint64_t(factor) << 32) / mod;
#if defined(__x86_64__) || defined(__i386__)
	if (vectorized && a.size() >= 8) {
		scale_avx2<mod>(a.data(), a.size(), factor, quotient);
		return;
	}
#endif
	for (auto &x : a) x = shoup<mod>(x, factor, quotient);
}

template <std::uint32_t mod>
constexpr std::uint32_t negative_inverse = [] {
	std::uint32_t value = mod;
	for (int i = 0; i < 5; ++i) value *= 2 - mod * value;
	return 0 - value;
}();

#if defined(__x86_64__) || defined(__i386__)
template <std::uint32_t mod>
[[gnu::target("avx2")]]
void pointwise_avx2(std::uint32_t *a, const std::uint32_t *b, std::size_t n) {
	auto p = _mm256_set1_epi32(mod), inverse = _mm256_set1_epi32(negative_inverse<mod>);
	for (std::size_t i = 0; i < n; i += 8) {
		auto x = load256(a + i);
		auto y = load256(b + i);
		auto even = _mm256_mul_epu32(x, y);
		auto odd = _mm256_mul_epu32(_mm256_srli_epi64(x, 32), _mm256_srli_epi64(y, 32));
		auto qe = _mm256_mul_epu32(even, inverse), qo = _mm256_mul_epu32(odd, inverse);
		even = _mm256_srli_epi64(_mm256_add_epi64(even, _mm256_mul_epu32(qe, p)), 32);
		odd = _mm256_add_epi64(odd, _mm256_mul_epu32(qo, p));
		x = _mm256_blend_epi32(even, odd, 0xaa);
		x = _mm256_min_epu32(x, _mm256_sub_epi32(x, p));
		store256(a + i, x);
	}
}
#endif

template <std::uint32_t mod>
void pointwise(std::vector<std::uint32_t> &a, const std::vector<std::uint32_t> &b, [[maybe_unused]] bool vectorized) {
#if defined(__x86_64__) || defined(__i386__)
	if (vectorized && a.size() >= 8) {
		pointwise_avx2<mod>(a.data(), b.data(), a.size());
		return;
	}
#endif
	for (std::size_t i = 0; i < a.size(); ++i) {
		std::uint64_t product = std::uint64_t(a[i]) * b[i];
		std::uint32_t q = std::uint32_t(product) * negative_inverse<mod>;
		std::uint32_t value = (product + std::uint64_t(q) * mod) >> 32;
		a[i] = value < mod ? value : value - mod;
	}
}

}


#line 11 "components/convolution_mod_core.hpp"
#include <type_traits>
#line 14 "components/convolution_mod_core.hpp"

namespace convolution_mod_detail {
using Word = std::uint32_t;
struct PortableBackend {
	static constexpr bool accelerated = false, specialized = false;
	struct Storage { Word *get() const { return nullptr; } };
	template <Word... Mods> static Storage workspace(std::size_t, std::size_t) { return {}; }
};
#ifndef CP_CONVOLUTION_MOD_BACKEND
#define CP_CONVOLUTION_MOD_BACKEND 1
using DefaultBackend = PortableBackend;
#endif
template <Word Mod = 0, class T>
std::vector<Word> normalize(const std::vector<T> &a, Word mod = Mod) {
	if constexpr (Mod != 0) mod = Mod;
	std::vector<Word> result(a.size());
	for (std::size_t i = 0; i < a.size(); ++i) result[i] = ntt_mod_detail::residue<T>(a[i], mod);
	return result;
}

template <Word Mod = 0>
std::vector<Word> naive(const std::vector<Word> &small, const std::vector<Word> &large, Word mod = Mod) {
	if constexpr (Mod != 0) mod = Mod;
	std::vector<Word> result(small.size() + large.size() - 1);
	for (std::size_t i = 0; i < small.size(); ++i)
		for (std::size_t j = 0; j < large.size(); ++j)
			result[i + j] = (result[i + j] + std::uint64_t(small[i]) * large[j]) % mod;
	return result;
}

template <Word Mod>
inline constexpr std::size_t ntt_limit = std::size_t(1) << std::countr_zero(Mod - 1);

template <class Backend, Word mod, Word root, class T>
std::vector<Word> multiply_as(const std::vector<T> &a, const std::vector<T> &b, Word factor = 1, Word *workspace = nullptr) {
	const auto &small = a.size() <= b.size() ? a : b;
	const auto &large = a.size() <= b.size() ? b : a;
	const bool square = &a == &b;
	if (small.size() <= ntt_mod_detail::naive_limit) {
		auto x = normalize<mod>(small), y = square ? std::vector<Word>{} : normalize<mod>(large);
		auto result = naive<mod>(x, square ? x : y);
		if (factor != 1) for (auto &v : result) v = std::uint64_t(v) * factor % mod;
		return result;
	}
	const auto [length, n, block, blocked] = ntt_mod_detail::ConvolutionShape(small.size(), large.size());
	(void)workspace;
	if constexpr (Backend::accelerated && mod < (Word(1) << 30))
		if (Backend::enabled(n)) return Backend::template multiply<mod, root>(a, b, factor, workspace);
	std::vector<Word> x(n), y(square ? 0 : n);
	for (std::size_t i = 0; i < small.size(); ++i) x[i] = ntt_mod_detail::residue<T>(small[i], mod);
	bool vectorized = false;
#if defined(__x86_64__) || defined(__i386__)
	vectorized = __builtin_cpu_supports("avx2");
#endif
	ntt_mod_detail::Plan<mod, root> plan(n, vectorized);
	ntt_mod_detail::forward(x, plan, vectorized);
	Word scale = (std::uint64_t(1) << 32) % mod * (mod - (mod - 1) / n) % mod * factor % mod;
	std::vector<Word> result(blocked ? length : 0);
	auto &work = square ? x : y;
	for (std::size_t start = 0; start < large.size(); start += block) {
		std::size_t size = std::min(block, large.size() - start);
		if (!square) {
			for (std::size_t i = 0; i < size; ++i) y[i] = ntt_mod_detail::residue<T>(large[start + i], mod);
			std::fill(y.begin() + size, y.end(), 0);
			ntt_mod_detail::forward(y, plan, vectorized);
		}
		ntt_mod_detail::pointwise<mod>(work, x, vectorized);
		ntt_mod_detail::backward(work, plan, vectorized);
		std::reverse(work.begin() + 1, work.end());
		ntt_mod_detail::scale<mod>(work, scale, vectorized);
		if (!blocked) {
			work.resize(length);
			return std::move(work);
		}
		for (std::size_t i = 0; i < size + small.size() - 1; ++i) {
			Word sum = result[start + i] + work[i];
			result[start + i] = sum < mod ? sum : sum - mod;
		}
	}
	return result;
}
inline constexpr Word p = 754974721, q = 1224736769, r = 2013265921;
inline constexpr __uint128_t modulus = __uint128_t(p) * q * r;
template <class Backend, Word P = p, Word PR = 11, Word Q = q, Word QR = 3, Word R = r, Word RR = 31, class T>
auto multiply_three(const std::vector<T> &a, const std::vector<T> &b, std::array<Word, 3> factor = {1, 1, 1}) {
	auto storage = Backend::template workspace<P, Q, R>(a.size(), b.size());
	return std::array{multiply_as<Backend, P, PR>(a, b, factor[0], storage.get()),
		multiply_as<Backend, Q, QR>(a, b, factor[1], storage.get()),
		multiply_as<Backend, R, RR>(a, b, factor[2], storage.get())};
}

template <Word P, Word Q>
inline std::uint64_t reconstruct_pair(Word a, Word b) {
	static_assert(P < Q && Q < (Word(1) << 31));
	constexpr Word inverse = ntt_mod_detail::power<Q>(P, Q - 2);
	std::uint64_t digit = std::uint64_t(b + Q - a) * inverse % Q;
	return a + std::uint64_t(P) * digit;
}

struct Reconstruction { std::uint64_t low; Word high; };
template <Word P = p, Word Q = q, Word R = r>
inline Reconstruction reconstruct(Word a, Word b, Word c) {
	constexpr Word inverse_pq = ntt_mod_detail::power<R>(std::uint64_t(P) * Q % R, R - 2);
	std::uint64_t low = reconstruct_pair<P, Q>(a, b);
	std::uint64_t y = std::uint64_t(c + R - low % R) * inverse_pq % R;
	return {low, Word(y)};
}
inline __uint128_t restore(Word a, Word b, Word c) {
	auto [low, high] = reconstruct(a, b, c);
	return low + __uint128_t(p) * q * high;
}
#if defined(__x86_64__) || defined(__i386__)
template <Word P, Word Q, Word R>
__attribute__((target("avx2")))
void combine(Word *a, const Word *b, const Word *c, std::size_t n) {
	static_assert(P > 256 && Q > 256 && R > 256 && P + std::uint64_t(Q) + R < (std::uint64_t(1) << 32));
	constexpr Word mod = 1000000007;
	constexpr auto form = [](std::uint64_t x) { return Word(x % mod * ((std::uint64_t(1) << 32) % mod) % mod); };
	constexpr Word px = form(std::uint64_t(Q) * R), py = form(std::uint64_t(P) * R), pz = form(std::uint64_t(P) * Q);
	constexpr Word wrap = form(mod - std::uint64_t(P) * Q % mod * R % mod);
	const auto p = _mm256_set1_epi32(mod), inverse = _mm256_set1_epi32(ntt_mod_detail::negative_inverse<mod>);
	auto restore = [&](__m256i x, __m256i y, __m256i z) __attribute__((target("avx2"), always_inline)) {
		auto reduce = [&](__m256i a, __m256i b, __m256i c) __attribute__((target("avx2"), always_inline)) {
			auto dot = [=](Word x, Word y, Word z) __attribute__((target("avx2"), always_inline)) {
				auto ab = _mm256_add_epi64(_mm256_mul_epu32(a, _mm256_set1_epi32(x)), _mm256_mul_epu32(b, _mm256_set1_epi32(y)));
				return _mm256_add_epi64(ab, _mm256_mul_epu32(c, _mm256_set1_epi32(z)));
			};
			constexpr auto m = std::uint64_t(1) << 40;
			auto t = _mm256_srli_epi64(_mm256_add_epi64(dot(m / P + 1, m / Q + 1, m / R + 1), _mm256_set1_epi64x(m / 2)), 40);
			auto s = dot(px, py, pz);
			s = _mm256_add_epi64(s, _mm256_mul_epu32(t, _mm256_set1_epi32(wrap)));
			return _mm256_add_epi64(s, _mm256_mul_epu32(_mm256_mul_epu32(s, inverse), p));
		};
		auto even = reduce(x, y, z);
		auto odd = reduce(_mm256_srli_epi64(x, 32), _mm256_srli_epi64(y, 32), _mm256_srli_epi64(z, 32));
		x = _mm256_blend_epi32(_mm256_srli_epi64(even, 32), odd, 0xaa);
		return _mm256_min_epu32(x, _mm256_sub_epi32(x, p));
	};
	std::size_t i = 0;
	for (; n - i >= 8; i += 8)
		ntt_mod_detail::store256(a + i, restore(ntt_mod_detail::load256(a + i), ntt_mod_detail::load256(b + i), ntt_mod_detail::load256(c + i)));
	if (i < n) {
		const auto mask = _mm256_cmpgt_epi32(_mm256_set1_epi32(n - i), _mm256_setr_epi32(0, 1, 2, 3, 4, 5, 6, 7));
		auto load = [=](const Word *p) __attribute__((target("avx2"), always_inline)) {
			return _mm256_maskload_epi32(reinterpret_cast<const int *>(p + i), mask);
		};
		_mm256_maskstore_epi32(reinterpret_cast<int *>(a + i), mask, restore(load(a), load(b), load(c)));
	}
}
#endif
template <class Backend, Word P, Word PR, Word Q, Word QR, Word R, Word RR>
std::vector<Word> modular_as(const std::vector<Word> &a, const std::vector<Word> &b, Word mod) {
#if defined(__x86_64__) || defined(__i386__)
	if constexpr (P + std::uint64_t(Q) + R < (std::uint64_t(1) << 32)) {
		if (mod == 1000000007 && __uint128_t(std::min(a.size(), b.size())) * (mod - 1) * (mod - 1) * 4 < __uint128_t(P) * Q * R && __builtin_cpu_supports("avx2")) {
			constexpr std::array factor{ntt_mod_detail::power<P>(std::uint64_t(Q) * R % P, P - 2),
				ntt_mod_detail::power<Q>(std::uint64_t(P) * R % Q, Q - 2), ntt_mod_detail::power<R>(std::uint64_t(P) * Q % R, R - 2)};
			auto [x, y, z] = multiply_three<Backend, P, PR, Q, QR, R, RR>(a, b, factor);
			combine<P, Q, R>(x.data(), y.data(), z.data(), x.size());
			return std::move(x);
		}
	}
#endif
	auto [x, y, z] = multiply_three<Backend, P, PR, Q, QR, R, RR>(a, b);
	std::uint64_t pq_mod = std::uint64_t(P) * Q % mod;
	for (std::size_t i = 0; i < x.size(); ++i) {
		auto [low, high] = reconstruct<P, Q, R>(x[i], y[i], z[i]);
		x[i] = (low % mod + pq_mod * high) % mod;
	}
	return std::move(x);
}

template <class T, class Backend = DefaultBackend>
std::vector<T> convolution_integer(const std::vector<T> &a, const std::vector<T> &b) {
	static_assert(std::numeric_limits<T>::is_integer && sizeof(T) <= 8);
	if (a.empty() || b.empty()) return {};
	assert(a.size() + b.size() - 1 <= std::size_t(1) << 24);
	auto [x, y, z] = multiply_three<Backend>(a, b);
	std::vector<T> result(x.size());
	for (std::size_t i = 0; i < x.size(); ++i) {
		auto value = restore(x[i], y[i], z[i]);
		if constexpr (std::numeric_limits<T>::is_signed) {
			__int128_t v = value > modulus / 2 ? __int128_t(value) - __int128_t(modulus) : __int128_t(value);
			assert(std::numeric_limits<T>::lowest() <= v && v <= std::numeric_limits<T>::max());
			result[i] = T(v);
		} else {
			assert(value <= std::numeric_limits<T>::max());
			result[i] = T(value);
		}
	}
	return result;
}

template <class T, class Backend = DefaultBackend>
std::vector<std::uint32_t> convolution_mod(const std::vector<T> &a, const std::vector<T> &b, std::uint32_t mod) {
	static_assert(std::numeric_limits<T>::is_integer && sizeof(T) <= 8);
	assert(mod > 0);
	if (a.empty() || b.empty()) return {};
	const auto length = a.size() + b.size() - 1;
	assert(length <= std::size_t(1) << 24);
	if (mod == 1) return std::vector<Word>(length);
	constexpr Word P = 167772161, Q = 469762049, R = 754974721;
	if (mod == P) return multiply_as<Backend, P, 3>(a, b);
	if (mod == Q) return multiply_as<Backend, Q, 3>(a, b);
	if (mod == R) return multiply_as<Backend, R, 11>(a, b);
	if (mod == 998244353 && length <= ntt_limit<998244353>) return multiply_as<Backend, 998244353, 3>(a, b);
	if (mod == 924844033 && length <= ntt_limit<924844033>) return multiply_as<Backend, 924844033, 5>(a, b);

	const auto &small = a.size() <= b.size() ? a : b;
	const auto &large = a.size() <= b.size() ? b : a;
	if constexpr (Backend::accelerated)
		if (mod == 1000000007 && &a != &b && Backend::Dense::fits(a.size(), b.size())) return Backend::Dense::run(large, small);
	auto x = normalize(small, mod), y = &a == &b ? std::vector<Word>{} : normalize(large, mod);
	const auto &other = &a == &b ? x : y;
	if (x.size() <= ntt_mod_detail::naive_limit) return naive(x, other, mod);
	if constexpr (std::is_same_v<Backend, PortableBackend>) {
		const Word u = *std::max_element(x.begin(), x.end());
		if (!u) return std::vector<Word>(length);
		const Word v = &a == &b ? u : *std::max_element(other.begin(), other.end());
		if (!v) return std::vector<Word>(length);
		const __uint128_t limit = __uint128_t(x.size()) * u * v;
		if (limit < std::uint64_t(Q) * R) {
			auto result = multiply_as<Backend, R, 11>(x, other);
			if (limit < R) {
				if (limit >= mod) for (auto &w : result) w %= mod;
			} else {
				auto low = multiply_as<Backend, Q, 3>(x, other);
				for (std::size_t i = 0; i < length; ++i)
					result[i] = reconstruct_pair<Q, R>(low[i], result[i]) % mod;
			}
			return result;
		}
	}
	const __uint128_t bound = __uint128_t(x.size()) * (mod - 1) * (mod - 1);
	if constexpr (Backend::specialized)
		if (Backend::fits(bound)) return Backend::convolution(x, other, mod, bound);
	if (bound < __uint128_t(P) * Q * R)
		return modular_as<Backend, P, 3, Q, 3, R, 11>(x, other, mod);
	return modular_as<Backend, p, 11, q, 3, r, 31>(x, other, mod);
}

}

using convolution_mod_detail::convolution_integer;
using convolution_mod_detail::convolution_mod;


#line 1 "components/ntt_mod.hpp"



#line 5 "components/ntt_mod.hpp"

namespace ntt_mod_detail {
inline void bit_reverse(std::vector<std::uint32_t> &a) {
	for (std::size_t i = 1, j = 0; i < a.size(); ++i) {
		std::size_t bit = a.size() >> 1;
		for (; j & bit; bit >>= 1) j ^= bit;
		j ^= bit;
		if (i < j) std::swap(a[i], a[j]);
	}
}

template <std::uint32_t mod, std::uint32_t root>
void transform(std::vector<std::uint32_t> &a, bool inverse, bool vectorized) {
	Plan<mod, root> plan(a.size(), vectorized);
	if (inverse) {
		bit_reverse(a);
		backward(a, plan, vectorized);
		std::reverse(a.begin() + 1, a.end());
		scale<mod>(a, mod - (mod - 1) / a.size(), vectorized);
	} else {
		forward(a, plan, vectorized);
		if constexpr (mod < (std::uint32_t(1) << 30)) for (auto &x : a) if (x >= mod) x -= mod;
		bit_reverse(a);
	}
}

}

template <std::uint32_t mod, std::uint32_t root>
void ntt_mod(std::vector<std::uint32_t> &a, bool inverse = false) {
	bool vectorized = false;
#if defined(__x86_64__) || defined(__i386__)
	vectorized = __builtin_cpu_supports("avx2");
#endif
	ntt_mod_detail::transform<mod, root>(a, inverse, vectorized);
}


#line 1 "components/convolution_mod_crt.hpp"



#line 1 "components/ntt_mod_lazy.hpp"



#line 1 "components/ntt_mod_blocked.hpp"


#line 5 "components/ntt_mod_blocked.hpp"
#if defined(__linux__) && defined(__x86_64__) && defined(__GNUC__) && !defined(__clang__)
#pragma GCC push_options
#pragma GCC optimize("O3")
_Pragma("GCC target(\"avx2\")")
namespace ntt_mod_detail {
template <std::uint32_t P, std::uint32_t Root>
class Blocked {
	using Word = std::uint32_t;
	using Vec = __m256i;
	static_assert(P < (Word(1) << 30));
	static constexpr Word neg_inverse = negative_inverse<P>;
	static constexpr Word radix = (std::uint64_t(1) << 32) % P;
	static constexpr Word quotient(Word x) { return (std::uint64_t(x) << 32) / P; }
	static constexpr Word product(Word x, Word y) { return std::uint64_t(x) * y % P; }
	static Vec broadcast(Word x) { return _mm256_set1_epi32(x); }
	static Vec add(Vec x, Vec y) { return _mm256_add_epi32(x, y); }
	static Vec diff(Vec x, Vec y) { return _mm256_sub_epi32(add(x, broadcast(2 * P)), y); }
	static Vec reduce(Vec x, Word bound) { return _mm256_min_epu32(x, _mm256_sub_epi32(x, broadcast(bound))); }
	static Vec low(Vec x) { return reduce(x, 2 * P); }
	static Vec canonical(Vec x) { return reduce(low(x), P); }
	static Vec load(const Word *p) { return _mm256_load_si256(reinterpret_cast<const Vec*>(p)); }
	static void store(Word *p, Vec x) { _mm256_store_si256(reinterpret_cast<Vec*>(p), x); }
	struct Factor {
		Vec w, q;
		explicit Factor(Word x) : w(broadcast(x)), q(broadcast(quotient(x))) {}
		Factor(Word x, Word y) : w(broadcast(x)), q(broadcast(y)) {}
	};
	static Vec times(Vec x, const Factor &f) {
		auto even = _mm256_mul_epu32(x, f.q);
		auto odd = _mm256_mul_epu32(_mm256_srli_epi64(x, 32), f.q);
		auto q = _mm256_blend_epi32(_mm256_srli_epi64(even, 32), odd, 0xaa);
		return _mm256_sub_epi32(_mm256_mullo_epi32(x, f.w), _mm256_mullo_epi32(q, broadcast(P)));
	}
	static Vec montgomery(Vec even, Vec odd) {
		const Vec ni = broadcast(neg_inverse), p = broadcast(P);
		even = _mm256_add_epi64(even, _mm256_mul_epu32(_mm256_mul_epu32(even, ni), p));
		odd = _mm256_add_epi64(odd, _mm256_mul_epu32(_mm256_mul_epu32(odd, ni), p));
		return _mm256_blend_epi32(_mm256_srli_epi64(even, 32), odd, 0xaa);
	}
	static std::size_t slot(std::size_t k) { return (k >> 3 << 4) | (k & 7); }
	static Factor entry(const Word *r, std::size_t k) { return Factor(r[slot(k)], r[slot(k) + 8]); }
	static void build_table(Word *r, std::size_t count, bool inverse) {
		r[0] = 1; r[8] = quotient(1);
		for (std::size_t h = 1; h < count; h *= 2) {
			Word root = power<P>(Root, (P - 1) / (4 * h));
			if (inverse) root = power<P>(root, P - 2);
			if (h < 8) for (std::size_t j = 0; j < h; ++j) {
				Word x = product(r[slot(j)], root);
				r[slot(h + j)] = x; r[slot(h + j) + 8] = quotient(x);
			} else {
				const Factor by(root), to_radix(radix);
				for (std::size_t j = 0; j < h; j += 8) {
					const Vec x = reduce(times(load(r + slot(j)), by), P);
					const Vec xr = reduce(times(x, to_radix), P);
					store(r + slot(h + j), x);
					store(r + slot(h + j) + 8, _mm256_mullo_epi32(xr, broadcast(neg_inverse)));
				}
			}
		}
	}
	template <bool inverse, bool identity, class Ops>
	static void stage(typename Ops::Vec *a, std::size_t h, const Word *r, std::size_t k) {
		const auto x = Ops::entry(r, k), y = Ops::entry(r, 2 * k), z = Ops::entry(r, 2 * k + 1);
		for (std::size_t j = 0; j < h; ++j) {
			const auto f0 = a[j], f1 = a[j + h], f2 = a[j + 2 * h], f3 = a[j + 3 * h];
			if constexpr (inverse) {
				const auto ab = Ops::low(Ops::add(f0, f1)), cd = Ops::low(Ops::add(f2, f3));
				const auto amb = identity ? Ops::low(Ops::diff(f0, f1)) : Ops::times(Ops::diff(f0, f1), y);
				const auto cmd = Ops::times(Ops::diff(f2, f3), z);
				a[j] = Ops::low(Ops::add(ab, cd));
				a[j + h] = Ops::low(Ops::add(amb, cmd));
				a[j + 2 * h] = identity ? Ops::low(Ops::diff(ab, cd)) : Ops::times(Ops::diff(ab, cd), x);
				a[j + 3 * h] = identity ? Ops::low(Ops::diff(amb, cmd)) : Ops::times(Ops::diff(amb, cmd), x);
			} else {
				const auto f0l = Ops::low(f0), f1l = Ops::low(f1);
				const auto xc = identity ? Ops::low(f2) : Ops::times(f2, x), xd = identity ? Ops::low(f3) : Ops::times(f3, x);
				const auto ac = Ops::low(Ops::add(f0l, xc)), amc = Ops::low(Ops::diff(f0l, xc));
				const auto bd = identity ? Ops::low(Ops::add(f1l, xd)) : Ops::times(Ops::add(f1l, xd), y);
				const auto bmd = Ops::times(Ops::diff(f1l, xd), z);
				a[j] = Ops::add(ac, bd);
				a[j + h] = Ops::diff(ac, bd);
				a[j + 2 * h] = Ops::add(amc, bmd);
				a[j + 3 * h] = Ops::diff(amc, bmd);
			}
		}
	}
	template <bool inverse, class Ops = Blocked>
	static void stage(typename Ops::Vec *a, std::size_t h, const Word *r, std::size_t k) {
		if (k) stage<inverse, false, Ops>(a, h, r, k);
		else stage<inverse, true, Ops>(a, h, r, k);
	}
	static void forward_h1(Vec (&f)[4], const Word *r, std::size_t g) {
		const Factor x = entry(r, g), y = entry(r, 2 * g), z = entry(r, 2 * g + 1);
		const Vec a = low(f[0]), b = low(f[1]), c = times(f[2], x), d = times(f[3], x);
		const Vec ac = low(add(a, c)), amc = low(diff(a, c));
		const Vec bd = times(add(b, d), y), bmd = times(diff(b, d), z);
		f[0] = add(ac, bd); f[1] = diff(ac, bd); f[2] = add(amc, bmd); f[3] = diff(amc, bmd);
	}
	static void inverse_h1(Vec (&f)[4], const Word *r, std::size_t g) {
		const Factor x = entry(r, g), y = entry(r, 2 * g), z = entry(r, 2 * g + 1);
		const Vec ab = low(add(f[0], f[1])), cd = low(add(f[2], f[3]));
		const Vec amb = times(diff(f[0], f[1]), y), cmd = times(diff(f[2], f[3]), z);
		f[0] = low(add(ab, cd)); f[1] = low(add(amb, cmd));
		f[2] = times(diff(ab, cd), x); f[3] = times(diff(amb, cmd), x);
	}
	struct alignas(32) Window { Word word[24]; };
	static void prepare(Word *a, std::size_t g, const Word *r, Window (&w)[4], bool transformed) {
		Vec f[4] = {load(a), load(a + 8), load(a + 16), load(a + 24)};
		if (!transformed) forward_h1(f, r, g);
		const Factor y = entry(r, 2 * g), z = entry(r, 2 * g + 1);
		for (int t = 0; t < 4; ++t) {
			f[t] = canonical(f[t]);
			w[t].word[16] = 0;
			store(w[t].word + 8, f[t]);
			const Vec wa = times(f[t], t < 2 ? y : z);
			store(w[t].word, reduce(t % 2 ? _mm256_sub_epi32(broadcast(2 * P), wa) : wa, P));
		}
	}
	template <bool lazy = false>
	static Vec leaf_product(const Window &w, const Word *b) {
		Vec even = _mm256_setzero_si256(), odd = even;
#pragma GCC unroll 8
		for (int i = 0; i < 8; ++i) {
			const Vec bi = broadcast(b[i]);
			const Vec lo = _mm256_loadu_si256(reinterpret_cast<const Vec*>(w.word + 8 - i));
			const Vec hi = _mm256_loadu_si256(reinterpret_cast<const Vec*>(w.word + 9 - i));
			even = _mm256_add_epi64(even, _mm256_mul_epu32(lo, bi));
			odd = _mm256_add_epi64(odd, _mm256_mul_epu32(hi, bi));
		}
		const Vec result = montgomery(even, odd);
		return lazy ? result : low(result);
	}
	template <bool multiplying, bool transformed = false>
	void bottom(Word *a, const Word *b, std::size_t count, std::size_t first) const {
		if constexpr (multiplying) {
			Window w[2][4];
			prepare(a, first, roots_, w[0], transformed);
			for (std::size_t j = 0; j < count; ++j, a += 32, b += 32) {
				if (j + 1 < count) prepare(a + 32, first + j + 1, roots_, w[(j + 1) & 1], transformed);
				Vec f[4];
				for (int t = 0; t < 4; ++t) f[t] = leaf_product(w[j & 1][t], b + 8 * t);
				inverse_h1(f, inverse_, first + j);
				for (int t = 0; t < 4; ++t) store(a + 8 * t, f[t]);
			}
		} else for (std::size_t j = 0; j < count; ++j, a += 32) {
			Vec f[4] = {load(a), load(a + 8), load(a + 16), load(a + 24)};
			forward_h1(f, roots_, first + j);
			for (int t = 0; t < 4; ++t) store(a + 8 * t, canonical(f[t]));
		}
	}
	template <bool multiplying, bool transformed = false, class Ops = Blocked>
	void visit(Word *a, const Word *b, std::size_t nv, std::size_t k) const {
		using Lane = typename Ops::Vec;
		constexpr auto width = sizeof(Lane) / sizeof(Vec);
		if (nv > 256) {
			const std::size_t h = nv / 4;
			if constexpr (!transformed) stage<false, Ops>(reinterpret_cast<Lane *>(a), h / width, roots_, k);
			for (std::size_t t = 0; t < 4; ++t)
				visit<multiplying, transformed, Ops>(a + 8 * t * h, multiplying ? b + 8 * t * h : b, h, 4 * k + t);
			if constexpr (multiplying) stage<true, Ops>(reinterpret_cast<Lane *>(a), h / width, inverse_, k);
			return;
		}
		if constexpr (!transformed)
			for (std::size_t h = nv / 4; h >= 4; h /= 4)
				for (std::size_t j = 0, g = k * (nv / (4 * h)); j < nv; j += 4 * h, ++g)
					stage<false, Ops>(reinterpret_cast<Lane *>(a + 8 * j), h / width, roots_, g);
		bottom<multiplying, transformed>(a, b, nv / 4, k * (nv / 4));
		if constexpr (multiplying)
			for (std::size_t h = 4; h < nv; h *= 4)
				for (std::size_t j = 0, g = k * (nv / (4 * h)); j < nv; j += 4 * h, ++g)
					stage<true, Ops>(reinterpret_cast<Lane *>(a + 8 * j), h / width, inverse_, g);
	}
	template <bool multiplying, bool transformed = false>
	void run(Word *a, const Word *b, Word factor) const {
		const std::size_t nv = n_ / 8;
		auto *v = reinterpret_cast<Vec*>(a);
		if (std::countr_zero(nv) % 2 == 0) {
			const std::size_t h = nv / 4;
			if constexpr (!transformed) stage<false>(v, h, roots_, 0);
			for (std::size_t t = 0; t < 4; ++t) visit<multiplying, transformed>(a + 8 * t * h, multiplying ? b + 8 * t * h : b, h, t);
			if constexpr (multiplying) {
				const Factor z = entry(inverse_, 1), s(factor);
				for (std::size_t j = 0; j < h; ++j) {
					const Vec p0 = v[j], p1 = v[j + h], p2 = v[j + 2 * h], p3 = v[j + 3 * h];
					const Vec ab = low(add(p0, p1)), cd = low(add(p2, p3));
					const Vec amb = low(diff(p0, p1)), cmd = times(diff(p2, p3), z);
					v[j] = reduce(times(add(ab, cd), s), P); v[j + h] = reduce(times(add(amb, cmd), s), P);
					v[j + 2 * h] = reduce(times(diff(ab, cd), s), P); v[j + 3 * h] = reduce(times(diff(amb, cmd), s), P);
				}
			}
		} else {
			const std::size_t h = nv / 2;
			if constexpr (!transformed) for (std::size_t j = 0; j < h; ++j) {
				const Vec x = v[j], y = v[j + h];
				v[j] = add(x, y); v[j + h] = diff(x, y);
			}
			visit<multiplying, transformed>(a, b, h, 0); visit<multiplying, transformed>(a + 8 * h, multiplying ? b + 8 * h : b, h, 1);
			if constexpr (multiplying) {
				const Factor s(factor);
				for (std::size_t j = 0; j < h; ++j) {
					const Vec x = v[j], y = v[j + h];
					v[j] = reduce(times(add(x, y), s), P); v[j + h] = reduce(times(diff(x, y), s), P);
				}
			}
		}
	}
	std::size_t n_;
	fps_detail::FpsWords table_;
	Word *roots_, *inverse_;
	struct Lazy;
public:
	void multiply_lazy(const Word *left, const Word *right, Word *out, Word *work, Word factor, bool full) const {
		Lazy{roots_, inverse_}.run(left, right, out, work, n_, factor, full);
	}
	static constexpr std::size_t table_words(std::size_t n) { return n / 4 + 64; }
	explicit Blocked(std::size_t n, Word *workspace = nullptr) : n_(n), table_(workspace ? fps_detail::FpsWords{} : fps_detail::allocate_fps_words(table_words(n))), roots_(workspace ? workspace : table_.get()), inverse_(roots_ + n / 8 + 32) {
		assert(std::has_single_bit(n) && n >= 64 && (P - 1) % (n / 8) == 0);
		build_table(roots_, n / 16, false); build_table(inverse_, n / 16, true);
	}
	void forward(Word *a) const { run<false>(a, nullptr, 0); }
	void square(Word *a, Word factor = 1) const {
		Word scale = product(product(power<P>(n_ / 8, P - 2), radix), factor);
		run<true, true>(a, a, scale);
	}
	void multiply(Word *a, const Word *b, Word factor = 1) const {
		Word scale = product(product(power<P>(n_ / 8, P - 2), radix), factor);
		run<true>(a, b, scale);
	}
};
inline constexpr std::size_t blocked_workspace_words(std::size_t n) { return 2 * n + n / 4 + 96; }
template <std::uint32_t P, std::uint32_t Root, class T>
std::vector<std::uint32_t> multiply_blocked(const std::vector<T> &a, const std::vector<T> &b, std::uint32_t factor, std::uint32_t *workspace = nullptr) {
	using Word = std::uint32_t;
	const auto &small = a.size() <= b.size() ? a : b;
	const auto &large = a.size() <= b.size() ? b : a;
	const bool square = &a == &b;
	const auto [length, n, block, blocked] = ConvolutionShape(small.size(), large.size());
	auto own = workspace ? fps_detail::FpsWords{} : fps_detail::allocate_fps_words(blocked_workspace_words(n));
	Word *x = workspace ? workspace : own.get(), *y = x + n + 16;
	Blocked<P, Root> plan(n, y + n + 16);
	for (std::size_t i = 0; i < small.size(); ++i) y[i] = residue<T>(small[i], P);
	std::fill(y + small.size(), y + n, 0);
	plan.forward(y);
	if (square) {
		plan.square(y, factor);
		return std::vector<Word>(y, y + length);
	}
	std::vector<Word> result(blocked ? length : 0);
	for (std::size_t start = 0; start < large.size(); start += block) {
		const std::size_t size = std::min(block, large.size() - start);
		for (std::size_t i = 0; i < size; ++i) x[i] = residue<T>(large[start + i], P);
		std::fill(x + size, x + n, 0);
		plan.multiply(x, y, factor);
		if (!blocked) return std::vector<Word>(x, x + length);
		for (std::size_t i = 0; i < size + small.size() - 1; ++i) {
			Word sum = result[start + i] + x[i];
			result[start + i] = sum < P ? sum : sum - P;
		}
	}
	return result;
}

}
#pragma GCC pop_options
#endif

#line 5 "components/ntt_mod_lazy.hpp"

#if defined(__linux__) && defined(__x86_64__) && defined(__GNUC__) && !defined(__clang__)
#pragma GCC push_options
#pragma GCC optimize("O3")
_Pragma("GCC target(\"avx2\")")
namespace ntt_mod_detail {

template <std::uint32_t P, std::uint32_t Root>
struct Blocked<P, Root>::Lazy {
	static_assert(127000000 <= P && P < (1u << 27));
	static_assert((P - 1) % (1u << 17) == 0);
	static_assert((1ull << 27) + 31 * ((1ull << 27) - P) <= 3ull * P);
	static_assert(8ull * 9 * P < 3ull << 32);

	const Word *roots, *inverse;

	static Vec squeeze(Vec x) {
		return _mm256_sub_epi32(x, _mm256_mullo_epi32(_mm256_srli_epi32(x, 27), broadcast(P)));
	}
	static Vec sub4(Vec x, Vec y) { return _mm256_sub_epi32(add(x, broadcast(4 * P)), y); }
	static Vec sub8(Vec x, Vec y) { return _mm256_sub_epi32(add(x, broadcast(8 * P)), y); }

	template <bool shrink>
	static void forward(Vec *a, std::size_t h, const Factor &x, const Factor &y, const Factor &z) {
		for (std::size_t i = 0; i < h; ++i) {
			const Vec u = shrink ? reduce(a[i], 16 * P) : a[i], v = a[i + h];
			const Vec c = times(a[i + 2 * h], x), d = times(a[i + 3 * h], x);
			const Vec s = add(u, c), t = diff(u, c), r = times(add(v, d), y), q = times(diff(v, d), z);
			a[i] = add(s, r); a[i + h] = diff(s, r);
			a[i + 2 * h] = add(t, q); a[i + 3 * h] = diff(t, q);
		}
	}
	template <std::size_t H>
	void pair(Vec *a, Vec *b, std::size_t k, std::size_t h = H) const {
		const Factor x = entry(roots, k), y = entry(roots, 2 * k), z = entry(roots, 2 * k + 1);
		forward<H == 64>(a, h, x, y, z);
		forward<H == 64>(b, h, x, y, z);
	}
	void backward(Vec *a, std::size_t h, std::size_t k) const {
		const Factor x = entry(inverse, k), y = entry(inverse, 2 * k), z = entry(inverse, 2 * k + 1);
		for (std::size_t i = 0; i < h; ++i) {
			const Vec s = add(a[i], a[i + h]), t = add(a[i + 2 * h], a[i + 3 * h]);
			const Vec r = times(sub4(a[i], a[i + h]), y), q = times(sub4(a[i + 2 * h], a[i + 3 * h]), z);
			a[i] = reduce(reduce(add(s, t), 8 * P), 4 * P); a[i + h] = add(r, q);
			a[i + 2 * h] = times(sub8(s, t), x); a[i + 3 * h] = times(diff(r, q), x);
		}
	}
	struct Batch {
		Window w[4];
		alignas(32) Word b[32];
	};
	[[gnu::always_inline]] void prepare(Batch &buf, const Vec *a, const Vec *b, std::size_t k) const {
		Vec f[4] = {a[0], a[1], a[2], a[3]}, g[4] = {b[0], b[1], b[2], b[3]};
		pair<1>(f, g, k);
#pragma GCC unroll 4
		for (int t = 0; t < 4; ++t) {
			const Vec l = squeeze(f[t]), r = squeeze(g[t]);
			const Vec w = times(l, entry(roots, 2 * k + t / 2));
			buf.w[t].word[16] = 0;
			store(buf.w[t].word, t % 2 ? _mm256_sub_epi32(broadcast(2 * P), w) : w);
			store(buf.w[t].word + 8, l);
			store(buf.b + 8 * t, r);
		}
	}
	[[gnu::noinline]] void bottom(Vec *a, Vec *b, std::size_t n, std::size_t k) const {
		Batch buf[2];
		prepare(buf[0], a, b, k);
		for (std::size_t i = 0; i < n; i += 4, ++k) {
			const auto j = i / 4 % 2;
			if (i + 4 < n) prepare(buf[j ^ 1], a + i + 4, b + i + 4, k + 1);
			Vec v[4];
#pragma GCC unroll 4
			for (int t = 0; t < 4; ++t) v[t] = leaf_product<true>(buf[j].w[t], buf[j].b + 8 * t);
			backward(v, 1, k);
			for (int t = 0; t < 4; ++t) a[i + t] = v[t];
		}
	}
	template <std::size_t H>
	void tile(Vec *a, Vec *b, std::size_t k) const {
		for (std::size_t j = 0, g = k * (64 / H); j < 256; j += 4 * H, ++g) pair<H>(a + j, b + j, g);
		if constexpr (H > 4) tile<H / 4>(a, b, k);
		else bottom(a, b, 256, k * 64);
		for (std::size_t j = 0, g = k * (64 / H); j < 256; j += 4 * H, ++g) backward(a + j, H, g);
	}
	void visit(Vec *a, Vec *b, std::size_t n, std::size_t k) const {
		if (n == 256) return tile<64>(a, b, k);
		const std::size_t h = n / 4;
		pair<0>(a, b, k, h);
		for (std::size_t i = 0; i < 4; ++i) visit(a + i * h, b + i * h, h, 4 * k + i);
		backward(a, h, k);
	}
	template <bool negative>
	void top(const Word *src, Vec *a, std::size_t h) const {
		const Factor x = entry(roots, negative), y = entry(roots, 2 * negative), z = entry(roots, 2 * negative + 1);
		for (std::size_t j = 0; j < h; ++j) {
			const Vec f0 = reduce(load(src + 8 * j), 4 * P), f1 = reduce(load(src + 8 * (j + h)), 4 * P);
			const Vec f2 = reduce(load(src + 8 * (j + 2 * h)), 4 * P), f3 = reduce(load(src + 8 * (j + 3 * h)), 4 * P);
			const Vec c = negative ? times(f2, x) : f2, d = negative ? times(f3, x) : f3;
			const Vec s = add(f0, c), t = sub4(f0, c);
			const Vec r = negative ? times(add(f1, d), y) : add(f1, d), q = times(sub4(f1, d), z);
			a[j] = add(s, r); a[j + h] = negative ? diff(s, r) : sub8(s, r);
			a[j + 2 * h] = add(t, q); a[j + 3 * h] = diff(t, q);
		}
	}
	void split(const Word *src, Vec *a, std::size_t h) const {
		top<true>(src, a + 4 * h, h);
		top<false>(src, a, h);
	}
	void split_full(const Word *src, Vec *a, std::size_t h) const {
		for (std::size_t j = 0; j < 4 * h; ++j) {
			const Vec x = load(src + 8 * j), y = load(src + 8 * (j + 4 * h));
			a[j] = reduce(add(x, y), 8 * P);
			a[j + 4 * h] = reduce(sub8(x, y), 8 * P);
		}
		for (int k = 0; k < 2; ++k)
			forward<false>(a + k * 4 * h, h, entry(roots, k), entry(roots, 2 * k), entry(roots, 2 * k + 1));
	}
	void merge(Vec *a, std::size_t h, const Factor &scale) const {
		const Factor z = entry(inverse, 1);
		for (std::size_t j = 0; j < h; ++j) {
			Vec v[8];
			for (int i = 0; i < 8; ++i) v[i] = a[j + h * i];
			const Vec r = add(v[0], v[1]), q = add(v[2], v[3]), s = sub4(v[0], v[1]), t = times(sub4(v[2], v[3]), z);
			v[0] = add(r, q); v[1] = add(s, t); v[2] = sub8(r, q); v[3] = diff(s, t);
			backward(v + 4, 1, 1);
			for (int i = 0; i < 4; ++i) {
				a[j + h * i] = reduce(times(add(v[i], v[i + 4]), scale), P);
				a[j + h * (i + 4)] = reduce(times(sub4(v[i], v[i + 4]), scale), P);
			}
		}
	}
	void run(const Word *left, const Word *right, Word *out, Word *work, std::size_t n, Word factor, bool full) const {
		assert(std::has_single_bit(n) && n >= (1 << 14) && n <= (1 << 20));
		const Factor scale(product(product(power<P>(n / 8, P - 2), radix), factor));
		auto *a = reinterpret_cast<Vec *>(out), *b = reinterpret_cast<Vec *>(work);
		if (std::countr_zero(n) % 2 == 0) {
			const std::size_t h = n / 64;
			split(right, b, h);
			if (full) split_full(left, a, h); else split(left, a, h);
			for (std::size_t i = 0; i < 8; ++i) visit(a + i * h, b + i * h, h, i);
			merge(a, h, scale);
		} else {
			std::copy_n(right, n / 2, work);
			std::fill_n(work + n / 2, n / 2, 0);
			if (out != left) std::copy_n(left, full ? n : n / 2, out);
			if (!full) std::fill_n(out + n / 2, n / 2, 0);
			visit(a, b, n / 8, 0);
			for (std::size_t i = 0; i < n / 8; ++i) a[i] = reduce(times(a[i], scale), P);
		}
	}
};

}
#pragma GCC pop_options
#endif

#line 6 "components/convolution_mod_crt.hpp"

#if defined(__linux__) && defined(__x86_64__) && defined(__GNUC__) && !defined(__clang__)
namespace convolution_mod_detail {

template <class Hybrid> class DenseProduct {
	static constexpr Word P = 132120577, Q = 130809857, R = 127795201;
	static constexpr std::size_t limit = 1 << 20;
	static constexpr Word mod = 1000000007;
	static_assert(__uint128_t(limit / 2) * (mod - 1) * (mod - 1) * 4 < __uint128_t(P) * Q * R);
	static_assert(mod <= 8 * std::min({P, Q, R}));

	std::size_t n, m, length;
	bool blocked;
	std::size_t stride, extra;
	fps_detail::FpsWords storage;

	static bool constant(const Word *a, std::size_t size) {
		return std::all_of(a + 1, a + size, [x = a[0]](Word y) { return x == y; });
	}
	void constant_product(Word *out, Word x) const {
		const auto size = n + m - 1;
		for (std::size_t i = 0; i < m; ++i) out[i] = out[size - i - 1] = std::uint64_t(i + 1) * x % mod;
		std::fill(out + m, out + n, out[m - 1]);
	}
	template <Word A, Word Root, Word B, Word C>
	[[gnu::target("avx2")]] void product(Word *out, Word *work, Word *table) {
		constexpr Word factor = ntt_mod_detail::power<A>(std::uint64_t(B) * C % A, A - 2);
		ntt_mod_detail::Blocked<A, Root>(length, table)
			.multiply_lazy(large(), small(), out, work, factor, extra != 0);
	}
	static bool mixed(std::size_t n, std::size_t len) {
		if constexpr (!std::is_void_v<Hybrid>) return n <= len / 2 && Hybrid::enabled(len / 2);
		return false;
	}
	static bool use_blocks(std::size_t n, std::size_t m) {
		if constexpr (!std::is_void_v<Hybrid>) return Hybrid::blocked(n, m);
		return false;
	}

	std::size_t small_offset() const { return blocked ? (n + m + 15) / 16 * 16 : length / 2 + extra; }
	std::size_t words() const {
		if (blocked) return small_offset() + m;
		if (mixed(n, length)) return 5 * stride;
		return 4 * stride + extra + ntt_mod_detail::Blocked<P, 5>::table_words(length);
	}

	void pad() {
		std::fill(large() + n, small(), 0);
		std::fill(small() + m, small() + length / 2, 0);
	}

	template <class Read> [[gnu::target("avx2")]] const Word *multiply_impl(Read &&refill) {
		auto *x = storage.get();
		if (constant(large(), n) && constant(small(), m)) {
			constant_product(x, std::uint64_t(large()[0]) * small()[0] % mod);
			return x;
		}
		if constexpr (!std::is_void_v<Hybrid>) {
			if (blocked) {
				Hybrid::multiply_blocks(large(), small(), n, m);
				return x;
			}
		}
		pad();
		auto *y = x + stride, *z = large(), *work = z + stride + extra, *table = work + stride;
		if constexpr (!std::is_void_v<Hybrid>)
			if (mixed(n, length)) {
				constexpr bool compact = !std::is_null_pointer_v<std::remove_reference_t<Read>>;
				if constexpr (compact) {
					if (length == limit) {
						constexpr std::size_t page = (1u << 21) / sizeof(Word);
						for (std::size_t i = 0; i < 4 * length; i += page)
							if (i < 2 * stride || i >= 3 * stride) static_cast<volatile Word *>(x)[i] = 0;
					}
				}
				if (Hybrid::template multiply<compact>(large(), small(), x, work, length / 2)) return x;
				if constexpr (compact) {
					if (!refill(large(), small())) return nullptr;
					pad();
				}
			}
		product<P, 5, Q, R>(x, work, table);
		product<Q, 3, P, R>(y, work, table);
		product<R, 11, P, Q>(z, work, table);
		combine<P, Q, R>(x, y, z, (n + m + 6) / 8 * 8);
		return x;
	}

public:
	static bool fits(std::size_t n, std::size_t m) {
		const auto size = n + m - 1;
		return size > (1 << 13) && size <= limit && __builtin_cpu_supports("avx2") &&
			   (std::max(n, m) / 8 < std::min(n, m) || use_blocks(std::max(n, m), std::min(n, m)));
	}
	DenseProduct(std::size_t a, std::size_t b)
		: n(std::max(a, b)), m(std::min(a, b)), length(std::bit_ceil(n + m - 1)), blocked(use_blocks(n, m)),
		  stride(length + (mixed(n, length) ? 0 : 16)), extra(n > length / 2 ? length / 2 : 0),
		  storage(fps_detail::allocate_fps_words(words())) {
		assert(fits(n, m));
	}
	Word *large() { return blocked ? storage.get() : storage.get() + 2 * stride; }
	Word *small() { return large() + small_offset(); }
	const Word *multiply() { return multiply_impl(nullptr); }
	template <class Read> const Word *read_product(Read &&read) {
		if (!read(large(), small())) return nullptr;
		return multiply_impl(read);
	}
	template <class T> static std::vector<Word> run(const std::vector<T> &a, const std::vector<T> &b) {
		assert(a.size() >= b.size());
		DenseProduct plan(a.size(), b.size());
		const auto *values = plan.read_product([&](Word *l, Word *r) {
			for (std::size_t i = 0; i < a.size(); ++i) l[i] = ntt_mod_detail::residue<T>(a[i], mod);
			for (std::size_t i = 0; i < b.size(); ++i) r[i] = ntt_mod_detail::residue<T>(b[i], mod);
			return true;
		});
		return {values, values + (a.size() + b.size() - 1)};
	}
};

using CrtProduct = DenseProduct<void>;

}
#endif

#line 13 "components/convolution_mod_backend.hpp"

namespace convolution_mod_detail {
struct FullBackend {
	static constexpr bool specialized = true;
#if defined(__linux__) && defined(__x86_64__) && defined(__GNUC__) && !defined(__clang__)
	static constexpr bool accelerated = true;
	using Dense = CrtProduct;
	static bool enabled(std::size_t n) { return n >= 1024 && __builtin_cpu_supports("avx2"); }
	template <Word P, Word Root, class T>
	static std::vector<Word> multiply(const std::vector<T> &a, const std::vector<T> &b, Word factor, Word *workspace) {
		return ntt_mod_detail::multiply_blocked<P, Root>(a, b, factor, workspace);
	}
#else
	static constexpr bool accelerated = false;
#endif
	template <Word... Mods>
	static fps_detail::FpsWords workspace(std::size_t a, std::size_t b) {
#if defined(__linux__) && defined(__x86_64__) && defined(__GNUC__) && !defined(__clang__)
		if constexpr (((Mods < (Word(1) << 30)) && ...)) {
			const auto smaller = std::min(a, b), larger = std::max(a, b);
			if (smaller > ntt_mod_detail::naive_limit) {
				const auto n = ntt_mod_detail::ConvolutionShape(smaller, larger).n;
				if (enabled(n)) return fps_detail::allocate_fps_words(ntt_mod_detail::blocked_workspace_words(n));
			}
		}
#else
		(void)a; (void)b;
#endif
		return {};
	}
	template <Word P, Word PR, Word Q, Word QR>
	static std::vector<Word> pair(const std::vector<Word> &a, const std::vector<Word> &b, Word mod) {
		auto storage = workspace<P, Q>(a.size(), b.size());
		auto x = multiply_as<FullBackend, P, PR>(a, b, 1, storage.get());
		auto y = multiply_as<FullBackend, Q, QR>(a, b, 1, storage.get());
		for (std::size_t i = 0; i < x.size(); ++i) x[i] = reconstruct_pair<P, Q>(x[i], y[i]) % mod;
		return x;
	}
	static bool fits(__uint128_t bound) { return bound < 469762049ULL * 754974721; }
	static std::vector<Word> convolution(const std::vector<Word> &a, const std::vector<Word> &b, Word mod, __uint128_t bound) {
		if (bound < 754974721) {
			auto result = multiply_as<FullBackend, 754974721, 11>(a, b);
			for (auto &value : result) value %= mod;
			return result;
		}
		return pair<469762049, 3, 754974721, 11>(a, b, mod);
	}
};
}


#line 1 "components/small_vector.hpp"



#line 8 "components/small_vector.hpp"
#include <initializer_list>
#include <iterator>
#line 15 "components/small_vector.hpp"

template <class T, std::size_t N = 2>
class SmallVector {
	static_assert(N && std::is_trivially_copyable_v<T> && std::is_trivially_destructible_v<T>);
	static constexpr std::size_t flag = std::size_t(1) << (std::numeric_limits<std::size_t>::digits - 1);
	static constexpr std::size_t limit = (flag - 1) / sizeof(T);
	static_assert(N <= limit);
	struct Heap { T *data; std::size_t capacity; };
	union Storage {
		alignas(T) std::byte local[sizeof(T) * N];
		Heap heap;
		Storage() noexcept : local{} {}
	} storage;
	std::size_t length = 0;
	bool large() const { return length & flag; }
	void set_size(std::size_t n) { length = (length & flag) | n; }

	void release() noexcept {
		if (large()) std::allocator<T>().deallocate(storage.heap.data, storage.heap.capacity);
	}
	void take(SmallVector &b) noexcept {
		if (b.large()) {
			std::construct_at(&storage.heap, b.storage.heap);
			std::construct_at(&b.storage);
		} else {
			if (large()) std::construct_at(&storage);
			std::memcpy(storage.local, b.storage.local, b.size() * sizeof(T));
		}
		length = b.length;
		b.length = 0;
	}

public:
	SmallVector() = default;
	explicit SmallVector(std::size_t n) : SmallVector() { resize(n); }
	SmallVector(std::initializer_list<T> values) { assign(values.begin(), values.end()); }
	template <std::input_iterator It>
	SmallVector(It first, It last) : SmallVector() { assign(first, last); }
	SmallVector(const SmallVector &b) { assign(b.begin(), b.end()); }
	SmallVector(SmallVector &&b) noexcept { take(b); }
	SmallVector &operator=(const SmallVector &b) {
		if (this != &b) assign(b.begin(), b.end());
		return *this;
	}
	SmallVector &operator=(SmallVector &&b) noexcept {
		if (this == &b) return *this;
		release();
		take(b);
		return *this;
	}
	~SmallVector() { release(); }
	std::size_t size() const { return length & ~flag; }
	std::size_t capacity() const { return large() ? storage.heap.capacity : N; }
	bool empty() const { return size() == 0; }
	T *data() { return large() ? storage.heap.data : std::launder(reinterpret_cast<T *>(storage.local)); }
	const T *data() const { return large() ? storage.heap.data : std::launder(reinterpret_cast<const T *>(storage.local)); }
	T *begin() { return data(); }
	const T *begin() const { return data(); }
	T *end() { return data() + size(); }
	const T *end() const { return data() + size(); }
	T &operator[](std::size_t i) { return data()[i]; }
	const T &operator[](std::size_t i) const { return data()[i]; }
	T &back() { return data()[size() - 1]; }
	const T &back() const { return data()[size() - 1]; }
	void reserve(std::size_t n) {
		if (n <= capacity()) return;
		if (n > limit) throw std::bad_array_new_length();
		std::size_t capacity = std::max(n, std::min(limit, this->capacity() * 2));
		T *memory = std::allocator<T>().allocate(capacity);
		std::memcpy(static_cast<void *>(memory), data(), size() * sizeof(T));
		release();
		std::construct_at(&storage.heap, memory, capacity);
		length |= flag;
	}
	void resize(std::size_t n) {
		std::size_t old = size();
		reserve(n);
		if (n > old) std::uninitialized_fill_n(data() + old, n - old, T{});
		set_size(n);
	}
	void resize_for_overwrite(std::size_t n) { reserve(n); set_size(n); }
	void clear() { set_size(0); }
	void push_back(T value) {
		std::size_t n = size();
		if (n == capacity()) reserve(n + 1);
		std::memcpy(static_cast<void *>(data() + n), std::addressof(value), sizeof(T));
		set_size(n + 1);
	}
	void pop_back() { assert(!empty()); set_size(size() - 1); }
	void assign(std::size_t n, T value) {
		reserve(n);
		std::uninitialized_fill_n(data(), n, value);
		set_size(n);
	}
	template <std::input_iterator It>
	void assign(It first, It last) {
		if constexpr (std::forward_iterator<It>) {
			std::size_t n = std::distance(first, last);
			reserve(n);
			std::uninitialized_copy(first, last, data());
			set_size(n);
		} else {
			clear();
			for (; first != last; ++first) push_back(*first);
		}
	}
	T *insert(const T *position, std::size_t count, T value) {
		std::size_t offset = position - data(), old = size();
		if (count > limit - old) throw std::bad_array_new_length();
		reserve(old + count);
		T *p = data();
		std::memmove(static_cast<void *>(p + offset + count), p + offset, (old - offset) * sizeof(T));
		std::uninitialized_fill_n(p + offset, count, value);
		set_size(old + count);
		return p + offset;
	}
	template <std::forward_iterator It>
	T *insert(const T *position, It first, It last) {
		std::size_t offset = position - data(), old = size(), count = std::distance(first, last);
		if (count > limit - old) throw std::bad_array_new_length();
		reserve(old + count);
		T *p = data();
		std::memmove(static_cast<void *>(p + offset + count), p + offset, (old - offset) * sizeof(T));
		std::uninitialized_copy(first, last, p + offset);
		set_size(old + count);
		return p + offset;
	}
	T *erase(const T *first, const T *last) {
		std::size_t offset = first - data(), count = last - first;
		std::memmove(static_cast<void *>(data() + offset), last, (end() - last) * sizeof(T));
		set_size(size() - count);
		return data() + offset;
	}
	friend bool operator==(const SmallVector &a, const SmallVector &b) {
		return a.size() == b.size() && std::equal(a.begin(), a.end(), b.begin());
	}
};


#line 10 "components/bigint_magnitude.hpp"
#include <cmath>
#line 14 "components/bigint_magnitude.hpp"
#include <stdexcept>
#line 17 "components/bigint_magnitude.hpp"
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
	const Word rem = block_division::divide_one<base>(a.data(), a.data(), a.size(), b, 0);
	trim(a);
	return rem;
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
	if (auto result = fft_product::try_multiply(a, b); !result.empty()) return result;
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
	if (m == 2) {
		const std::uint64_t divisor = std::uint64_t(b[1]) * base + b[0];
		Magnitude q(n - 1);
		const auto rem = block_division::divide_two<base>(a.data(), q.data(), n - 1, divisor, a.back());
		Magnitude r{Word(rem % base), Word(rem / base)};
		trim(q);
		trim(r);
		return {std::move(q), std::move(r)};
	}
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
	if (auto qr = block_division::try_divide(a, b); !qr.first.empty()) return qr;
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

inline std::uint64_t sqrt_compact(__uint128_t x) {
	std::uint64_t r = x <= UINT64_MAX ? std::uint64_t(std::sqrt(double(x))) : std::uint64_t(std::sqrt(static_cast<long double>(x)));
	while (__uint128_t(r) * r > x) --r;
	while (__uint128_t(r + 1) * (r + 1) <= x) ++r;
	return r;
}

inline Magnitude sqrt_words(std::span<const Word> a, Magnitude *remainder = nullptr) {
	if (a.size() <= 8) {
		std::size_t i = a.size();
		__uint128_t x = 0;
		const auto count = std::min<std::size_t>(i, 4 - i % 2);
		while (i > a.size() - count) x = x * base + a[--i];
		__uint128_t root = sqrt_compact(x), rem = x - root * root;
		while (i) {
			const auto high = rem * base + a[--i];
			const auto q = high / (2 * root);
			rem = high % (2 * root) * base + a[--i];
			root = root * base + q;
			if (rem < q * q) {
				rem += 2 * root - 1;
				--root;
			}
			rem -= q * q;
		}
		auto words = [](__uint128_t v) {
			Magnitude result;
			result.reserve(5);
			while (v) {
				result.push_back(Word(v % base));
				v /= base;
			}
			return result;
		};
		if (remainder) *remainder = words(rem);
		return words(root);
	}
	const std::size_t k = (a.size() - 1) / 4;
	Magnitude rem;
	auto root = sqrt_words(a.subspan(2 * k), &rem);
	rem.insert(rem.begin(), a.begin() + k, a.begin() + 2 * k);
	trim(rem);
	auto [q, r] = divide(rem, multiply_word(root, 2));
	r.insert(r.begin(), a.begin(), a.begin() + k);
	trim(r);
	const auto square = multiply(q, q);
	if (q.size() > k) increment(root);
	q.resize(k);
	q.insert(q.end(), root.begin(), root.end());
	if (compare(r, square) < 0) {
		decrement(q);
		if (remainder) {
			add(r, multiply_word(q, 2));
			increment(r);
		}
	}
	if (remainder) {
		subtract(r, square);
		*remainder = std::move(r);
	}
	return q;
}

}


#line 1 "components/is_prime_core.hpp"



#line 1 "components/montgomery.hpp"



#line 6 "components/montgomery.hpp"

struct Montgomery64 {
	using U = std::uint64_t;
	using W = __uint128_t;
	U mod, inverse = 1, r2, one;
	explicit Montgomery64(U n) : mod(n), r2(-W(n) % n) {
		for (int repeat_index = 0; repeat_index < 6; ++repeat_index) inverse *= 2 - n * inverse;
		assert(n > 1 && (n & 1));
		one = reduce(r2);
	}
	U reduce(W x) const {
		U a = x >> 64, b = (W(U(x) * inverse) * mod) >> 64;
		return a < b ? a - b + mod : a - b;
	}
	U in(U x) const { return reduce(W(x) * r2); }
	U mul(U a, U b) const { return reduce(W(a) * b); }
	U add(U a, U b) const {
		U c = a + b;
		return c < a || c >= mod ? c - mod : c;
	}
	U pow(U a, U e) const {
		U r = one;
		for (; e; e >>= 1, a = mul(a, a))
			if (e & 1) r = mul(r, a);
		return r;
	}
};


#line 1 "components/montgomery32.hpp"



#line 6 "components/montgomery32.hpp"

struct Montgomery32 {
	using U = std::uint32_t;
	using W = std::uint64_t;
	U mod, inverse = 1, r2, one;

	explicit Montgomery32(U n) : mod(n), r2(-W(n) % n) {
		for (int i = 0; i < 5; ++i) inverse *= 2 - n * inverse;
		assert(n > 1 && (n & 1));
		one = reduce(r2);
	}
	U reduce(W x) const {
		U a = x >> 32, b = (W(U(x) * inverse) * mod) >> 32;
		return a < b ? a - b + mod : a - b;
	}
	U in(U x) const { return reduce(W(x) * r2); }
	U mul(U a, U b) const { return reduce(W(a) * b); }
	U add(U a, U b) const {
		U c = a + b;
		return c < a || c >= mod ? c - mod : c;
	}
	U pow(U a, U e) const {
		U r = one;
		if (mod < (U(1) << 30)) {
			U inverse = -this->inverse;
			auto product = [&](U a, U b) {
				W x = W(a) * b;
				return U((x + W(U(x) * inverse) * mod) >> 32);
			};
			for (; e; e >>= 1, a = product(a, a)) if (e & 1) r = product(r, a);
			return r < mod ? r : r - mod;
		}
		for (; e; e >>= 1, a = mul(a, a)) if (e & 1) r = mul(r, a);
		return r;
	}
};


#line 10 "components/is_prime_core.hpp"

namespace is_prime_detail {
using U = std::uint64_t;
inline constexpr U small_primes[] = {2, 3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37};

template <class Montgomery, class Multiply>
inline bool witness(const Montgomery &m, typename Montgomery::U x, int s, Multiply multiply) {
	if (x >= m.mod) x -= m.mod;
	if (x == m.one || x == m.mod - m.one) return true;
	for (int j = 1; j < s; ++j) {
		x = multiply(x, x);
		if (x >= m.mod) x -= m.mod;
		if (x == m.mod - m.one) return true;
	}
	return false;
}

template <class Multiply>
inline bool witness2(const Montgomery64 &m, U d, int s, Multiply multiply) {
	int shift = std::max(0, int(std::bit_width(d)) - 6);
	U x = m.in(U(1) << (d >> shift));
	const U twice = m.mod + m.mod;
	for (int bit = shift - 1; bit >= 0; --bit) {
		x = multiply(x, x);
		if ((d >> bit) & 1) {
			x += x;
			if (x >= twice) x -= twice;
		}
	}
	return witness(m, x, s, multiply);
}

template <class Montgomery, std::size_t Count, class Multiply>
inline bool witnesses(const Montgomery &m, typename Montgomery::U d, int s,
	const std::array<typename Montgomery::U, Count> &bases, Multiply multiply) {
	using V = typename Montgomery::U;
	std::array<V, Count> x;
	if (Count <= 3 || d < 4096) {
		std::array<V, Count> a;
#pragma GCC unroll 8
		for (std::size_t i = 0; i < Count; ++i) a[i] = x[i] = m.in(bases[i]);
		for (V e = d >> 1; e; e >>= 1) {
#pragma GCC unroll 8
			for (std::size_t i = 0; i < Count; ++i) a[i] = multiply(a[i], a[i]);
			if (e & 1) {
#pragma GCC unroll 8
				for (std::size_t i = 0; i < Count; ++i) x[i] = multiply(x[i], a[i]);
			}
		}
	} else {
		constexpr int window = 3;
		std::array<std::array<V, Count>, 1 << window> powers;
		for (std::size_t i = 0; i < Count; ++i) powers[1][i] = m.in(bases[i]);
		for (int k = 2; k < (1 << window); ++k)
			for (std::size_t i = 0; i < Count; ++i) powers[k][i] = multiply(powers[k - 1][i], powers[1][i]);
		int shift = ((std::bit_width(d) - 1) / window) * window;
		x = powers[d >> shift];
		for (shift -= window; shift >= 0; shift -= window) {
			for (int k = 0; k < window; ++k) {
#pragma GCC unroll 8
				for (std::size_t i = 0; i < Count; ++i) x[i] = multiply(x[i], x[i]);
			}
			int digit = (d >> shift) & ((1 << window) - 1);
			if (digit) {
#pragma GCC unroll 8
				for (std::size_t i = 0; i < Count; ++i) x[i] = multiply(x[i], powers[digit][i]);
			}
		}
	}
#pragma GCC unroll 8
	for (std::size_t i = 0; i < Count; ++i) {
		V y = x[i] >= m.mod ? x[i] - m.mod : x[i];
		if (!y && bases[i] % m.mod == 0) continue;
		if (!witness(m, y, s, multiply)) return false;
	}
	return true;
}

inline bool prime(const Montgomery32 &m) {
	using V = Montgomery32::U;
	V d = m.mod - 1;
	int s = std::countr_zero(d);
	d >>= s;
	auto check = [&](auto multiply) {
		if (!witnesses(m, d, s, std::array<V, 1>{2}, multiply)) return false;
		if (m.mod < 1373653) return witnesses(m, d, s, std::array<V, 1>{3}, multiply);
		return witnesses(m, d, s, std::array<V, 2>{7, 61}, multiply);
	};
	if (m.mod < (V(1) << 30)) return check([&](V a, V b) {
		U x = U(a) * b;
		return V(x >> 32) + m.mod - V((U(V(x) * m.inverse) * m.mod) >> 32);
	});
	return check([&](V a, V b) { return m.mul(a, b); });
}

inline bool prime(const Montgomery64 &m) {
	if (m.mod < (U(1) << 32)) return prime(Montgomery32(m.mod));
	U d = m.mod - 1;
	int s = std::countr_zero(d);
	d >>= s;
	const std::array<U, 6> bases{325, 9375, 28178, 450775, 9780504, 1795265022};
	if (m.mod < (U(1) << 62)) {
		if (!witness2(m, d, s, [&](U a, U b) {
			__uint128_t x = __uint128_t(a) * b;
			return U(x >> 64) + m.mod - U((__uint128_t(U(x) * m.inverse) * m.mod) >> 64);
		})) return false;
		U inverse = -m.inverse;
		return witnesses(m, d, s, bases, [&](U a, U b) {
			__uint128_t x = __uint128_t(a) * b;
			return U((x + __uint128_t(U(x) * inverse) * m.mod) >> 64);
		});
	}
	auto multiply = [&](U a, U b) { return m.mul(a, b); };
	return witnesses(m, d, s, std::array<U, 1>{2}, multiply) && witnesses(m, d, s, bases, multiply);
}

template <class Check>
inline bool check(U n, Check prime) {
	if (n < 2) return false;
#pragma GCC unroll 16
	for (U p : small_primes)
		if (n % p == 0) return n == p;
	if (n < 1681) return true;
	if (n < (std::uint64_t(1) << 32)) return prime(Montgomery32(n));
	return prime(Montgomery64(n));
}

}


#line 1 "math/kth_root.hpp"



#line 11 "math/kth_root.hpp"

namespace kth_root_detail {
inline constexpr auto thresholds = [] {
	std::array<std::array<std::uint64_t, 13>, 25> table{};
	for (unsigned k = 16; k <= 40; ++k) for (unsigned a = 3; a <= 15; ++a) {
		std::uint64_t p = 1;
		for (unsigned i = 0; i < k; ++i) {
			if (p > UINT64_MAX / a) { p = 0; break; }
			p *= a;
		}
		table[k - 16][a - 3] = p - 1;
	}
	return table;
}();

inline std::uint64_t cube(std::uint64_t n) {
	if constexpr (std::numeric_limits<double>::is_iec559 && std::numeric_limits<double>::digits == 53 && sizeof(double) == sizeof(std::uint64_t)) {
		static constexpr auto inverse_roots = [] {
			std::array<double, 64> result{};
			for (int i = 0; i < 64; ++i) {
				double a = 1 + (i + 0.5) / 64, x = 1;
				for (int j = 0; j < 8; ++j) x += x * (1 - a * x * x * x) / 3;
				result[i] = x;
			}
			return result;
		}();
		double a = double(n);
		std::uint64_t bits = std::bit_cast<std::uint64_t>(a);
		unsigned exponent = unsigned(bits >> 52) - 1023;
		constexpr double factor[] = {1, 0.79370052598409973738, 0.62996052494743658238};
		double x = inverse_roots[(bits >> 46) & 63] * factor[exponent % 3]
			* std::bit_cast<double>(std::uint64_t(1023 - exponent / 3) << 52);
		{
			double h = 1 - a * x * x * x;
			x += x * h * (1.0 / 3 + h * (2.0 / 9 + h * (14.0 / 81)));
		}
		std::uint64_t r = std::min(std::uint64_t(a * x * x + 0.5), std::uint64_t(2642245));
		return r - (r * r * r > n);
	} else {
		std::uint64_t r = std::cbrt(double(n));
		while (__uint128_t(r) * r * r > n) --r;
		while (__uint128_t(r + 1) * (r + 1) * (r + 1) <= n) ++r;
		return r;
	}
}

template<unsigned K>
constexpr double power(double x) {
	double value = 1;
	for (unsigned k = K;; x *= x) {
		if (k & 1) value *= x;
		if (!(k >>= 1)) return value;
	}
}

template<unsigned K>
inline double estimate(std::uint64_t n) {
	if constexpr (std::numeric_limits<double>::is_iec559 && std::numeric_limits<double>::digits == 53 && sizeof(double) == sizeof(std::uint64_t)) {
		static constexpr auto roots = [] {
			std::array<double, 64> values{};
			for (int i = 0; i < 64; ++i) {
				double a = 1 + (i + 0.5) / 64, x = 1;
				for (int j = 0; j < 10; ++j) x += x * (1 - a * power<K>(x)) / K;
				values[i] = x;
			}
			return values;
		}();
		static constexpr auto factors = [] {
			std::array<double, K> values{};
			double x = 1;
			for (int j = 0; j < 10; ++j) x += x * (1 - 2 * power<K>(x)) / K;
			values[0] = 1;
			for (unsigned j = 1; j < K; ++j) values[j] = values[j - 1] * x;
			return values;
		}();
		double a = double(n);
		auto bits = std::bit_cast<std::uint64_t>(a);
		unsigned exponent = unsigned(bits >> 52) - 1023;
		double x = roots[(bits >> 46) & 63] * factors[exponent % K]
			* std::bit_cast<double>(std::uint64_t(1023 - exponent / K) << 52);
		double h = 1 - a * power<K>(x);
		constexpr double c = 1.0 / K;
		x += x * h * (c + h * (c * (c + 1) / 2 + h * (c * (c + 1) * (c + 2) / 6)));
		return 1 / x;
	} else return std::pow(double(n), 1.0 / K);
}

template <unsigned K>
inline std::uint64_t small(std::uint64_t n) {
	auto leq = [n](std::uint64_t x) {
		std::uint64_t a = x, r = 1;
		for (unsigned k = K;;) {
			if ((k & 1) && __builtin_mul_overflow(r, a, &r)) return false;
			if (!(k >>= 1)) return r <= n;
			if (__builtin_mul_overflow(a, a, &a)) return false;
		}
	};
	std::uint64_t lo = 1, hi = std::uint64_t(1) << ((std::bit_width(n) - 1) / K + 1);
	double estimate;
	if constexpr (K == 4) estimate = std::sqrt(std::sqrt(double(n)));
	else if constexpr (K == 8) estimate = std::sqrt(std::sqrt(std::sqrt(double(n))));
	else estimate = kth_root_detail::estimate<K>(n);
	std::uint64_t r = std::uint64_t(estimate);
	if (r >= hi) r = hi - 1;
	if (r < lo) r = lo;
	if (leq(r)) {
		if (!leq(r + 1)) return r;
		lo = r + 1;
	} else {
		if (leq(r - 1)) return r - 1;
		hi = r - 1;
	}
	while (lo + 1 < hi) {
		std::uint64_t mid = (lo + hi) / 2;
		if (leq(mid)) lo = mid;
		else hi = mid;
	}
	return lo;
}
}

inline std::uint64_t kth_root(std::uint64_t n, std::uint64_t k) {
	assert(k > 0);
	if (k == 1 || n <= 1) return n;
	if (k >= unsigned(std::bit_width(n))) return 1;
	if (k == 2) {
		std::uint64_t r = std::min(std::uint64_t(std::sqrt(double(n))), std::uint64_t(UINT32_MAX - 1));
		std::uint64_t next = r + 1;
		return r - (r * r > n) + (next * next <= n);
	}
	if (k >= 16) {
		if (k > 40) return 2;
		unsigned lo = 3, hi = 1U << (63 / k + 1);
		while (lo < hi) {
			unsigned mid = (lo + hi) / 2;
			if (n > kth_root_detail::thresholds[k - 16][mid - 3]) lo = mid + 1;
			else hi = mid;
		}
		return lo - 1;
	}
	switch (k) {
	case 3: return kth_root_detail::cube(n);
	case 4: return kth_root_detail::small<4>(n);
	case 5: return kth_root_detail::small<5>(n);
	case 6: return kth_root_detail::small<6>(n);
	case 7: return kth_root_detail::small<7>(n);
	case 8: return kth_root_detail::small<8>(n);
	case 9: return kth_root_detail::small<9>(n);
	case 10: return kth_root_detail::small<10>(n);
	case 11: return kth_root_detail::small<11>(n);
	case 12: return kth_root_detail::small<12>(n);
	case 13: return kth_root_detail::small<13>(n);
	case 14: return kth_root_detail::small<14>(n);
	default: return kth_root_detail::small<15>(n);
	}
}


#line 10 "math/bigint.hpp"
#include <charconv>
#line 12 "math/bigint.hpp"
#include <compare>
#line 16 "math/bigint.hpp"
#include <functional>
#include <ios>
#include <istream>
#line 20 "math/bigint.hpp"
#include <ostream>
#include <random>
#line 28 "math/bigint.hpp"

namespace bigint_detail {
inline constexpr auto quads = [] {
	std::array<std::array<char, 4>, 10000> table{};
	for (int i = 0; i < 10000; ++i)
		table[i] = {char('0' + i / 1000), char('0' + i / 100 % 10), char('0' + i / 10 % 10), char('0' + i % 10)};
	return table;
}();
}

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
	[[gnu::noinline]] static std::pair<BigInt, BigInt> divide_large(const BigInt &a, const BigInt &b) {
		if (b.compact() && b.compact_ < double_base) {
			const auto divisor = std::uint64_t(b.compact_);
			Magnitude quotient(a.digits_.size() - 1);
			const auto rem = bigint_detail::block_division::divide_two<base>(
				a.digits_.data(), quotient.data(), quotient.size(), divisor, a.digits_.back());
			bigint_detail::trim(quotient);
			return {BigInt(std::move(quotient), a.sign_ * b.sign_), BigInt(rem, a.sign_)};
		}
		Magnitude b_buffer;
		auto [quotient, remainder] = bigint_detail::divide(a.digits_, b.magnitude(b_buffer));
		return {BigInt(std::move(quotient), a.sign_ * b.sign_), BigInt(std::move(remainder), a.sign_)};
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
#if defined(__AVX2__)
	[[gnu::always_inline]] static __m128i parse_pairs(__m128i x) {
		const auto pairs = _mm_maddubs_epi16(x, _mm_set1_epi16(0x010a));
		const auto groups = _mm_madd_epi16(pairs, _mm_set1_epi32(0x00010064));
		return _mm_madd_epi16(_mm_packs_epi32(groups, groups), _mm_set1_epi32(0x00012710));
	}
	[[gnu::always_inline]] static std::uint64_t parse_short(const char *text, std::size_t length) {
		if (length < 8) return parse_word(text, length);
		if (length > 16) return std::uint64_t(parse_word(text, length - 9)) * base + parse_word(text + length - 9, 9);
		const auto zero = _mm_set1_epi8('0');
		const auto head = _mm_sub_epi8(_mm_loadl_epi64(reinterpret_cast<const __m128i *>(text)), zero);
		const auto tail = _mm_sub_epi8(_mm_loadl_epi64(reinterpret_cast<const __m128i *>(text + length - 8)), zero);
		const auto shift = _mm_cvtsi32_si128((16 - length) * 8);
		const auto bytes = _mm_unpacklo_epi64(_mm_sll_epi64(head, shift), tail);
		const auto bad = _mm_subs_epu8(bytes, _mm_set1_epi8(9));
		if (!_mm_testz_si128(bad, bad)) throw std::invalid_argument("BigInt decimal string");
		const auto digits = parse_pairs(bytes);
		return std::uint64_t(_mm_cvtsi128_si32(digits)) * 100000000 + _mm_extract_epi32(digits, 1);
	}
	static void parse_blocks(Word *dst, const char *text, std::size_t n) {
		const auto zero = _mm256_set1_epi8('0'), tens = _mm256_set1_epi16(0x010a);
		auto largest = _mm256_setzero_si256();
		auto extra = _mm_setzero_si128();
		for (; n >= 4; n -= 4, dst += 4) {
			const char *p = text + 9 * (n - 4);
			const auto input = _mm256_loadu2_m128i(reinterpret_cast<const __m128i *>(p + 19), reinterpret_cast<const __m128i *>(p + 1));
			const auto bytes = _mm256_sub_epi8(input, zero);
			largest = _mm256_max_epu8(largest, bytes);
			const auto groups = _mm256_madd_epi16(_mm256_maddubs_epi16(bytes, tens), _mm256_set1_epi32(0x00010064));
			const auto digits = _mm256_madd_epi16(_mm256_packs_epi32(groups, groups), _mm256_set1_epi32(0x00012710));
			const auto x = _mm_unpacklo_epi64(_mm256_castsi256_si128(digits), _mm256_extracti128_si256(digits, 1));
			const auto y = _mm_sub_epi32(_mm_setr_epi32(p[0], p[17], p[18], p[35]), _mm_set1_epi32('0'));
			extra = _mm_max_epu32(extra, y);
			const auto high = _mm_mullo_epi32(x, _mm_setr_epi32(1, 10, 1, 10));
			const auto low = _mm_mullo_epi32(y, _mm_setr_epi32(100000000, 1, 100000000, 1));
			_mm_storeu_si128(reinterpret_cast<__m128i *>(dst), _mm_shuffle_epi32(_mm_add_epi32(high, low), 0x1b));
		}
		const auto bad = _mm256_subs_epu8(largest, _mm256_set1_epi8(9));
		const auto valid = _mm_cmpeq_epi32(_mm_min_epu32(extra, _mm_set1_epi32(9)), extra);
		if (!_mm256_testz_si256(bad, bad) || _mm_movemask_epi8(valid) != 0xffff)
			throw std::invalid_argument("BigInt decimal string");
		for (; n; --n) *dst++ = parse_word(text + 9 * (n - 1), 9);
	}
#endif
	static void format_word(char *out, Word value) {
		out[0] = char('0' + value / 100000000);
		std::memcpy(out + 1, bigint_detail::quads[value / 10000 % 10000].data(), 4);
		std::memcpy(out + 5, bigint_detail::quads[value % 10000].data(), 4);
	}
	[[gnu::always_inline]] static char *format_high(char *out, Word value) {
		if constexpr (std::endian::native != std::endian::little || '0' != 48)
			return std::to_chars(out, out + 9, value).ptr;
		const Word high = value / 100000000;
		*out = char('0' + high);
		out += high != 0;
		Word a, b;
		std::memcpy(&a, bigint_detail::quads[value / 10000 % 10000].data(), 4);
		std::memcpy(&b, bigint_detail::quads[value % 10000].data(), 4);
		std::uint64_t digits = a | (std::uint64_t(b) << 32);
		const auto nonzero = (digits ^ 0x3030303030303030ULL) | high | 0x0100000000000000ULL;
		const unsigned skip = std::countr_zero(nonzero) / 8;
		digits >>= skip * 8;
		std::memcpy(out, &digits, 8);
		return out + (8 - skip);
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
			const auto value = __int128_t(a.compact_) * a.sign_ + __int128_t(b.compact_) * (factor * b.sign_);
			const auto mask = value >> 127;
			return BigInt(Wide((value ^ mask) - mask), int(mask) | 1);
		}
		return sum_large(a, b, factor);
	}
	static BigInt sum_large(const BigInt &a, const BigInt &b, int factor) {
		const bool subtract = a.sign_ != factor * b.sign_;
		const int order = subtract ? a.compare_magnitude(b) : (a.digits_.size() >= b.digits_.size() ? 1 : -1);
		if (!order) return {};
		const BigInt &x = order > 0 ? a : b, &y = order > 0 ? b : a;
		BigInt result;
		result.sign_ = order > 0 ? a.sign_ : factor * b.sign_;
		result.digits_.reserve(x.digits_.size() + !subtract);
		result.digits_.assign(x.digits_.begin(), x.digits_.end());
		std::array<Word, 5> buffer;
		auto words = y.compact() ? unpack(y.compact_, buffer) : std::span<const Word>(y.digits_);
		if (subtract) {
			bigint_detail::subtract_words(result.digits_, words);
			result.compact_digits();
		} else bigint_detail::add_words(result.digits_, words);
		return result;
	}

	using Limb = std::uint64_t;
	using Binary = std::vector<Limb>;

	static BigInt two_power(Limb k) {
		BigInt x(Wide(1) << (k % 119), 1);
		if (k < 119) return x;
		BigInt factor(Wide(1) << 119, 1);
		for (k /= 119; k; k >>= 1) {
			if (k & 1) x *= factor;
			if (k > 1) factor *= factor;
		}
		return x;
	}
	Binary binary() const {
		if (compact()) {
			if (!compact_) return {};
			if (compact_ <= UINT64_MAX) return {Limb(compact_)};
			return {Limb(compact_), Limb(compact_ >> 64)};
		}
		if (digits_.size() > 256) {
			std::size_t half = digits_.size() / 4;
			auto [hi, lo] = divmod(*this, two_power(64 * half));
			auto result = lo.binary(), upper = hi.binary();
			result.resize(half);
			result.insert(result.end(), upper.begin(), upper.end());
			return result;
		}
		Binary result;
		result.reserve(digits_.size() / 2 + 1);
		for (auto i = digits_.rbegin(); i != digits_.rend(); ++i) {
			Wide carry = *i;
			for (auto &v : result) {
				carry += Wide(v) * base;
				v = Limb(carry);
				carry >>= 64;
			}
			if (carry) result.push_back(Limb(carry));
		}
		return result;
	}
	static BigInt from_binary(std::span<const Limb> words) {
		while (!words.empty() && !words.back()) words = words.first(words.size() - 1);
		if (words.empty()) return {};
		if (words.size() <= 2) return BigInt((Wide(words.size() == 2 ? words[1] : 0) << 64) | words[0], 1);
		if (words.size() > 128) {
			auto half = words.size() / 2;
			return from_binary(words.subspan(half)) * two_power(64 * half) + from_binary(words.first(half));
		}
		Magnitude result;
		result.reserve(3 * words.size());
		for (std::size_t i = words.size(); i--;) {
			for (int shift : {32, 0}) {
				Limb carry = Word(words[i] >> shift);
				for (auto &v : result) {
					carry += Limb(v) << 32;
					v = Word(carry % base);
					carry /= base;
				}
				while (carry) {
					result.push_back(Word(carry % base));
					carry /= base;
				}
			}
		}
		return BigInt(std::move(result), 1);
	}
	template<class Op>
	static BigInt bitwise(const BigInt &a, const BigInt &b, Op op) {
		if (a.compact() && b.compact()) {
			Wide x = a.sign_ < 0 ? -a.compact_ : a.compact_;
			Wide y = b.sign_ < 0 ? -b.compact_ : b.compact_;
			Wide z = op(x, y);
			return z >> 127 ? BigInt(-z, -1) : BigInt(z, 1);
		}
		if (a.compact()) return bitwise(b, a, op);
		if (b.compact() && b.sign_ >= 0) {
			Wide low = 0;
			for (auto i = std::min<std::size_t>(15, a.digits_.size()); i--;) low = low * base + a.digits_[i];
			if (a.sign_ < 0) low = -low;
			Wide result = op(low, b.compact_);
			if (!op(Wide(1), Wide(0))) return BigInt(result, 1);
			return a + (result >= low ? BigInt(result - low, 1) : BigInt(low - result, -1));
		}
		auto x = a.sign_ < 0 ? (a + 1).binary() : a.binary();
		auto y = b.sign_ < 0 ? (b + 1).binary() : b.binary();
		Limb sx = Limb(0) - (a.sign_ < 0), sy = Limb(0) - (b.sign_ < 0), sz = op(sx, sy);
		x.resize(std::max(x.size(), y.size()));
		y.resize(x.size());
		for (std::size_t i = 0; i < x.size(); ++i) x[i] = op(x[i] ^ sx, y[i] ^ sy) ^ sz;
		auto result = from_binary(x);
		if (sz) { ++result; result.sign_ = -1; }
		return result;
	}
	static bool lehmer(BigInt &a, BigInt &b) {
		const auto n = a.digits_.size();
		if (n > b.digits_.size() + 1) return false;
		using I = std::int64_t;
		I x = I(a.digits_.back()) * base + a.digits_[n - 2];
		I y = (n == b.digits_.size() ? I(b.digits_.back()) * base : 0) + b.digits_[n - 2];
		const int shift = std::bit_width(a.digits_.back());
		x = I((Wide(x) * base + a.digits_[n - 3]) >> shift);
		y = I((Wide(y) * base + b.digits_[n - 3]) >> shift);
		I u = 1, v = 0, w = 0, z = 1;
		while (y + w > 0 && y + z > 0) {
			I q = (x + u) / (y + w);
			if (q <= 0 || q != (x + v) / (y + z) || q >= base) break;
			I r = u - q * w, s = v - q * z;
			if (std::abs(r) >= base || std::abs(s) >= base) break;
			u = w, v = z, w = r, z = s;
			I next = x - q * y;
			x = y, y = next;
		}
		if (!v) return false;
		b.digits_.resize(n);
		I first = 0, second = 0;
		for (std::size_t i = 0; i < n; ++i) {
			const I lhs = a.digits_[i], rhs = b.digits_[i];
			const Limb r = Limb(first + u * lhs + v * rhs + I(double_base));
			const Limb s = Limb(second + w * lhs + z * rhs + I(double_base));
			a.digits_[i] = Word(r % base);
			b.digits_[i] = Word(s % base);
			first = I(r / base) - base;
			second = I(s / base) - base;
		}
		assert(!first && !second);
		bigint_detail::trim(a.digits_);
		bigint_detail::trim(b.digits_);
		a.compact_digits();
		b.compact_digits();
		return true;
	}
	static BigInt power(BigInt x, Limb k) {
		BigInt result(1);
		for (; k; k >>= 1) {
			if (k & 1) result *= x;
			if (k > 1) x *= x;
		}
		return result;
	}
	struct ModularPower {
		Binary modulus, one, square, work;
		Binary reciprocal, quotient, correction;
		Limb inverse = 0;
		explicit ModularPower(const BigInt &m) : modulus(m.binary()), work(2 * modulus.size() + 1) {
			const auto n = modulus.size();
			if (!(modulus[0] & 1)) {
				one.resize(n);
				one[0] = 1;
				reciprocal = (two_power(128 * n) / m).binary();
				quotient.resize(2 * n + 3);
				correction.resize(n + 1);
				return;
			}
			inverse = 1;
			for (int i = 0; i < 6; ++i) inverse *= 2 - modulus[0] * inverse;
			inverse = -inverse;
			auto r = two_power(64 * n) % m;
			one = r.binary();
			square = (r * r % m).binary();
			one.resize(n), square.resize(n);
		}
		static void product(Binary &out, std::span<const Limb> a, std::span<const Limb> b) {
			std::fill(out.begin(), out.end(), 0);
			for (std::size_t i = 0; i < a.size() && i < out.size(); ++i) {
				const auto count = std::min(b.size(), out.size() - i);
				Wide carry = 0;
				for (std::size_t j = 0; j < count; ++j) {
					carry = Wide(a[i]) * b[j] + out[i + j] + Limb(carry);
					out[i + j] = Limb(carry);
					carry >>= 64;
				}
				if (i + count < out.size()) out[i + count] = Limb(carry);
			}
		}
		static void subtract(Binary &a, const Binary &b) {
			Limb borrow = 0;
			for (std::size_t i = 0; i < b.size(); ++i) {
				Wide x = Wide(a[i]) - b[i] - borrow;
				a[i] = Limb(x);
				borrow = Limb(x >> 127);
			}
			if (a.size() > b.size()) a[b.size()] -= borrow;
		}
		bool at_least_modulus(const Binary &x) const {
			return !std::lexicographical_compare(x.rbegin(), x.rend(), modulus.rbegin(), modulus.rend());
		}
		void barrett(Binary &a, const Binary &b) {
			const auto n = modulus.size();
			product(work, a, b);
			product(quotient, std::span(work).subspan(n - 1, n + 1), reciprocal);
			product(correction, std::span(quotient).subspan(n + 1), modulus);
			a.assign(work.begin(), work.begin() + n + 1);
			subtract(a, correction);
			while (a.back()) subtract(a, modulus);
			a.pop_back();
			while (at_least_modulus(a)) subtract(a, modulus);
		}
		void multiply(Binary &a, const Binary &b) {
			if (!inverse) return barrett(a, b);
			const auto n = modulus.size();
			std::fill(work.begin(), work.end(), 0);
			for (std::size_t i = 0; i < n; ++i) {
				auto add = [&](Limb x, const Binary &v) {
					Wide carry = 0;
					for (std::size_t j = 0; j < n; ++j) {
						carry = Wide(x) * v[j] + work[i + j] + Limb(carry);
						work[i + j] = Limb(carry);
						carry >>= 64;
					}
					carry += work[i + n];
					work[i + n] = Limb(carry);
					work[i + n + 1] += Limb(carry >> 64);
				};
				add(a[i], b);
				add(work[i] * inverse, modulus);
			}
			std::copy_n(work.data() + n, n, a.data());
			if (work.back() || at_least_modulus(a)) subtract(a, modulus);
		}
		Binary raise(Binary a, const Binary &exponent) {
			a.resize(modulus.size());
			if (inverse) multiply(a, square);
			Binary result = a;
			for (auto i = exponent.rbegin(); i != exponent.rend(); ++i) {
				int bits = i == exponent.rbegin() ? std::bit_width(*i) - 1 : 64;
				while (bits--) {
					multiply(result, result);
					if (*i >> bits & 1) multiply(result, a);
				}
			}
			return result;
		}
	};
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
#if defined(__AVX2__)
		if (length <= 18) {
			compact_ = parse_short(text.data() + first, length);
			sign_ = negative ? -1 : 1;
			return;
		}
#endif
		if (length <= 36) {
			compact_ = parse_word(text.data() + first, leading);
			for (std::size_t i = first + leading; i < text.size(); i += 9)
				compact_ = compact_ * base + parse_word(text.data() + i, 9);
		} else {
			const auto count = (length - 1) / 9;
			digits_.resize(count + 1);
#if defined(__AVX2__)
			parse_blocks(digits_.data(), text.data() + first + leading, count);
#else
			for (std::size_t i = 0; i < count; ++i)
				digits_[i] = parse_word(text.data() + text.size() - 9 * (i + 1), 9);
#endif
			digits_.back() = parse_word(text.data() + first, leading);
		}
		sign_ = negative ? -1 : 1;
	}
	[[nodiscard]] int sign() const { return sign_; }
	[[nodiscard]] explicit operator bool() const { return sign_ != 0; }
	[[nodiscard]] std::size_t decimal_capacity() const {
		return compact() ? 37 : 1 + 9 * digits_.size();
	}
	[[nodiscard]] char *to_chars(char *output) const {
		char *end = output;
		if (!sign_) { *end++ = '0'; return end; }
		*end = '-';
		end += sign_ < 0;
		if (compact()) {
			if (compact_ < base) end = std::to_chars(end, output + 37, Word(compact_)).ptr;
			else if (compact_ < double_base) {
				const auto value = std::uint64_t(compact_);
				end = format_high(end, Word(value / base));
				format_word(end, Word(value % base));
				end += 9;
			} else {
				const std::uint64_t higher = compact_ / double_base, lower = compact_ % double_base;
				if (higher < base) end = format_high(end, Word(higher));
				else {
					end = format_high(end, Word(higher / base));
					format_word(end, Word(higher % base));
					end += 9;
				}
				format_word(end, Word(lower / base));
				format_word(end + 9, Word(lower % base));
				end += 18;
			}
			return end;
		}
		end = format_high(end, digits_.back());
		for (std::size_t i = digits_.size() - 1; i; --i) {
			format_word(end, digits_[i - 1]);
			end += 9;
		}
		return end;
	}
	[[nodiscard]] std::string to_string() const {
		if (compact()) {
			char output[37];
			return std::string(output, to_chars(output));
		}
		std::string result(decimal_capacity(), '0');
		result.resize(to_chars(result.data()) - result.data());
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
			if ((a.compact_ | b.compact_) <= UINT64_MAX)
				return BigInt(Wide(std::uint64_t(a.compact_)) * std::uint64_t(b.compact_), a.sign_ * b.sign_);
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
			auto rem = bigint_detail::divide_word(quotient, Word(b.compact_));
			return {BigInt(std::move(quotient), a.sign_ * b.sign_), BigInt(rem, a.sign_)};
		}
		return divide_large(a, b);
	}
	[[nodiscard]] friend BigInt sqrt(const BigInt &a) {
		if (a.sign_ < 0) throw std::domain_error("BigInt square root of negative number");
		if (a.compact()) return BigInt(bigint_detail::sqrt_compact(a.compact_), 1);
		return BigInt(bigint_detail::sqrt_words(a.digits_), 1);
	}
	[[nodiscard]] friend BigInt abs(BigInt value) { if (value.sign_ < 0) value.sign_ = 1; return value; }
	[[nodiscard]] friend BigInt gcd(BigInt a, BigInt b) {
		if (a.sign_ < 0) a.sign_ = 1;
		if (b.sign_ < 0) b.sign_ = 1;
		if (a < b) std::swap(a, b);
		while (b && !a.compact()) {
			if (lehmer(a, b)) continue;
			a %= b;
			std::swap(a, b);
		}
		if (!b) return a;
		Wide x = a.compact_, y = b.compact_;
		while (y) { Wide t = x % y; x = y; y = t; }
		return BigInt(x, 1);
	}
	[[nodiscard]] friend BigInt lcm(const BigInt &a, const BigInt &b) {
		if (!a || !b) return {};
		return abs((a / gcd(a, b)) * b);
	}
	[[nodiscard]] friend BigInt kth_root(const BigInt &a, std::uint64_t k) {
		if (!k || a.sign_ < 0) throw std::domain_error("BigInt root");
		if (k == 1 || !a) return a;
		if (k == 2) return sqrt(a);
		if (a.compact() && a.compact_ <= UINT64_MAX) return ::kth_root(Limb(a.compact_), k);
		Magnitude buffer;
		const auto &v = a.magnitude(buffer);
		if (k >= 30 * v.size()) return 1;
		const std::size_t n = v.size() - 1;
		const long double top = v[n] + static_cast<long double>(v[n - 1]) / base;
		const auto shift = n / k;
		const long double fraction = (std::log(top) + (n % k) * std::log(static_cast<long double>(base))) / k;
		const Wide leading = Wide(std::exp(fraction) * (shift ? base : 1)) + 1;
		BigInt root(leading, 1);
		if (shift > 1) {
			Magnitude scale(shift);
			scale.back() = 1;
			root *= BigInt(std::move(scale), 1);
		}
		for (bool first = true;; first = false) {
			auto q = a / power(root, k - 1);
			if (q >= root) {
				if (!first || power(root + 1, k) > a) return root;
				root += (q - root) / k;
			} else {
				root -= (root - q + (k - 1)) / k;
			}
		}
	}
	[[nodiscard]] friend BigInt operator<<(const BigInt &a, std::uint64_t k) {
		if (!a || !k) return a;
		if (k >= Limb(60) * (Limb(1) << 24)) throw std::length_error("BigInt shift length");
		if (k < 30 && !a.compact()) return BigInt(bigint_detail::multiply_word(a.digits_, Word(1) << k), a.sign_);
		return a * two_power(k);
	}
	[[nodiscard]] friend BigInt operator>>(const BigInt &a, std::uint64_t k) {
		if (!a || !k) return a;
		if (k >= (a.compact() ? 128 : 30 * a.digits_.size())) return a.sign_ < 0 ? -1 : 0;
		if (a.compact()) return BigInt(a.sign_ < 0 ? ((a.compact_ - 1) >> k) + 1 : a.compact_ >> k, a.sign_);
		auto [q, r] = divmod(a, two_power(k));
		if (r.sign_ < 0) --q;
		return q;
	}
	[[nodiscard]] friend BigInt operator&(const BigInt &a, const BigInt &b) { return bitwise(a, b, std::bit_and<>{}); }
	[[nodiscard]] friend BigInt operator|(const BigInt &a, const BigInt &b) { return bitwise(a, b, std::bit_or<>{}); }
	[[nodiscard]] friend BigInt operator^(const BigInt &a, const BigInt &b) { return bitwise(a, b, std::bit_xor<>{}); }
	BigInt &operator<<=(std::uint64_t k) { return *this = *this << k; }
	BigInt &operator>>=(std::uint64_t k) { return *this = *this >> k; }
	BigInt &operator&=(const BigInt &b) { return *this = *this & b; }
	BigInt &operator|=(const BigInt &b) { return *this = *this | b; }
	BigInt &operator^=(const BigInt &b) { return *this = *this ^ b; }
	[[nodiscard]] friend BigInt pow_mod(BigInt a, const BigInt &e, const BigInt &m) {
		if (m.sign_ <= 0 || e.sign_ < 0) throw std::domain_error("BigInt modular power");
		if (m == 1) return 0;
		if (!e) return 1;
		a %= m;
		if (a.sign_ < 0) a += m;
		if (!a || a == 1 || e == 1) return a;
		auto exponent = e.binary();
		if (m.compact() && m.compact_ <= UINT64_MAX) {
			Limb r = 1, p = Limb(m.compact_), x = Limb(a.compact_);
			for (auto i = exponent.rbegin(); i != exponent.rend(); ++i)
				for (int j = i == exponent.rbegin() ? std::bit_width(*i) : 64; j--;) {
					r = Wide(r) * r % p;
					if (*i >> j & 1) r = Wide(r) * x % p;
				}
			return r;
		}
		if ((e.compact() && e.compact_ < 8) || (m.digits_.size() >= 96 && (!(m.digits_.front() & 1) || m.digits_.size() >= 192))) {
			BigInt result = a;
			for (auto i = exponent.rbegin(); i != exponent.rend(); ++i) {
				int bits = i == exponent.rbegin() ? std::bit_width(*i) - 1 : 64;
				while (bits--) {
					result = result * result % m;
					if (*i >> bits & 1) result = result * a % m;
				}
			}
			return result;
		}
		ModularPower ring(m);
		auto result = ring.raise(a.binary(), exponent);
		if (ring.inverse) {
			Binary unit(result.size());
			unit[0] = 1;
			ring.multiply(result, unit);
		}
		return from_binary(result);
	}
	[[nodiscard]] friend bool is_prime(const BigInt &a, int rounds = 32) {
		if (rounds <= 0) throw std::invalid_argument("BigInt primality rounds");
		if (a.sign_ <= 0) return false;
		if (a.compact() && a.compact_ <= UINT64_MAX)
			return is_prime_detail::check(Limb(a.compact_), [](const auto &m) { return is_prime_detail::prime(m); });
		for (auto p : is_prime_detail::small_primes) if (!(a % p)) return false;
		ModularPower ring(a);
		const auto minus_one = a - 1;
		const auto words = minus_one.binary();
		std::size_t s = 0;
		while (!words[s / 64]) s += 64;
		s += std::countr_zero(words[s / 64]);
		const auto exponent = (minus_one >> s).binary();
		auto negative = (a - from_binary(ring.one)).binary();
		negative.resize(ring.one.size());
		std::random_device random;
		std::uniform_int_distribution<Limb> sample;
		const auto mask = UINT64_MAX >> std::countl_zero(words.back());
		Binary base(words.size());
		auto upper = (a - 2).binary();
		upper.resize(words.size());
		for (int i = 0; i < rounds; ++i) {
			do {
				for (auto &x : base) x = sample(random);
				base.back() &= mask;
			} while (std::lexicographical_compare(upper.rbegin(), upper.rend(), base.rbegin(), base.rend()) ||
				(base[0] < 2 && std::all_of(base.begin() + 1, base.end(), [](Limb x) { return !x; })));
			auto x = ring.raise(base, exponent);
			if (x == ring.one || x == negative) continue;
			for (std::size_t j = 1; j < s; ++j) {
				ring.multiply(x, x);
				if (x == negative || x == ring.one) break;
			}
			if (x != negative) return false;
		}
		return true;
	}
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


#line 18 "math/bigint_divmod.hpp"

namespace bigint_divmod_detail {
using Word = std::uint32_t;
using Wide = std::uint64_t;
using Words = std::vector<Word>;
using bigint_add_detail::strip_sign;
namespace block = bigint_detail::block_division;

using bigint_detail::quads;

inline void store_eight(char *p, Word x) {
	std::memcpy(p, quads[x / 10000].data(), 4);
	std::memcpy(p + 4, quads[x % 10000].data(), 4);
}

inline char *write_top(char *p, Word x, bool neg) {
	char tmp[8];
	store_eight(tmp, x);
	unsigned i = 0;
	while (i < 7 && tmp[i] == '0') ++i;
	p -= 8 - i;
	std::memcpy(p, tmp + i, 8 - i);
	if (neg && x) *--p = '-';
	return p;
}

inline char *write_word(char *p, Wide x, bool neg) {
	if (x >= 10000000000000000ULL) {
		p -= 8;
		store_eight(p, x % 100000000);
		x /= 100000000;
	}
	if (x >= 100000000) {
		p -= 8;
		store_eight(p, x % 100000000);
		x /= 100000000;
	}
	return write_top(p, x, neg);
}

inline Wide read_word(std::string_view s) {
	Wide v = 0;
	for (char c : s) v = v * 10 + (c - '0');
	return v;
}

#if CP_GCC_LINUX64 && !defined(__FAST_MATH__) && __LDBL_MANT_DIG__ >= 64 && __DBL_MANT_DIG__ == 53
inline Words read(std::string_view s, bool extend = false) {
	Words a((s.size() + 7) / 8 + extend);
	if (extend) a.pop_back();
	unsigned i = 0;
#if defined(__AVX2__)
	while (s.size() >= 64) {
		auto parse = [](const char *p) {
			const auto x = _mm256_sub_epi8(bigint_add_detail::load(p), _mm256_set1_epi8('0'));
			const auto y = _mm256_maddubs_epi16(x, _mm256_set1_epi16((1 << 8) + 10));
			return _mm256_madd_epi16(y, _mm256_set1_epi32((1 << 16) + 100));
		};
		auto end = s.data() + s.size();
		const auto digits = _mm256_packus_epi32(parse(end - 64), parse(end - 32));
		const auto pairs = _mm256_madd_epi16(digits, _mm256_set1_epi32((1 << 16) + 10000));
		bigint_add_detail::store(a.data() + i, _mm256_permutevar8x32_epi32(pairs, _mm256_setr_epi32(7, 6, 3, 2, 5, 4, 1, 0)));
		s.remove_suffix(64);
		i += 8;
	}
#endif
	while (s.size() >= 8) {
		Wide v;
		std::memcpy(&v, s.data() + s.size() - 8, 8);
		v &= 0x0f0f0f0f0f0f0f0fULL;
		v = (v * 10 + (v >> 8)) & 0x00ff00ff00ff00ffULL;
		v = (v * 100 + (v >> 16)) & 0x0000ffff0000ffffULL;
		a[i++] = Word(v * 10000 + (v >> 32));
		s.remove_suffix(8);
	}
	if (!s.empty()) a[i] = read_word(s);
	return a;
}

inline char *write(char *end, const Words &a, bool neg) {
	if (a.empty()) {
		*--end = '0';
		return end;
	}
	for (std::size_t i = 0; i + 1 < a.size(); ++i) {
		end -= 8;
		store_eight(end, a[i]);
	}
	return write_top(end, a.back(), neg);
}
#endif

struct Result {
	char *quotient, *remainder;
};

inline char *copy_digits(char *end, std::string_view s, bool neg) {
	end -= s.size();
	std::memcpy(end, s.data(), s.size());
	if (neg && s != "0") *--end = '-';
	return end;
}

inline Result divide(std::string_view a, std::string_view b, char *end, char between,
                     [[maybe_unused]] block::Workspace *workspace = nullptr) {
	const bool sa = strip_sign(a), sb = strip_sign(b);
	if (b == "0") throw std::domain_error("Division by zero");
	if (a.size() <= 18 && b.size() <= 18) {
		Wide x = read_word(a), y = read_word(b);
		auto r = write_word(end, x % y, sa);
		r[-1] = between;
		return {write_word(r - 1, x / y, sa != sb), r};
	}
	if (const auto [q, r] = block::split_digits(a, b); !q.empty()) {
		auto mid = copy_digits(end, r, sa);
		mid[-1] = between;
		return {copy_digits(mid - 1, q, sa != sb), mid};
	}
#if CP_GCC_LINUX64 && !defined(__FAST_MATH__) && __LDBL_MANT_DIG__ >= 64 && __DBL_MANT_DIG__ == 53
	if (a.size() <= 8 * (1u << 24) && b.size() <= 8 * ((1u << 18) - 2) && __builtin_cpu_supports("avx2") &&
	    __builtin_cpu_supports("fma") && _MM_GET_ROUNDING_MODE() == _MM_ROUND_NEAREST) {
		auto [q, r] = block::Division<10000>::divide(read(a, true), read(b), workspace);
		auto mid = write(end, r, sa);
		mid[-1] = between;
		return {write(mid - 1, q, sa != sb), mid};
	}
#endif
	auto [q, r] = divmod(BigInt(a), BigInt(b));
	auto mid = copy_digits(end, r.to_string(), sa);
	mid[-1] = between;
	return {copy_digits(mid - 1, q.to_string(), sa != sb), mid};
}
#if defined(__AVX2__)
inline char *store_short(char *p, Wide x, bool negative) {
	if (x >= 100000000) {
		p -= 8;
		store_eight(p, x % 100000000);
		x /= 100000000;
	}
	Word hi, lo;
	std::memcpy(&hi, quads[x / 10000].data(), 4);
	std::memcpy(&lo, quads[x % 10000].data(), 4);
	Wide u = hi + (Wide(lo) << 32);
	std::memcpy(p - 8, &u, 8);
	p -= 8 - (std::countr_zero((u ^ 0x3030303030303030ULL) | 0x0100000000000000ULL) >> 3);
	p[-1] = '-';
	return p - (negative && x != 0);
}

inline bool compact(const char *&p, char *&out, char separator, char between, bigint_add_detail::Block last, Wide &bits) {
	using bigint_add_detail::load;
	using bigint_add_detail::short_digits;
	const unsigned right = std::countr_zero(bits), total = std::countr_zero(bits & (bits - 1)), left = total - right - 1;
	if (right - 1 >= 16 || left - 1 >= 16) return false;
	const bool sa = *(p - total) == '-', sb = *(p - right) == '-';
	if (left <= 4 && right <= 4 && !(sa || sb) && *(p - total) != '+' && *(p - right) != '+') {
		auto read4 = [](const char *e, unsigned n) {
			Word v;
			std::memcpy(&v, e - 4, 4);
			v &= 0x0f0f0f0fU << (32 - n * 8);
			v = (v * 10 + (v >> 8)) & 0x00ff00ffU;
			return (v * 100 + (v >> 16)) & 65535u;
		};
		auto put4 = [](char *p, Word x) {
			Word v;
			std::memcpy(&v, quads[x].data(), 4);
			std::memcpy(p - 4, &v, 4);
			return p - 4 + (std::countr_zero((v ^ 0x30303030u) | 0x01000000u) >> 3);
		};
		Word a = read4(p - right - 1, left), b = read4(p, right);
		if (!b) throw std::domain_error("Division by zero");
		p -= total + 1;
		bits >>= total + 1;
		*--out = separator;
		out = put4(out, a % b);
		*--out = between;
		out = put4(out, a / b);
		return true;
	}
	auto x = short_digits<10>(load(p - right - 33), left), y = short_digits<10>(last, right);
	auto z = _mm256_permute2x128_si256(x, y, 0x31);
	const auto h = _mm256_maddubs_epi16(z, _mm256_set1_epi16((1 << 8) + 10));
	const auto s = _mm256_madd_epi16(h, _mm256_set1_epi32((1 << 16) + 100));
	const auto t = _mm256_madd_epi16(_mm256_packus_epi32(s, s), _mm256_set1_epi32((1 << 16) + 10000));
	Wide a = Wide(_mm256_extract_epi32(t, 0)) * 100000000 + _mm256_extract_epi32(t, 1);
	Wide b = Wide(_mm256_extract_epi32(t, 4)) * 100000000 + _mm256_extract_epi32(t, 5);
	if (!b) throw std::domain_error("Division by zero");
	p -= total + 1;
	bits >>= total + 1;
	*--out = separator;
	out = store_short(out, a % b, sa);
	*--out = between;
	out = store_short(out, a / b, sa != sb);
	return true;
}
#endif
inline std::string_view batch(std::string_view input, std::span<char> buffer, char separator, char between) {
	block::Workspace workspace;
	assert(buffer.size() / 2 >= input.size());
	if (input.empty()) return {};
	const char *begin = input.data(), *p = begin + input.size();
	char *end = buffer.data() + buffer.size(), *out = end;
	bigint_add_detail::skip(begin, p);
	while (p != begin) {
#if defined(__AVX2__)
		while (p - begin >= 96) {
			using bigint_add_detail::load;
			using bigint_add_detail::reverse_separators;
			const auto last = load(p - 32);
			Wide bits = (Wide(reverse_separators(load(p - 64))) << 32) | reverse_separators(last);
			if (!compact(p, out, separator, between, last, bits)) break;
			compact(p, out, separator, between, load(p - 32), bits);
		}
		bigint_add_detail::skip(begin, p);
		if (p == begin) break;
#endif
		const auto b = bigint_add_detail::token(begin, p);
		bigint_add_detail::skip(begin, p);
		const auto a = bigint_add_detail::token(begin, p);
		*--out = separator;
		out = divide(a, b, out, between, &workspace).quotient;
		bigint_add_detail::skip(begin, p);
	}
	return {out, end};
}
}

[[nodiscard]] inline std::pair<std::string, std::string> bigint_divmod(std::string_view a, std::string_view b) {
	std::string result(a.size() + b.size() + 2, '0');
	auto [q, r] = bigint_divmod_detail::divide(a, b, result.data() + result.size(), ' ');
	return {std::string(q, r - 1), std::string(r, result.data() + result.size())};
}

[[nodiscard]] inline std::string_view bigint_divmod_batch(std::string_view input, std::span<char> buffer, char separator = '\n',
                                                          char between = ' ') {
	return bigint_divmod_detail::batch(input, buffer, separator, between);
}

#line 1 "test/fixtures/bigint_batch_io.hpp"



#line 7 "test/fixtures/bigint_batch_io.hpp"
#include <cstdio>
#if defined(__linux__)
#include <sys/mman.h>
#include <sys/stat.h>
#endif

template <std::size_t capacity, std::size_t factor = 1>
int run_bigint_batch(auto operation) {
#if defined(__linux__)
	alignas(1 << 21)
#endif
	static char output[capacity * factor];
	std::string_view input;
#if defined(__linux__)
	struct stat st;
	if (fstat(0, &st) == 0 && S_ISREG(st.st_mode) && st.st_size > 0) {
		void *p = mmap(nullptr, st.st_size, PROT_READ, MAP_PRIVATE | MAP_POPULATE, 0, 0);
		if (p != MAP_FAILED) input = {static_cast<const char *>(p), std::size_t(st.st_size)};
	}
#endif
	if (input.empty()) {
		static char buffer[capacity];
		input = {buffer, std::fread(buffer, 1, sizeof buffer, stdin)};
	}
	while (!input.empty() && input.front() > ' ') input.remove_prefix(1);
	std::setbuf(stdout, nullptr);
	while (!input.empty()) {
		constexpr std::size_t chunk = 1 << 18;
		const auto newline = input.substr(0, 2 * chunk).find('\n', chunk);
		const auto length = newline == input.npos ? input.size() : newline + 1;
#if defined(__linux__)
		if (length >= 1 << 20) madvise(output, sizeof output, MADV_HUGEPAGE);
#endif
		const auto results = operation(input.substr(0, length), std::span<char>(output));
		if (std::fwrite(results.data(), 1, results.size(), stdout) != results.size()) return 1;
		input.remove_prefix(length);
	}
	return 0;
}


#line 4 "test/bigint_divide.test.cpp"

int main() {
	return run_bigint_batch<9 << 20, 2>([](auto input, auto buffer) { return bigint_divmod_batch(input, buffer); });
}
