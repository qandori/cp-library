#ifndef CP_FACTORIAL_MOD_BATCH_HPP
#define CP_FACTORIAL_MOD_BATCH_HPP

#include "../components/factorial_mod_batch_table.hpp"
#include "../components/mint_simd.hpp"
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <memory>
#include <span>
#include <vector>

namespace factorial_mod_batch_detail {
using U = std::uint32_t;
using W = std::uint64_t;
inline constexpr U P = 998244353, half = P / 2, halfcnt = half / stride;
inline constexpr bool subdivided = stride == 5088;
static_assert(subdivided || (half % stride == 0 && halfcnt % 64 == 0 && stride % 16 == 0));
inline constexpr U last_index = halfcnt / 64 * 43;
static_assert(sizeof(packed) == 5 * (subdivided ? 36868 : last_index + 1) + 4);

constexpr U power(U x, U e) {
	U r = 1;
	for (; e; e /= 2) {
		if (e & 1) r = W(r) * x % P;
		x = W(x) * x % P;
	}
	return r;
}

inline U table(U i) {
	const char *s = packed + 5 * i;
#if defined(__BMI2__) && defined(__x86_64__)
	W val;
	std::memcpy(&val, s, 8);
	return _pext_u64(val - 0x3030303030ULL, 0x3f3f3f3f3fULL);
#else
	U value = 0;
	for (U j = 0; j < 5; ++j) value |= U(s[j] - 48) << (6 * j);
	return value;
#endif
}

inline constexpr U middle_factorial = 911660635;

namespace subdivision {
inline constexpr U h = 98304, side = 65536;
template <class T> inline constexpr T index(T m) { return (3 * m + 7616) / 15232; }
template <class T> inline constexpr T point(T k) { return (15232 * k + (k >> 16)) / 3; }
constexpr U mul(U a, U b) { return W(a) * b % P; }
struct Powers {
	U low[256]{}, high[129]{};
	constexpr Powers(U base) {
		U step = power(base, 15232);
		low[0] = high[0] = 1;
		for (U i = 1; i < 256; ++i) low[i] = mul(low[i - 1], step);
		step = mul(low[255], step);
		for (U i = 1; i < 129; ++i) high[i] = mul(high[i - 1], step);
	}
	constexpr U operator()(U n) const { return mul(low[n & 255], high[n >> 8]); }
};
inline constexpr Powers powers2(2), powers3(3);
struct Fraction {
	U a, b;
};
inline Fraction twice(U k, Fraction x, Fraction y) {
	constexpr U init[] = {middle_factorial, mul(middle_factorial, power(2, 5077)),
	                      mul(middle_factorial, power(2, 10154)), mul(middle_factorial, power(2, 10155))};
	U i = k % 3;
	U c = mul(init[i == 2 && k >= side ? 3 : i], powers2(k / 3));
	if ((point(k) + 1) & 2) c = P - c;
	return {mul(mul(x.a, y.b), c), mul(x.b, y.a)};
}
inline Fraction triple(U i, Fraction x, Fraction y, Fraction z) {
	U c = powers3(i);
	if (!(point(side - i) & 1)) c = P - c;
	return {mul(mul(x.a, y.a), mul(z.b, c)), mul(mul(x.b, y.b), z.a)};
}
constexpr bool stored(U k) { return k % 2 && (k % 3 || ((k + 1) & 15) <= 2); }
inline Fraction seed(U i) { return {table(i), (W(1) << 32) % P}; }
template <class T> inline T nearest(T m, bool sparse) {
	T k = index(m);
	if (sparse) k = (((k & 31u) == 0u) & ((k & 32767u) != 0u)) ? 2 * (3 * m / 30464) + 1 : k;
	return k;
}
inline Fraction sample(U k) {
	static constexpr auto rank = [] {
		std::array<U, 48> r{};
		for (U i = 1; i < 48; ++i) r[i] = r[i - 1] + stored(i - 1);
		return r;
	}();
	if (k % 32768 == 0) return seed(36864 + k / 32768);
	if (k % 2 == 0) return twice(k, sample(k / 2), sample(h - k / 2));
	if (stored(k)) return seed(18 * (k / 48) + rank[k % 48]);
	U i = k / 3;
	return triple(i, sample(i), sample(side + i), sample(side - i));
}
struct Grid {
	alignas(64) Fraction data[h + 1];
	Grid() {
		U pos = 0;
		for (U k = 1; k < h; k += 2)
			if (stored(k)) data[k] = seed(pos++);
		for (U k = 0; k <= h; k += 32768) data[k] = seed(pos++);
		for (U d : {1u, 15u, 3u, 13u, 7u, 9u})
			for (U i = d; i < 32768; i += 16) data[3 * i] = triple(i, data[i], data[side + i], data[side - i]);
		for (U t = 2; t < 32768; t *= 2)
			for (U k = t; k < h; k += 2 * t) data[k] = twice(k, data[k / 2], data[h - k / 2]);
	}
};
inline const Grid &grid() {
	static const Grid g;
	return g;
}
}

inline constexpr auto scale = [] {
	struct Powers {
		U lo[512], hi[halfcnt / 512 + 1];
	};
	Powers p{};
	for (U i = 0; i < 512; i++) p.lo[i] = power(2, i * stride + 64);
	for (U i = 0; i <= halfcnt / 512; ++i) p.hi[i] = W(power(2, i * 512 * stride)) * middle_factorial % P;
	return p;
}();

inline U factor(U i, U f) {
	constexpr U inverse_r2 = power(2, P - 1 - 64);
	U coeff = W(scale.lo[f & 511]) * scale.hi[f >> 9] % P;
	return W(table(i)) * coeff % P * inverse_r2 % P;
}

template <class T> inline auto omitted(T x) { return (x & -x & (2u | 8u | 32u)) != 0u; }
template <class T> inline T packed_index(T x) { return x - ((x + 1) >> 2) - ((x + 7) >> 4) - ((x + 31) >> 6); }

inline U scalar(U n) {
	if (n >= P) return 0;
	U m = std::min(n, P - 1 - n), marker, a, b;
	if constexpr (subdivided) {
		U k = subdivision::nearest(m, true);
		marker = subdivision::point(k);
		auto v = subdivision::sample(k);
		a = v.a;
		b = v.b;
	} else {
		U k = (m + stride / 2) / stride;
		bool missing = omitted(k);
		U i = packed_index(missing ? k / 2 : k);
		a = missing ? factor(i, k) : table(i);
		b = table(missing ? last_index - i : 0);
		marker = k * stride;
	}
	U &product = m < marker ? b : a;
	for (U x = std::min(m, marker) + 1; x <= std::max(m, marker); ++x) product = W(product) * x % P;
	if (n > half) {
		std::swap(a, b);
		if (n % 2 == 0) a = P - a;
	}
	return W(a) * power(b, P - 2) % P;
}

#if CP_GNU_X86 && defined(__AVX2__)
using Ops = mint_detail::SimdOps;
using V = Ops::I8;
inline constexpr U cap = 32, span = (subdivided ? 2 : 1) * stride, blocks = span / 32 + 1;
constexpr U mont(U x) { return (W(x) << 32) % P; }
constexpr U sub(U a, U b) { return a >= b ? a - b : a + (P - b); }
inline constexpr auto coeffs = [] {
	struct Coeff {
		U row[7][5]{};
		U tail[span / 16]{};
	};
	Coeff out{};
	U c[9][5]{}, leading[9]{};
	for (U j = 0; j < 9; ++j) {
		c[j][0] = 1;
		for (U k = 0; k < 4; k++) {
			U y = (4 * j + k) * (4 * j + k + 1);
			for (int i = k + 1; i >= 0; --i) c[j][i] = sub(i ? c[j][i - 1] : 0, W(c[j][i]) * y % P);
		}
	}
	for (U j = 0; j < 9; j++) {
		leading[j] = mont(c[0][0]);
		if (j < 7)
			for (int k = 0; k < 5; k++) out.row[j][k] = mont(c[0][k]);
		for (U i = 0; i + j < 8; i++)
			for (int k = 0; k < 5; k++) c[i][k] = sub(c[i + 1][k], c[i][k]);
	}
	for (auto &e : out.tail) {
		e = leading[6];
		leading[6] = (leading[6] + leading[7]) % P;
		leading[7] = (leading[7] + leading[8]) % P;
	}
	return out;
}();
using UV = U __attribute__((vector_size(32)));
using IV = int __attribute__((vector_size(32)));

struct Batch {
	alignas(32) U x[cap], other[cap], base[cap], starts[cap], idx[cap];
};

inline V broadcast(U x) { return _mm256_set1_epi32(x); }
inline V mul(V a, V b) { return Ops::mul8(a, b); }
inline V add(V a, V b) { return Ops::add8(a, b); }
inline V product_blocks(const Batch &a, U pos, U n) {
	V x = _mm256_and_si256(Ops::load8(a.x + pos), broadcast((1u << 30) - 1)), f[6];
	auto plus = [](V v, U c) { return add(v, broadcast(c)); };
	const auto &c = coeffs.row;
	V top = mul(broadcast(c[6][1]), x);
	top = _mm256_min_epu32(top, _mm256_sub_epi32(top, broadcast(P)));
	V first = mul(x, _mm256_add_epi32(x, broadcast(c[0][3])));
	first = mul(x, plus(first, c[0][2]));
	f[0] = mul(x, plus(first, c[0][1]));
	V second = mul(x, broadcast(c[1][3]));
	second = mul(x, plus(second, c[1][2]));
	second = mul(x, plus(second, c[1][1]));
	f[1] = plus(second, c[1][0]);
	V jump = mul(x, broadcast(c[4][2]));
	jump = mul(x, plus(jump, sub(c[2][1], c[1][1])));
	f[2] = plus(add(second, jump), c[2][0]);
	V twice = _mm256_add_epi32(top, top);
	V triple = add(twice, top);
	f[3] = plus(add(add(jump, jump), top), c[3][0]);
	f[4] = plus(add(jump, triple), c[4][0]);
	f[5] = plus(triple, c[5][0]);
	V ms = Ops::load8(a.starts + pos);
	V pl[2]{_mm256_and_si256(ms, broadcast((1u << 30) - 1)), broadcast(mont(1))},
	    ph[2]{_mm256_srli_epi64(pl[0], 32), pl[1]};
	auto red = [](V x) {
		return _mm256_srli_epi64(
		    _mm256_add_epi64(x, _mm256_mul_epu32(_mm256_mul_epu32(x, broadcast(P - 2)), broadcast(P))), 32);
	};
	for (U i = 0; i < 2 * n; i += 2) {
#pragma GCC unroll 2
		for (int j = 0; j < 2; j++) {
			pl[j] = red(_mm256_mul_epu32(pl[j], f[0]));
			ph[j] = red(_mm256_mul_epu32(ph[j], _mm256_srli_epi64(f[0], 32)));
#pragma GCC unroll 5
			for (int k = 0; k < 5; k++) f[k] = add(f[k], f[k + 1]);
			f[5] = add(f[5], _mm256_add_epi32(top, broadcast(coeffs.tail[i + j])));
		}
	}
	V prod[2];
	for (int j = 0; j < 2; j++) prod[j] = _mm256_blend_epi32(pl[j], _mm256_slli_epi64(ph[j], 32), 0xaa);
	prod[0] = mul(prod[0], (V)_mm256_blendv_ps((__m256)broadcast(mont(1)), (__m256)f[0], (__m256)ms));
	return mul(prod[0], prod[1]);
}
inline constexpr U R4 = mont(mont(mont(mont(1))));
[[gnu::noinline]] inline void compute(const Batch &a, U size, U n, U *ans, U *den) {
	for (U i = 0; i < size; i += 8) {
		V v = product_blocks(a, i, n);
		UV y = (UV)Ops::load8(a.base + i);
		UV x = (UV)Ops::load8(a.x + i);
		V b = Ops::load8(a.other + i);
		auto blend = [](V a, V b, V mask) { return (V)_mm256_blendv_ps((__m256)a, (__m256)b, (__m256)mask); };
		V other = blend(b, (V)y, (V)x);
		V val = mul(v, blend((V)y, b, (V)x));
		V flip = _mm256_xor_si256((V)x, _mm256_slli_epi32((V)x, 1));
		U tops[8], bots[8];
		Ops::store8(tops, blend(val, other, flip));
		Ops::store8(bots, blend(other, val, flip));
		for (U j = i; j < i + 8; j++) {
			ans[a.idx[j]] = tops[j - i];
			den[a.idx[j]] = bots[j - i];
		}
	}
}
inline void finish(U *ans, U *den, U len) {
	V d = broadcast(mont(1));
	for (U i = 0; i < len; i += 8) {
		V v = Ops::load8(den + i);
		Ops::store8(ans + i, mul(d, Ops::load8(ans + i)));
		d = mul(d, v);
	}
	V z = d, w = broadcast(mont(1));
	for (U i = P - 2; i; i >>= 1) {
		if (i & 1) w = mul(w, z);
		z = mul(z, z);
	}
	for (U i = len; i;) {
		i -= 8;
		V v = Ops::load8(den + i);
		V r = mul(w, Ops::load8(ans + i));
		r = mul(r, broadcast(1));
		r = _mm256_min_epu32(r, _mm256_sub_epi32(r, broadcast(P)));
		Ops::store8(ans + i, r);
		w = mul(w, v);
	}
}
inline void solve(std::span<const U> nums, U *ans) {
	const bool sparse = subdivided && nums.size() < 8192;
	const auto *grid = subdivided && !sparse ? &subdivision::grid() : nullptr;
	U size[blocks]{};
	std::array<Batch, blocks> buckets{};
	U len = U(nums.size() + 7) & ~7u;
	auto den = std::make_unique_for_overwrite<U[]>(len + 1);
	for (U i = nums.size(); i < len; ++i) den[i] = mont(1);
	constexpr U ahead = subdivided ? 64 : 32;
	for (U i = 0; i < nums.size(); i += 8) {
		if (i + ahead + 8 <= nums.size()) {
			UV u = (UV)Ops::load8(nums.data() + i + ahead);
			u = u < P ? u : 0u;
			UV b = u > half ? P - 1 - u : u;
			if constexpr (subdivided) {
				if (!sparse) {
					UV z = subdivision::index(b);
					for (U j = 0; j < 8; j++) {
						__builtin_prefetch(grid->data + z[j]);
					}
				}
			} else {
				UV z = (b + stride / 2) / stride;
				IV miss = omitted(z);
				UV u1 = ((miss ? (z >> 1) : z) * 43) >> 6;
				UV u2 = miss ? last_index - u1 : 0u;
				for (U j = 0; j < 8; j++) {
					__builtin_prefetch(&packed[u1[j] * 5]);
					__builtin_prefetch(&packed[u2[j] * 5]);
				}
			}
		}
		alignas(32) U xs[8], rem[8], bs[8], tmp[8]{};
		U valid = std::min<U>(8, nums.size() - i);
		const U *p = nums.data() + i;
		if (valid < 8) {
			std::copy_n(p, valid, tmp);
			p = tmp;
		}
		UV raw = (UV)Ops::load8(p);
		UV n = raw < P ? raw : 0u;
		UV m = n > half ? P - 1 - n : n;
		UV k, marker;
		if constexpr (subdivided) {
			k = subdivision::nearest(m, sparse);
			marker = subdivision::point(k);
		} else {
			k = (m + stride / 2) / stride;
			marker = k * stride;
		}
		IV rev = m < marker;
		UV d = (UV)_mm256_abs_epi32((V)(m - marker));
		UV r = d & 7;
		UV y = rev ? marker : m;
		UV e = y - (d & ~7u);
		UV mid = e - (r >> 1);
		UV b = (UV)mul(mul((V)e, broadcast(mont(mont(1)))), (V)(e + 1 - r));
		UV c = y - (d >> 3) * 4;
		UV x = (UV)mul(mul((V)c, (V)(c + 1)), broadcast(mont(mont(mont(1)))));
		x = (UV)_mm256_min_epu32((V)x, (V)(x - P));
		x |= (rev ? (1u << 31) : 0u) | (n > half ? (1u << 30) : 0u);
		UV a = (r & 1u) ? mid : 1u, h = r >= 2 ? b : 1u, f = r >= 4 ? b + r - 2 : 1u,
		   g = r >= 6 ? b + 2 * (r - 3) : 1u;
		V product = mul(mul((V)a, (V)h), mul((V)f, (V)g));
		product = mul(product, broadcast(mont(R4)));
		UV sign = (UV)((n > half) & (n % 2 == 0));
		UV res = (UV)_mm256_min_epu32(product, _mm256_sub_epi32(product, broadcast(P)));
		res = sign ? P - res : res;
		res = raw < P ? res : 0u;
		IV miss;
		UV i1, i2;
		if constexpr (!subdivided) {
			miss = omitted(k);
			i1 = packed_index(miss ? (k >> 1) : k);
			i2 = miss ? last_index - i1 : 0u;
		}
		alignas(32) U side[8], bases[8];
		if constexpr (subdivided) {
			for (U j = 0; j < 8; ++j) {
				auto v = sparse ? subdivision::sample(k[j]) : grid->data[k[j]];
				bases[j] = v.a;
				side[j] = v.b;
			}
		} else {
			Ops::store8(side, (V)i2);
			V lo = _mm256_i32gather_epi32((const int *)scale.lo, (V)(k & 511), 4);
			V hi = _mm256_i32gather_epi32((const int *)scale.hi, (V)(k >> 9), 4);
			for (U j = 0; j < 8; ++j) bases[j] = table(i1[j]);
			V base = Ops::load8(bases);
			Ops::store8(bases, _mm256_blendv_epi8(base, mul(mul(lo, hi), base), (V)miss));
		}
		Ops::store8(xs, (V)x);
		Ops::store8(rem, (V)(res | (d << 28 & 0x80000000u)));
		Ops::store8(bs, (V)(d >> 4));
		auto emit = [&](U j) {
			U s = bs[j];
			U pos = size[s]++;
			auto &z = buckets[s];
			z.starts[pos] = rem[j];
			z.base[pos] = bases[j];
			z.other[pos] = subdivided ? side[j] : table(side[j]);
			z.idx[pos] = i + j;
			z.x[pos] = xs[j];
			if (pos == cap - 1) {
				compute(z, cap, s, ans, den.get());
				size[s] = 0;
			}
		};
		if (valid == 8) {
#pragma GCC unroll 8
			for (U j = 0; j < 8; ++j) emit(j);
		} else
			for (U j = 0; j < valid; ++j) emit(j);
	}
	for (U i = 0; i < blocks; ++i)
		if (size[i]) {
			for (U j = size[i]; j % 8; ++j) buckets[i].idx[j] = len;
			compute(buckets[i], size[i], i, ans, den.get());
		}
	finish(ans, den.get(), len);
}
#endif
}

inline std::vector<std::uint32_t> factorial_mod_batch(std::vector<std::uint32_t> values) {
	namespace detail = factorial_mod_batch_detail;
#if CP_GNU_X86 && defined(__AVX2__)
	constexpr std::size_t block = 1 << 17;
	auto n = values.size();
	values.resize(n + 8);
	for (std::size_t i = 0; i < n; i += block) {
		auto *p = values.data() + i;
		auto size = std::min(block, n - i);
		auto next = p[size];
		detail::solve({p, size}, p);
		p[size] = next;
	}
	values.resize(n);
#else
	for (auto &n : values) n = detail::scalar(n);
#endif
	return values;
}

#endif
