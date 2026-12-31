#ifndef CONVOLUTION_MOD_FFT_HPP
#define CONVOLUTION_MOD_FFT_HPP

#include "compiler_features.hpp"
#include <array>
#include <bit>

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
#endif
