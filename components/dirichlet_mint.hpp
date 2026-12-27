#ifndef DIRICHLET_MINT_HPP
#define DIRICHLET_MINT_HPP

#include "../math/mint.hpp"
#include "fps_output.hpp"
#include "floor_quotients.hpp"
#include <algorithm>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

#if defined(__AVX2__) && defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
#include <immintrin.h>
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC push_options
#pragma GCC optimize("O3")
#endif

namespace dirichlet_detail {
class Products {
	using U = std::uint32_t;
	using W = std::uint64_t;
	using V = __m256i;
	using Table = std::vector<mint>;
	static constexpr U mod = mint::mod();
	static constexpr W square = W(mod) * mod;
	static constexpr W multiple = (W(2) * mod) << 32;
	static_assert(8 * square < multiple && multiple < W(1) << 63);
	struct alignas(16) Entry { W prefix, change; };
	static_assert(sizeof(Entry) == 16);
	struct Row { W value; int begin, end; };

	static U norm(mint a) { return std::min(a.v, a.v - mod); }
	static W pair(U f, U g) { return W(f) + (W(g) << 32); }
	static W diagonal(W x) { return U(x) * (x >> 32); }
	static W dot(W x, W y) { return U(x) * (y >> 32) + U(y) * (x >> 32); }
	static U difference(U x, U y) { return std::min(x - y, x + mod - y); }
	static W fold(W x) { return std::min(x, x - multiple); }
	static mint convert(W x) {
		U y = mint::reduce(x);
		return mint::word(std::min(y, y - 2 * mod));
	}
	static int root(W n) {
		int x = int(std::sqrt(double(n)));
		return x + (W(x + 1) * (x + 1) <= n) - (W(x) * x > n);
	}
	static W quotient(W x, W r) {
#if defined(__BMI2__)
		W q;
		asm("mulx {%2, %0, %0|%0, %0, %2}" : "=r"(q) : "d"(x), "rm"(r));
		return q;
#else
		return W((__uint128_t(x) * r) >> 64);
#endif
	}
	static V fold(V a) {
		return _mm256_min_epu32(a, _mm256_sub_epi32(a, _mm256_set1_epi64x(multiple)));
	}
	static W horizontal(V z) {
		auto x = _mm_add_epi64(_mm256_castsi256_si128(z), _mm256_extracti128_si256(z, 1));
		auto t = _mm_min_epu32(x, _mm_sub_epi32(x, _mm_set1_epi64x(multiple)));
		return fold(W(_mm_cvtsi128_si64(_mm_add_epi64(t, _mm_shuffle_epi32(t, 78)))));
	}
	static V gather(const Entry *x, const Entry *y) {
		auto read = [](const Entry *p) { return _mm_load_si128(reinterpret_cast<const __m128i *>(p)); };
		return _mm256_inserti128_si256(_mm256_castsi128_si256(read(x)), read(y), 1);
	}
	static void place(Entry *x, Entry *y, V v) {
		_mm_store_si128(reinterpret_cast<__m128i *>(x), _mm256_castsi256_si128(v));
		_mm_store_si128(reinterpret_cast<__m128i *>(y), _mm256_extracti128_si256(v, 1));
	}
	static V cross(V x, V y, V u, V v) {
		return _mm256_add_epi64(_mm256_mul_epu32(x, u), _mm256_mul_epu32(y, v));
	}
	template<bool small, bool reduce>
	[[gnu::always_inline]] static inline void accumulate(int a, int l, int r, W num, const W *__restrict w,
		const W *__restrict inverse, W *__restrict mid, std::uintptr_t origin) {
		W x = w[a];
		auto offset = [&](int i) __attribute__((always_inline)) {
			U index = small ? U(quotient(num, inverse[i])) : U(a * i);
			return index * U(sizeof(Entry));
		};
		auto ptr = [&](W j) { return reinterpret_cast<Entry *>(origin + j); };
		auto scalar = [&](int i) {
			auto &c = *ptr(offset(i));
			W t = std::rotl(c.prefix, 32);
			c.change = fold(c.change + dot(x, w[i]));
			mid[i] = fold(mid[i] + dot(x, t));
			return dot(w[i], t);
		};
		auto f = _mm256_set1_epi64x(x), g = _mm256_set1_epi64x(std::rotl(x, 32));
		V sum = _mm256_setzero_si256();
		struct Slots { W a, b, c, d; };
		auto locate = [&](int i) __attribute__((always_inline)) {
			return Slots{offset(i), offset(i + 1), offset(i + 2), offset(i + 3)};
		};
		auto batch = [&]<bool finish>(int i, Slots here) __attribute__((always_inline)) {
			Entry *p0 = ptr(here.a), *p1 = ptr(here.b), *p2 = ptr(here.c), *p3 = ptr(here.d);
			V v = gather(p0, p2), u = gather(p1, p3);
			V p = _mm256_unpacklo_epi64(v, u), q = _mm256_shuffle_epi32(p, 0xf5);
			V d = _mm256_unpackhi_epi64(v, u);
			V y = _mm256_loadu_si256(reinterpret_cast<const V *>(w + i));
			V z = _mm256_shuffle_epi32(y, 0xf5);
			V m = _mm256_loadu_si256(reinterpret_cast<const V *>(mid + i));
			d = fold(_mm256_add_epi64(d, cross(y, z, g, f)));
			m = _mm256_add_epi64(m, cross(p, q, f, g));
			if constexpr (reduce) m = fold(m);
			place(p0, p2, _mm256_unpacklo_epi64(p, d));
			place(p1, p3, _mm256_unpackhi_epi64(p, d));
			_mm256_storeu_si256(reinterpret_cast<V *>(mid + i), m);
			sum = _mm256_add_epi64(sum, cross(y, z, p, q));
			asm("" : "+x"(sum));
			if constexpr (finish) sum = fold(sum);
		};
#if CP_GCC_LINUX64 && defined(__BMI2__)
		if constexpr (small) {
			if (l + 3 <= r) {
				auto cur = locate(l);
				const W *ip = inverse + l, *wp = w + l;
				W *mp = mid + l;
				int turns = (r - l + 1) >> 2;
				Slots next;
				asm(R"(
	{|.att_syntax noprefix}
	.macro dirprod%= x, a0, a1, a2, a3, b0, b1, b2, b3, c0, c1, c2, c3
	vmovdqu \x(%[v]), %%ymm0
	vmovdqa (%[origin],\a0), %%xmm2
	mulx \x+32(%[iv]), \b0, \b0
	vmovdqa (%[origin],\a1), %%xmm3
	vinserti128 $1, (%[origin],\a2), %%ymm2, %%ymm2
	vpsrlq $32, %%ymm0, %%ymm1
	vinserti128 $1, (%[origin],\a3), %%ymm3, %%ymm3
	vpmuludq %[g], %%ymm0, %%ymm4
	mulx \x+40(%[iv]), \b1, \b1
	vpmuludq %[f], %%ymm1, %%ymm5
	vpunpcklqdq %%ymm3, %%ymm2, %%ymm6
	vpunpckhqdq %%ymm3, %%ymm2, %%ymm2
	mulx \x+48(%[iv]), \b2, \b2
	vpaddd %[sub], %%ymm2, %%ymm10
	vpsrlq $32, %%ymm6, %%ymm7
	vpaddq %%ymm5, %%ymm4, %%ymm4
	vpmuludq %[f], %%ymm6, %%ymm8
	mulx \x+56(%[iv]), \b3, \b3
	vpminud %%ymm10, %%ymm2, %%ymm2
	vpmuludq %%ymm6, %%ymm0, %%ymm0
	vpmuludq %[g], %%ymm7, %%ymm9
	shll $4, \c0
	vpaddq %%ymm4, %%ymm2, %%ymm2
	vmovq %%xmm2, 8(%[origin],\a0)
	vpextrq $1, %%xmm2, 8(%[origin],\a1)
	vextracti128 $1, %%ymm2, %%xmm5
	vmovq %%xmm5, 8(%[origin],\a2)
	vpextrq $1, %%xmm5, 8(%[origin],\a3)
	vpmuludq %%ymm7, %%ymm1, %%ymm1
	vpaddq \x(%[mid]), %%ymm8, %%ymm8
	shll $4, \c1
	vpaddq %%ymm0, %%ymm1, %%ymm1
	shll $4, \c2
	vpaddq %%ymm9, %%ymm8, %%ymm8
	shll $4, \c3
	vpaddq %%ymm1, %[sum], %[sum]
	.if %c[fold]
	vpaddd %[sub], %%ymm8, %%ymm9
	vpminud %%ymm9, %%ymm8, %%ymm8
	.endif
	vmovdqu %%ymm8, \x(%[mid])
	.endm
	subl $4, %k[end]
	jb 2f
	.p2align 6
1:
	dirprod%= 0, %[p0], %[p1], %[p2], %[p3], %[q0], %[q1], %[q2], %[q3], %k[q0], %k[q1], %k[q2], %k[q3]
	dirprod%= 32, %[q0], %[q1], %[q2], %[q3], %[p0], %[p1], %[p2], %[p3], %k[p0], %k[p1], %k[p2], %k[p3]
	dirprod%= 64, %[p0], %[p1], %[p2], %[p3], %[q0], %[q1], %[q2], %[q3], %k[q0], %k[q1], %k[q2], %k[q3]
	dirprod%= 96, %[q0], %[q1], %[q2], %[q3], %[p0], %[p1], %[p2], %[p3], %k[p0], %k[p1], %k[p2], %k[p3]
	vpaddd %[sub], %[sum], %%ymm9
	vpminud %%ymm9, %[sum], %[sum]
	addq $128, %[iv]
	addq $128, %[v]
	addq $128, %[mid]
	subl $4, %k[end]
	jae 1b
2:
	addl $4, %k[end]
	jz 3f
	dirprod%= 0, %[p0], %[p1], %[p2], %[p3], %[q0], %[q1], %[q2], %[q3], %k[q0], %k[q1], %k[q2], %k[q3]
	cmpl $1, %k[end]
	je 4f
	dirprod%= 32, %[q0], %[q1], %[q2], %[q3], %[p0], %[p1], %[p2], %[p3], %k[p0], %k[p1], %k[p2], %k[p3]
	cmpl $2, %k[end]
	je 4f
	dirprod%= 64, %[p0], %[p1], %[p2], %[p3], %[q0], %[q1], %[q2], %[q3], %k[q0], %k[q1], %k[q2], %k[q3]
4:
	vpaddd %[sub], %[sum], %%ymm9
	vpminud %%ymm9, %[sum], %[sum]
3:
	.purgem dirprod%=
	{|.intel_syntax noprefix}
)"
					: [end] "+&r"(turns), [q0] "=&r"(next.a), [q1] "=&r"(next.b), [q2] "=&r"(next.c), [q3] "=&r"(next.d),
					  [p0] "+&r"(cur.a), [p1] "+&r"(cur.b), [p2] "+&r"(cur.c), [p3] "+&r"(cur.d),
					  [iv] "+&r"(ip), [v] "+&r"(wp), [mid] "+&r"(mp), [sum] "+&x"(sum)
					: "d"(num), [origin] "r"(origin),
					  [f] "x"(f), [g] "x"(g), [sub] "x"(_mm256_set1_epi64x(-W(multiple))),
					  [fold] "i"(int(reduce))
					: "cc", "memory", "ymm0", "ymm1", "ymm2", "ymm3", "ymm4", "ymm5", "ymm6", "ymm7", "ymm8", "ymm9", "ymm10");
				l += (r - l + 1) & ~3;
			}
		} else
#endif
		{
			for (; l + 15 <= r; l += 16) {
				batch.template operator()<false>(l, locate(l));
				batch.template operator()<false>(l + 4, locate(l + 4));
				batch.template operator()<false>(l + 8, locate(l + 8));
				batch.template operator()<true>(l + 12, locate(l + 12));
			}
		}
		for (; l + 3 <= r; l += 4) batch.template operator()<true>(l, locate(l));
		W extra = 0;
#pragma GCC unroll 3
		for (; l <= r; ++l) extra += scalar(l);
		mid[a] = fold(fold(mid[a]) + fold(horizontal(sum) + extra));
	}

