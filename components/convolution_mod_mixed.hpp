#ifndef CONVOLUTION_MOD_MIXED_HPP
#define CONVOLUTION_MOD_MIXED_HPP

#include "convolution_mod_fft.hpp"
#include "ntt_mod_33292289.hpp"

#if CP_GCC_LINUX64
#include <immintrin.h>
#pragma GCC push_options
_Pragma("GCC target(\"avx2,fma\")")
#pragma GCC optimize("O3", "no-fast-math", "fp-contract=off")
namespace convolution_mod_detail::mixed {
using Word = unsigned;
constexpr Word prime = 998244353, mod = 1000000007;
constexpr double norm_product_squared_limit = 2.16e45, residual_limit = 9e7;
static_assert(175 * 0x1p-53 * 4.65e22 + residual_limit + 1 < prime);

using Vec = __m256i;
using Doubles = fft::Vec;
inline Doubles real(double x) { return fft::broadcast(x); }
inline Vec integer(int x) { return _mm256_set1_epi32(x); }
inline Vec half(Vec x) {
	return _mm256_srli_epi32(
		_mm256_add_epi32(
			x, _mm256_and_si256(_mm256_sub_epi32(integer(0), _mm256_and_si256(x, integer(1))), integer(mod))),
		1);
}
constexpr Word medium_prime = ntt_mod_detail::medium_ntt::P;
constexpr double medium_bound = 8.1e20, gaussian_bound = 6.8e17, direct_bound = 2.4e13;
static_assert(180 * 0x1p-53 * direct_bound < 0.5);
static_assert(180 * 0x1p-53 * gaussian_bound * (31348 + 3943) < prime / 2);
static_assert(180 * 0x1p-53 * medium_bound < medium_prime / 2);
static_assert(179 * 0x1p-53 * 2.5e22 < prime / 2);
static_assert(medium_bound / medium_prime + 4 < 0x1p46);
static_assert(mod % 4 == 3 && 4ULL * mod < 0x100000000ULL);
constexpr double round_bias = 0x1.8p52;
static_assert(4.65e22 / prime + 2 < 0x1p46);
static_assert(2 * mod < (1u << 31));
struct Quotients {
	Doubles raw, multiple;
};
#if defined(__AVX512F__) && defined(__AVX512DQ__)
using Part = __m256i;
inline Part load_part(const Word *p) { return _mm256_load_si256(reinterpret_cast<const Part *>(p)); }
inline Doubles expand(Part r) { return _mm512_cvtepi32_pd(r); }
inline Doubles madd(Doubles a, Doubles b, Doubles c) { return _mm512_fmadd_pd(a, b, c); }
inline void check_error(Doubles &err, Doubles x, Doubles q, Doubles r) {
	const auto residual = _mm512_fnmadd_pd(q, real(prime), x) - r;
	err = _mm512_max_pd(err, _mm512_andnot_pd(real(-0.), residual));
}
inline Vec narrow(Doubles a) { return _mm512_cvtepi64_epi32(_mm512_castpd_si512(a)); }
#else
using Part = __m128i;
inline Part load_part(const Word *p) { return _mm_load_si128(reinterpret_cast<const Part *>(p)); }
inline Doubles expand(Part r) { return _mm256_cvtepi32_pd(r); }
inline Doubles madd(Doubles a, Doubles b, Doubles c) { return _mm256_fmadd_pd(a, b, c); }
inline void check_error(Doubles &err, Doubles x, Doubles q, Doubles r) {
	const auto residual = _mm256_fnmadd_pd(q, real(prime), x) - r;
	err = _mm256_max_pd(err, _mm256_andnot_pd(real(-0.), residual));
}
inline Vec narrow(Doubles a, Doubles b) {
	const auto f = _mm256_shuffle_ps(_mm256_castpd_ps(a), _mm256_castpd_ps(b), 0x88);
	return _mm256_permute4x64_epi64(_mm256_castps_si256(f), 0xd8);
}
#endif
template <Word p, bool check> inline Quotients quotients(Doubles x, Part low, Doubles &err) {
	const auto r = expand(low), bias = real(round_bias);
	const auto rounded = madd(x - r, real(1. / p), bias), q = rounded - bias;
	if constexpr (check) check_error(err, x, q, r);
	return {rounded, madd(x, real(1. / mod), bias)};
}
template <int scale> inline Vec finish(Vec x, Vec y) {
	auto d = _mm256_sub_epi32(x, _mm256_mullo_epi32(y, integer(mod)));
	d = _mm256_min_epu32(d, _mm256_add_epi32(d, integer(mod)));
	if constexpr (scale == 2) {
		auto q = _mm256_mullo_epi32(_mm256_and_si256(d, integer(3)), integer(mod));
		return _mm256_srli_epi32(_mm256_add_epi32(d, q), 2);
	}
	if constexpr (scale == 1) return half(d);
	return d;
}
template <int scale, Word p> inline Vec reduce(Vec r, Vec q, Vec k) {
	return finish<scale>(_mm256_add_epi32(r, _mm256_mullo_epi32(q, integer(p))), k);
}
template <int scale, Word p = prime, bool check = true>
inline void recover(Word *lo, Word *hi, Doubles x, Doubles y, Doubles &err) {
	const auto r = p == 1 ? Part{} : load_part(lo), s = p == 1 ? Part{} : load_part(hi);
	const auto u = quotients<p, check>(x, r, err), v = quotients<p, check>(y, s, err);
#if defined(__AVX512F__) && defined(__AVX512DQ__)
	_mm256_store_si256(reinterpret_cast<Vec *>(lo), reduce<scale, p>(r, narrow(u.raw), narrow(u.multiple)));
	_mm256_store_si256(reinterpret_cast<Vec *>(hi), reduce<scale, p>(s, narrow(v.raw), narrow(v.multiple)));
#else
	auto d = reduce<scale, p>(_mm256_set_m128i(s, r), narrow(u.raw, v.raw), narrow(u.multiple, v.multiple));
	_mm_store_si128(reinterpret_cast<Part *>(lo), _mm256_castsi256_si128(d));
	_mm_store_si128(reinterpret_cast<Part *>(hi), _mm256_extracti128_si256(d, 1));
#endif
}
template <int scale> [[gnu::always_inline]] inline void gaussian_pair(Word *lo, Word *hi, Doubles x, Doubles y) {
	constexpr int a = 31348, b = 3943;
	static_assert(a * a + b * b == int(prime));
	static_assert((a + std::uint64_t(b) * ntt_mod_detail::large998::root4) % prime == 0);
	const auto r = load_part(lo);
	const auto t = x - expand(r), bias = real(round_bias);
	const auto u = madd(madd(t, real(a), y * real(b)), real(1. / prime), bias);
	const auto v = madd(madd(y, real(a), t * real(-b)), real(1. / prime), bias);
	const auto k = madd(x, real(1. / mod), bias), l = madd(y, real(1. / mod), bias);
#if defined(__AVX512F__) && defined(__AVX512DQ__)
	Vec p = _mm256_add_epi32(
		r, _mm256_sub_epi32(_mm256_mullo_epi32(narrow(u), integer(a)), _mm256_mullo_epi32(narrow(v), integer(b))));
	Vec q = _mm256_add_epi32(_mm256_mullo_epi32(narrow(u), integer(b)), _mm256_mullo_epi32(narrow(v), integer(a)));
	_mm256_store_si256(reinterpret_cast<Vec *>(lo), finish<scale>(p, narrow(k)));
	_mm256_store_si256(reinterpret_cast<Vec *>(hi), finish<scale>(q, narrow(l)));
#else
	Vec z = narrow(u, v);
	Vec d = _mm256_add_epi32(
		_mm256_mullo_epi32(z, integer(a)),
		_mm256_mullo_epi32(_mm256_permute2f128_si256(z, z, 1), _mm256_setr_epi32(-b, -b, -b, -b, b, b, b, b)));
	d = _mm256_add_epi32(d, _mm256_zextsi128_si256(r));
	d = finish<scale>(d, narrow(k, l));
	_mm_store_si128(reinterpret_cast<Part *>(lo), _mm256_castsi256_si128(d));
	_mm_store_si128(reinterpret_cast<Part *>(hi), _mm256_extracti128_si256(d, 1));
#endif
}
template <int scale, Word p = prime, bool check = p == prime>
bool combine(Word *a, fft::Buffer first, fft::Buffer second, std::size_t n) {
	static_assert(!check || p == prime);
	Doubles error = real(0);
	const auto s = real(4. / n), t = real(2.8284271247461901 / n);
	for (std::size_t i = 0; i < n / 2; i += fft::lanes) {
		auto x = fft::get(first + 2 * i), y = fft::get(second + 2 * i), u = x + y, v = x - y;
		if constexpr (p == 0) {
			gaussian_pair<scale>(a + i, a + i + n, u.r * s, u.i * s);
			gaussian_pair<scale>(a + i + n / 2, a + i + n + n / 2, (v.r + v.i) * t, (v.i - v.r) * t);
		} else {
			recover<scale, p, check>(a + i, a + i + n, u.r * s, u.i * s, error);
			recover<scale, p, check>(a + i + n / 2, a + i + n + n / 2, (v.r + v.i) * t, (v.i - v.r) * t, error);
		}
	}
#if defined(__AVX512F__) && defined(__AVX512DQ__)
	return !_mm512_cmp_pd_mask(error, real(residual_limit), _CMP_GE_OQ);
#else
	return !_mm256_movemask_pd(_mm256_cmp_pd(error, real(residual_limit), _CMP_GE_OQ));
#endif
}

#if defined(__AVX512F__) && defined(__AVX512DQ__)
template <bool twice> double center(Word *a, std::size_t n) {
	__m512d sum = _mm512_setzero_pd();
	for (std::size_t i = 0; i < n; i += 16) {
		auto x = _mm512_load_si512(a + i);
		if constexpr (twice) {
			x = _mm512_add_epi32(x, x);
			x = _mm512_min_epu32(x, _mm512_sub_epi32(x, _mm512_set1_epi32(mod)));
		}
		auto z = _mm512_mask_sub_epi32(x, _mm512_cmpgt_epi32_mask(x, _mm512_set1_epi32(mod / 2)), x,
									   _mm512_set1_epi32(mod));
		_mm512_store_si512(a + i, z);
		auto l = _mm512_cvtepi32_pd(_mm512_castsi512_si256(z)),
			 h = _mm512_cvtepi32_pd(_mm512_extracti64x4_epi64(z, 1));
		sum = _mm512_fmadd_pd(l, l, sum) + h * h;
	}
	return _mm512_reduce_add_pd(sum);
}
#else
template <bool twice> double center(Word *a, std::size_t n) {
	Doubles sum = real(0), sum2 = real(0);
	for (std::size_t i = 0; i < n; i += 8) {
		Vec x = _mm256_load_si256(reinterpret_cast<const Vec *>(a + i));
		if constexpr (twice) {
			x = _mm256_add_epi32(x, x);
			x = _mm256_min_epu32(x, _mm256_sub_epi32(x, integer(mod)));
		}
		Vec z = _mm256_sub_epi32(x, _mm256_and_si256(_mm256_cmpgt_epi32(x, integer(mod / 2)), integer(mod)));
		_mm256_store_si256(reinterpret_cast<Vec *>(a + i), z);
		Doubles l = _mm256_cvtepi32_pd(_mm256_castsi256_si128(z)),
				h = _mm256_cvtepi32_pd(_mm256_extracti128_si256(z, 1));
		sum = _mm256_fmadd_pd(l, l, sum);
		sum2 = _mm256_fmadd_pd(h, h, sum2);
	}
	sum += sum2;
	return sum[0] + sum[1] + sum[2] + sum[3];
}
#endif

template <bool twice> void undo(Word *a, std::size_t n) {
	for (std::size_t i = 0; i < n; i += 8) {
		Vec x = _mm256_load_si256(reinterpret_cast<const Vec *>(a + i));
		x = _mm256_min_epu32(x, _mm256_add_epi32(x, integer(mod)));
		if constexpr (twice) x = half(x);
		_mm256_store_si256(reinterpret_cast<Vec *>(a + i), x);
	}
}

[[gnu::noinline]] inline void gaussian_product(const Word *a, const Word *b, Word *out, Word n) {
	using namespace ntt_mod_detail::large998;
	const U s = n / 4;
	U *work = out + n + 16;
	Engine<> eng{::new (static_cast<void *>(work + n + 16)) Factor[n / 4]};
	eng.init(n / 4);
	constexpr U w = power(3, (P - 1) / 16), t = mult(w, root4);
	constexpr Factor v0 = Factor::make(mult(root8, radix)), v1 = Factor::make(w), v2 = Factor::make(t);
	auto prepare = [&](const U *__restrict__ src, U *__restrict__ dst) __attribute__((target("avx2"))) {
		for (U j = 0; j < s; j += lanes) {
			W x = load_wide(src + j), y = load_wide(src + j + s), z = v0(load_wide(src + j + 2 * s)),
			  h = v0(load_wide(src + j + 3 * s));
			W u = shrink(x + z), v = shrink(x - z), p = v1(y + h), r = v2(y - h);
			store(dst + j, u + p);
			store(dst + s + j, u - p);
			store(dst + 2 * s + j, v + r);
			store(dst + 3 * s + j, v - r);
		}
	};
	const U e = 31 + 3 * ((std::countr_zero(s) - 11) / 2);
	const U q = P - mult(power(n / 8, P - 2), power(radix, e));
	const U iq = mult(power(q, P - 2), radix);
	const U u = add(midpoint, mult(iq, P - bias)), v = add(midpoint, mult(iq, mult(root8, bias)));
	prepare(a, out);
	prepare(b, work);
	for (U i = 0; i < 2; i++) {
		U alpha = scale_value(0, root8), shift = i ? P - alpha : alpha, f = i ? t : w;
		U a1 = shift_value(shift), a2 = scale_value(shift, mult(f, inverse_radix));
		U b1 = unshift(ntt_mod_detail::large998::half(i ? add(u, v) : sub(u, v))), b2 = sub(midpoint, mult(f, b1));
		eng.solve(out + 2 * i * s, work + 2 * i * s, s, 8 + 2 * i,
				  {add(a1, a2), ntt_mod_detail::large998::half(sub(b1, b2))});
		eng.solve(out + (2 * i + 1) * s, work + (2 * i + 1) * s, s, 9 + 2 * i,
				  {sub(a1, a2), ntt_mod_detail::large998::half(add(b1, b2))});
	}
	const Factor q0 = Factor::make(q), q1 = Factor::make(mult(q, root8_cubed)), r0 = eng.g(2).w, r1 = eng.g(2).t;
	for (U i = 0; i < s; i += lanes) {
		W a0 = load_wide(out + i), a1 = load_wide(out + s + i), a2 = load_wide(out + 2 * s + i),
		  a3 = load_wide(out + 3 * s + i);
		W x = shrink(a0 + a1), y = r0(a1 - a0), z = shrink(a2 + a3), h = r1(a3 - a2);
		store(out + i, q0(x + z));
		store(out + i + s, q0(y + h));
		store(out + i + 2 * s, q1(z - x));
		store(out + i + 3 * s, q1(h - y));
	}
}

[[gnu::noinline]] inline void low_product(const Word *a, const Word *b, Word *out, Word n) {
	using namespace ntt_mod_detail::large998;
	static_assert(P == prime);
	const U s = n / 4;
	U *work = out + 2 * n + 16;
	Engine<> eng{::new (static_cast<void *>(work + n + 16)) Factor[n / 8]};
	eng.init(n / 8);
	const U e = 30 + 3 * ((std::countr_zero(s) - 11) / 2);
	Head head(P - mult(power(n / 4, P - 2), power(radix, e)), 0);
	constexpr Factor v0 = Factor::make(mult(root4, radix)), v1 = Factor::make(root4), v2 = Factor::make(root8),
					 v3 = Factor::make(root8_cubed);
	for (U i = 0; i < 2; i++) {
		auto prepare = [&](const U *__restrict__ src, U *__restrict__ dst) __attribute__((target("avx2"))) {
			for (U j = 0; j < s; j += lanes) {
				W x = load_wide(src + j), y = load_wide(src + j + s), z = load_wide(src + j + 2 * s),
				  t = load_wide(src + j + 3 * s);
				if (i) {
					z = v0(z);
					t = v0(t);
				}
				W u = shrink(x + z), v = shrink(x - z), p = i ? v2(y + t) : shrink(y + t),
				  r = i ? v3(y - t) : v1(y - t);
				store(dst + j, u + p);
				store(dst + s + j, u - p);
				store(dst + 2 * s + j, v + r);
				store(dst + 3 * s + j, v - r);
			}
		};
		U *p = out + n * i;
		prepare(a, p);
		prepare(b, work);
		for (U j = 0; j < 4; j++) eng.solve(p + j * s, work + j * s, s, 4 * i + j, head.before[4 * i + j]);
	}
	leave8<false>(out, s, head.sc, head.si);
}
template <bool twice, bool compact> bool run(Word *left, Word *right, Word *out, Word *scratch, std::size_t n) {
	const double x = center<twice>(left, n);
	bool twice_right = twice && x <= medium_bound && right[0] > mod / 3 && right[0] < 2 * mod / 3;
	double y = twice_right ? center<true>(right, n) : center<false>(right, n);
	if (twice_right && x * y > medium_bound * medium_bound) {
		undo<true>(right, n);
		twice_right = false;
		y = center<false>(right, n);
	}
	const double bound = x * y;
	if (bound <= norm_product_squared_limit) {
		const bool direct = bound <= direct_bound * direct_bound;
		const bool gaussian = bound <= gaussian_bound * gaussian_bound;
		const bool medium = bound <= medium_bound * medium_bound;
		fft::Buffer first{compact ? out + 2 * n : scratch}, second = compact ? fft::Buffer{scratch} : first + n;
		if constexpr (!compact) fft::approximate(left, right, {out}, first, n);
		if (!direct) {
			if (gaussian) gaussian_product(left, right, out, n);
			else if (medium)
				ntt_mod_detail::medium_ntt::multiply(left, right, out, n);
			else
				low_product(left, right, out, n);
		}
		if constexpr (compact) fft::approximate<true>(left, right, {left}, first, n);
		if (direct) {
			if (twice_right) return combine<2, 1>(out, first, second, n);
			return combine<twice, 1>(out, first, second, n);
		}
		if (gaussian) {
			if (twice_right) return combine<2, 0>(out, first, second, n);
			return combine<twice, 0>(out, first, second, n);
		}
		if (medium) {
			if (twice_right) return combine<2, medium_prime>(out, first, second, n);
			return combine<twice, medium_prime>(out, first, second, n);
		}
		if (bound <= 6.2e44) return combine<twice, prime, false>(out, first, second, n);
		if (combine<twice>(out, first, second, n)) return true;
	}
	if constexpr (!compact) {
		undo<twice>(left, n);
		undo<false>(right, n);
	}
	return false;
}
[[gnu::noinline]] inline void blocks(Word *large, const Word *small, Word total, Word m) {
	using namespace ntt_mod_detail::large998;
	unsigned len = m <= 2048 ? 8192 : m <= 8192 ? 32768 : 131072, h = len / 2, step = len - m + 1;
	auto mem = fps_detail::allocate_fps_words(8 * len);
	Word *work = mem.get(), *row = work + len * 2 + len / 8, *carry = row + len;
	fft::Buffer x{work + 4 * len}, y{work + 6 * len};
	auto load_row = [&](const Word *src, unsigned size, fft::Buffer dest) __attribute__((target("avx2,fma"))) {
		std::copy_n(src, size, row);
		std::fill(row + size, row + len, 0);
		center<false>(row, len);
		for (unsigned i = 0; i < h; i += fft::lanes)
			fft::put(dest + 2 * i, {fft::get(row + i), fft::get(row + i + h)});
		for (unsigned i = 0; i < len; i += 8) {
			V a = load(row + i);
			store(row + i, V(_mm256_min_epu32(__m256i(a), __m256i(a + prime))));
		}
	};
	load_row(small, m, y);
	fft::transform_block<false>(y, y, h);
	ShortPlan short_plan(row, len, work);
	std::fill_n(carry, m - 1, 0);
	constexpr double norm_bound = double(mod / 2) * (mod / 2) * 0x1p16 * 1.415;
	static_assert(175 * 0x1p-53 * norm_bound + 1 < prime / 2);
	for (unsigned id = 0; id < total; id += step) {
		const auto cnt = std::min(total - id, step);
		load_row(large + id, cnt, x);
		fft::transform_block<true>(x, y, h);
		short_plan.multiply(row);
		Doubles err = real(0), sc = real(1. / h);
		for (unsigned i = 0; i < h; i += fft::lanes) {
			auto t = fft::get(x + 2 * i);
			recover<false>(row + i, row + i + h, t.r * sc, t.i * sc, err);
		}
		for (unsigned i = 0; i + 1 < m; i++) {
			auto r = row[i] + carry[i];
			row[i] = r >= mod ? r - mod : r;
		}
		std::copy_n(row, cnt, large + id);
		std::copy_n(row + cnt, m - 1, carry);
	}
	std::copy_n(carry, m - 1, large + total);
}

}
#pragma GCC pop_options
namespace convolution_mod_detail::mixed {
struct Product {
	static bool available() {
#if defined(__FAST_MATH__) || __LDBL_MANT_DIG__ < 64 || __DBL_MANT_DIG__ != 53
		return false;
#else
		return __builtin_cpu_supports("fma");
#endif
	}
	static bool enabled(std::size_t n) {
		return n >= (1u << 15) && n <= (1u << 19) && (std::countr_zero(n) & 1) && available();
	}
	static bool blocked(std::size_t n, std::size_t m) {
		return n >= 32768 && m >= 65 && m <= 65536 && n / 4 >= m && (m <= 8192 || n >= 262144) && available() &&
			   _MM_GET_ROUNDING_MODE() == _MM_ROUND_NEAREST;
	}
	static void multiply_blocks(Word *large, const Word *small, std::size_t n, std::size_t m) {
		blocks(large, small, n, m);
	}
	template <bool compact = false>
	static bool multiply(Word *left, Word *right, Word *out, Word *scratch, std::size_t n) {
		if (_MM_GET_ROUNDING_MODE() != _MM_ROUND_NEAREST) return false;
		bool twice = true;
		for (int i = 0; i < 4; ++i) twice &= left[i] > mod / 3 && left[i] < 2 * mod / 3;
		return twice ? run<true, compact>(left, right, out, scratch, n)
					 : run<false, compact>(left, right, out, scratch, n);
	}
};
}
#endif
#endif