	static void dense(int m, W *w, W *sums, Table &g, mint unit) {
		constexpr int block = 16384;
		w[1] = pair(U(w[1]), norm(unit));
		g[0] = unit;
		for (int l = 2; l <= m;) {
			int r = std::min({m + 1, l + l, l + block});
			std::fill_n(sums, r - l, W(0));
			for (int a = 2; a * a < r; ++a) {
				int b = std::max(a, (l + a - 1) / a);
				if (b == a) {
					auto &v = sums[a * a - l];
					v = fold(v + diagonal(w[a]));
					++b;
				}
				int i = a * b;
				if (i + 3 * a < r) {
					V f = _mm256_set1_epi64x(std::rotl(w[a], 32));
					V u = _mm256_set1_epi64x(w[a]);
					for (; i + 3 * a < r; i += 4 * a, b += 4) {
						W *p = sums + (i - l);
						V v = _mm256_loadu_si256(reinterpret_cast<const V *>(w + b));
						V x = _mm256_setr_epi64x(p[0], p[a], p[2 * a], p[3 * a]);
						V y = cross(v, _mm256_srli_epi64(v, 32), f, u);
						V d = fold(_mm256_add_epi64(x, y));
						p[0] = _mm256_extract_epi64(d, 0);
						p[a] = _mm256_extract_epi64(d, 1);
						p[2 * a] = _mm256_extract_epi64(d, 2);
						p[3 * a] = _mm256_extract_epi64(d, 3);
					}
				}
				for (; i < r; i += a, ++b) {
					auto &v = sums[i - l];
					v = fold(v + dot(w[a], w[b]));
				}
			}
			for (int i = l; i < r; ++i) {
				mint x = -unit * convert(sums[i - l] + U(w[i]) * W(norm(unit)));
				w[i] = pair(U(w[i]), norm(x));
				g[i - 1] = g[i - 2] + x;
			}
			l = r;
		}
	}

	static void propagate(int lo, int hi, const W *__restrict w, const W *__restrict prefix, W *__restrict mid) {
		int b = std::max(2, lo);
		V sum = _mm256_setzero_si256();
		auto batch = [&](int b) __attribute__((always_inline)) {
			V p = _mm256_loadu_si256(reinterpret_cast<const V *>(prefix + (b - lo)));
			V v = _mm256_loadu_si256(reinterpret_cast<const V *>(w + b));
			V x = _mm256_srli_epi64(v, 32), y = _mm256_srli_epi64(p, 32);
			sum = _mm256_add_epi64(sum, cross(v, x, p, y));
		};
		for (; b + 15 <= hi;) {
#pragma GCC unroll 4
			for (int k = 0; k < 4; ++k, b += 4) batch(b);
			sum = fold(sum);
		}
		for (; b + 3 <= hi; b += 4) {
			batch(b);
			sum = fold(sum);
		}
		W acc = horizontal(sum);
		for (; b <= hi; ++b) acc = fold(acc + dot(w[b], std::rotl(prefix[b - lo], 32)));
		mid[1] = fold(mid[1] + acc);
		for (int a = 2; a * a <= hi; ++a) {
			W z = w[a];
			int b = std::max(a, (lo + a - 1) / a);
			W acc = 0;
			int j = a * b - lo;
			if (b == a) {
				acc = dot(z, std::rotl(prefix[j], 32));
				j += a;
				++b;
			}
			int end = hi - lo;
			V f = _mm256_set1_epi64x(z), g = _mm256_set1_epi64x(std::rotl(z, 32));
			V sum = _mm256_setzero_si256();
			auto stride = [&](int j, int b) __attribute__((always_inline)) {
				auto p = prefix + j;
				V x = _mm256_setr_epi64x(p[0], p[a], p[2 * a], p[3 * a]);
				V y = _mm256_srli_epi64(x, 32);
				V v = _mm256_loadu_si256(reinterpret_cast<const V *>(w + b));
				V u = _mm256_srli_epi64(v, 32);
				V d = _mm256_loadu_si256(reinterpret_cast<const V *>(mid + b));
				sum = _mm256_add_epi64(sum, cross(x, y, v, u));
				d = fold(_mm256_add_epi64(d, cross(x, y, f, g)));
				_mm256_storeu_si256(reinterpret_cast<V *>(mid + b), d);
			};
			for (; j + 15 * a <= end;) {
#pragma GCC unroll 4
				for (int k = 0; k < 4; ++k, j += 4 * a, b += 4) stride(j, b);
				sum = fold(sum);
			}
			for (; j + 3 * a <= end; j += 4 * a, b += 4) {
				stride(j, b);
				sum = fold(sum);
			}
			acc = fold(acc + horizontal(sum));
			for (; j <= end; j += a, ++b) {
				W p = std::rotl(prefix[j], 32);
				acc = fold(acc + dot(p, w[b]));
				mid[b] = fold(mid[b] + dot(p, z));
			}
			mid[a] = fold(mid[a] + acc);
		}
	}

public:
	template<bool invert>
	static Table run(FloorQuotientRange points, const Table &f, const Table &other) {
		W n = points.max_n();
		int m = points.root(), large = points.large_size(), count = m + large;
		int h = 1;
		while (W(h + 1) * (h + 1) * (h + 1) <= n) ++h;
		std::size_t stride = (m + 24) & ~std::size_t(7);
		auto space = std::make_unique_for_overwrite<W[]>(stride * 3 + 8);
#if CP_GCC_LINUX64 && defined(MADV_HUGEPAGE)
		auto page = reinterpret_cast<std::uintptr_t>(space.get());
		auto start = (page + 4095) & ~std::uintptr_t(4095);
		auto end = (page + stride * 3 * sizeof(W)) & ~std::uintptr_t(4095);
		if (end > start + 2097152) static_cast<void>(madvise(reinterpret_cast<void *>(start), end - start, MADV_HUGEPAGE));
#endif
		auto pad = -reinterpret_cast<std::uintptr_t>(space.get()) % 64 / sizeof(W);
		W *w = space.get() + pad, *inv = w + stride, *mid = inv + stride;
		if constexpr (invert) std::fill_n(mid, m + 1, W(0));
		else mid[1] = mid[m] = 0;
		auto rows = std::make_unique_for_overwrite<Row[]>(h + 1);
		auto storage = std::make_unique_for_overwrite<Entry[]>(std::min(m, 16384) + 1);
		Table result;
#if CP_GCC_LINUX64
		fps_detail::prepare_fps_output(result, count);
#endif
		result.resize(count);
		const Table &g = invert ? result : other;
		mint unit{};
		if constexpr (invert) unit = mint(1) / f[0];
		auto prefix = [&](int i) { return i ? pair(norm(f[i - 1]), norm(g[i - 1])) : W(0); };
		w[1] = prefix(1);
		for (int i = 2; i <= m; ++i) {
			U x = difference(norm(f[i - 1]), norm(f[i - 2]));
			if constexpr (invert) w[i] = x;
			else w[i] = pair(x, difference(norm(g[i - 1]), norm(g[i - 2])));
		}
		for (int a = 1; a <= h; ++a) {
			W value = n / a;
			rows[a] = {value, invert ? std::max(a, 1 + large / a) : a, root(value)};
		}
		auto process = [&]<bool small>(int lo, int hi) {
			std::uintptr_t origin = reinterpret_cast<std::uintptr_t>(storage.get()) - lo * sizeof(Entry);
			int j = lo;
			W unit_pair = w[1];
			auto one = _mm256_set1_epi64x(unit_pair), rev = _mm256_set1_epi64x(std::rotl(unit_pair, 32));
			V sum = _mm256_setzero_si256();
			for (; j + 7 <= hi; j += 8) {
				int offset = small ? j - 1 : count - j - 7;
				auto load = [&](const Table &table) {
					V t = _mm256_loadu_si256(reinterpret_cast<const V *>(table.data() + offset));
					return _mm256_min_epu32(t, _mm256_sub_epi32(t, _mm256_set1_epi32(mod)));
				};
				V a = load(g), b = load(f);
				V low = _mm256_unpacklo_epi32(a, b), high = _mm256_unpackhi_epi32(a, b);
				auto put = [&](int idx, V v) {
					auto p = reinterpret_cast<V *>(storage.get() + (j - lo) + idx);
					V delta = _mm256_setzero_si256();
					if constexpr (!small) {
						V y = _mm256_loadu_si256(reinterpret_cast<const V *>(w + j + idx));
						V z = _mm256_shuffle_epi32(y, 0xf5), q = _mm256_shuffle_epi32(v, 0xf5);
						delta = cross(y, z, rev, one);
						_mm256_storeu_si256(reinterpret_cast<V *>(mid + j + idx), cross(v, q, one, rev));
						sum = fold(_mm256_add_epi64(sum, cross(y, z, v, q)));
					}
					v = _mm256_permute4x64_epi64(v, 216);
					delta = _mm256_permute4x64_epi64(delta, 216);
					_mm256_storeu_si256(p, _mm256_unpacklo_epi64(v, delta));
					_mm256_storeu_si256(p + 1, _mm256_unpackhi_epi64(v, delta));
				};
				if constexpr (small) {
					put(0, _mm256_permute2x128_si256(low, high, 32));
					put(4, _mm256_permute2x128_si256(low, high, 49));
				} else {
					put(0, _mm256_permute4x64_epi64(_mm256_permute2x128_si256(low, high, 49), 27));
					put(4, _mm256_permute4x64_epi64(_mm256_permute2x128_si256(low, high, 32), 27));
				}
			}
			if constexpr (small) {
				for (; j <= hi; ++j) storage[j - lo] = {std::rotl(prefix(j), 32), 0};
			} else {
				W acc = horizontal(sum);
				for (; j <= hi; ++j) {
					W u = prefix(count - j + 1);
					storage[j - lo] = {std::rotl(u, 32), dot(unit_pair, w[j])};
					mid[j] = dot(unit_pair, u);
					acc = fold(acc + dot(w[j], u));
				}
				if (lo == 1) storage[0].change = diagonal(unit_pair);
				mid[1] = lo == 1 ? acc : fold(mid[1] + acc);
				rows[1].begin = hi + 1;
			}
			W bound = small ? n / lo : W(hi);
			int last = std::min({h, hi, root(bound)});
			int first = small ? int(std::min<W>(last, n / (W(hi) * (hi + 1)))) + 1 : 2;
			for (int a = first; a <= last; ++a) {
				Row &row = rows[a];
				int l = row.begin;
				if (l > row.end) continue;
				W range = small && a > 1 ? quotient(bound, inv[a]) : bound / a;
				int r = int(std::min<W>(row.end, range));
				if (l > r) continue;
				row.begin = r + 1;
				if (l == a) {
					Entry &c = storage[(small ? int(row.value / a) : a * a) - lo];
					c.change = fold(c.change + diagonal(w[a]));
					mid[a] = fold(fold(mid[a]) + dot(w[a], std::rotl(c.prefix, 32)));
					++l;
				}
				if (l <= r) {
					if (a % 4) accumulate<small, false>(a, l, r, row.value, w, inv, mid, origin);
					else accumulate<small, true>(a, l, r, row.value, w, inv, mid, origin);
				}
			}
		};
		W running = 0;
		if constexpr (invert) {
			dense(m, w, inv, result, unit);
		} else {
			for (int lo = 1; lo <= large; lo += 12288) {
				int hi = std::min(large, lo + 12287);
				process.template operator()<false>(lo, hi);
				for (int i = lo; i <= hi; ++i) {
					running = fold(running + fold(storage[i - lo].change));
					result[i - 1] = convert(running);
				}
			}
		}
		for (int i = 2; i <= std::min(m, 4096); ++i) inv[i] = UINT64_MAX / i + 1;
		for (int i = 4097; i <= m; ++i)
			inv[i] = std::bit_cast<W>(0x1p52 + 0x1p64 / i) - std::bit_cast<W>(0x1p52) + 2;
		std::fill_n(inv + m + 1, 4, W(0));
		int upto = 0;
		for (int hi = m; hi > 0;) {
			int width = hi < 46000 ? 768 : hi < 80000 ? 1024 : hi < 140000 ? 1792 :
			            hi < 240000 ? 4096 : hi < 420000 ? 8192 : 16384;
			int lo = std::max(1, hi - width + 1);
			process.template operator()<true>(lo, hi);
			while (upto < h && rows[upto + 1].end >= lo) {
				++upto;
				auto &c = storage[rows[upto].end - lo];
				W u = std::rotl(c.prefix, 32);
				c.change = fold(c.change + 2 * square - dot(u, w[upto]));
				mid[upto] = fold(fold(mid[upto]) + square - diagonal(u));
			}
			if (lo <= h && h <= hi) {
				Entry &c = storage[h - lo];
				c.change = fold(c.change + diagonal(c.prefix));
			}
			for (int i = hi; i >= lo; --i) {
				running = fold(running + fold(storage[i - lo].change));
				W v = fold(running + fold(mid[i]));
				if constexpr (invert) mid[i] = v;
				else result[count - i] = convert(v);
			}
			hi = lo - 1;
		}
		if constexpr (invert) {
			W u = norm(unit);
			const mint minus = -unit;
			for (int hi = large; hi;) {
				int lo = std::max(hi / 2 + 1, hi - 16384 + 1);
				for (int i = hi; i >= lo; --i) {
					U a = norm(f[count - i]);
					mint x = convert(mid[i] + u * a) * minus;
					result[count - i] = x;
					inv[i - lo] = pair(norm(x), a);
				}
				propagate(lo, hi, w, inv, mid);
				hi = lo - 1;
			}
		}
		return result;
	}
};
}

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC pop_options
#endif
#endif
#endif
