#line 1 "test/q_binomial_batch.test.cpp"
#define PROBLEM "https://judge.yosupo.jp/problem/q_binomial_coefficient_prime_mod"
#line 1 "math/q_binomial_batch.hpp"



#line 1 "math/prime_binomial_batch.hpp"



#line 1 "components/binomial_batch_simd.hpp"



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


#line 1 "components/montgomery32.hpp"



#line 1 "components/assert.hpp"



#include <cassert>
#ifndef assert
// oj-bundle may omit a repeated <cassert>.
#include <assert.h>
#endif


#line 5 "components/montgomery32.hpp"
#include <cstdint>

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


#line 6 "components/binomial_batch_simd.hpp"
#if CP_GNU_X86 && defined(__AVX2__)
#include <algorithm>
#include <cstddef>
#line 10 "components/binomial_batch_simd.hpp"
#include <cstring>
#include <immintrin.h>
#include <memory>
#include <type_traits>
#include <utility>

namespace binomial_batch_detail {
using U = std::uint32_t;
using Query = std::pair<U, U>;
static_assert(std::is_standard_layout_v<Query> && sizeof(Query) == 2 * sizeof(U));
using V = __m256i;
struct Ring : Montgomery32 {
	using Montgomery32::Montgomery32;
	static V set(U n) { return _mm256_set1_epi32(n); }
	static V load(const U *s) { return _mm256_loadu_si256((const V *)s); }
	static void save(U *s, V v) { _mm256_storeu_si256((V *)s, v); }
	V norm(V a) const { return _mm256_min_epu32(a, _mm256_sub_epi32(a, set(mod))); }
	V addv(V a, V b) const {
		V c = _mm256_add_epi32(a, b);
		return _mm256_min_epu32(c, _mm256_sub_epi32(c, set(2 * mod)));
	}
	V red(V a) const { return _mm256_add_epi64(a, _mm256_mul_epu32(_mm256_mul_epu32(a, set(-inverse)), set(mod))); }
	V prod(V a, V b) const {
		V l = red(_mm256_mul_epu32(a, b));
		V r = red(_mm256_mul_epu32(_mm256_srli_epi64(a, 32), _mm256_srli_epi64(b, 32)));
		return _mm256_blend_epi32(_mm256_srli_epi64(l, 32), r, 0xaa);
	}
	V inverse_product(V x) const {
		V z = set(one);
		for (U n = mod - 2; n; n /= 2) {
			if (n & 1) z = prod(z, x);
			x = prod(x, x);
		}
		return z;
	}
	static void transpose(V *x, U *dst, U d) {
		V a[8], b[8];
		for (int i = 0; i < 8; i += 2) {
			a[i] = _mm256_unpacklo_epi32(x[i], x[i + 1]);
			a[i + 1] = _mm256_unpackhi_epi32(x[i], x[i + 1]);
		}
		for (int i = 0; i < 8; i += 4) {
			b[i] = _mm256_unpacklo_epi64(a[i], a[i + 2]);
			b[i + 1] = _mm256_unpackhi_epi64(a[i], a[i + 2]);
			b[i + 2] = _mm256_unpacklo_epi64(a[i + 1], a[i + 3]);
			b[i + 3] = _mm256_unpackhi_epi64(a[i + 1], a[i + 3]);
		}
		for (int i = 0; i < 4; ++i) {
			save(dst + i * d, _mm256_permute2x128_si256(b[i], b[i + 4], 0x20));
			save(dst + (i + 4) * d, _mm256_permute2x128_si256(b[i], b[i + 4], 0x31));
		}
	}
	static void deinterleave(const Query *src, V &x, V &y) {
		V a, b;
		std::memcpy(&a, src, 32);
		std::memcpy(&b, src + 4, 32);
		V c = _mm256_permute2x128_si256(a, b, 0x20), d = _mm256_permute2x128_si256(a, b, 0x31);
		x = (V)_mm256_shuffle_ps((__m256)c, (__m256)d, 0x88);
		y = (V)_mm256_shuffle_ps((__m256)c, (__m256)d, 0xdd);
	}
	template <class Eval> static bool compact(const Query *src, U *out, std::size_t n, Eval eval) {
		if (n < 128) return false;
		int zeros = 0;
		for (unsigned i = 0; i < 128; i++) zeros += src[i].second > src[i].first;
		if (zeros < 36) return false;
		static constexpr auto perm = [] {
			struct alignas(32) Layout {
				U pack[16][8]{}, scatter[256][8]{};
			};
			Layout a{};
			for (int mask = 0; mask < 16; mask++) {
				int j = 0;
				for (int i = 0; i < 4; i++)
					if (mask >> i & 1) {
						a.pack[mask][j++] = 2 * i;
						a.pack[mask][j++] = 2 * i + 1;
					}
			}
			for (int mask = 0; mask < 256; mask++) {
				int j = 0;
				for (int i = 0; i < 8; i++) a.scatter[mask][i] = mask >> i & 1 ? j++ : ~0u;
			}
			return a;
		}();
		auto buf = std::make_unique<Query[]>(n);
		auto masks = std::make_unique_for_overwrite<unsigned char[]>(n / 8);
		std::size_t m = 0, i = 0;
		for (; i + 8 <= n; i += 8) {
			V x, y;
			deinterleave(src + i, x, y);
			const unsigned mask = _mm256_movemask_ps((__m256)_mm256_cmpeq_epi32(y, _mm256_min_epu32(x, y)));
			masks[i / 8] = mask;
			for (unsigned j = 0; j < 2; j++) {
				V a;
				std::memcpy(&a, src + i + 4 * j, 32);
				unsigned k = (mask >> (4 * j)) & 15;
				V v = _mm256_permutevar8x32_epi32(a, load(perm.pack[k]));
				_mm256_storeu_si256((V *)(buf.get() + m), v);
				m += __builtin_popcount(k);
			}
		}
		std::copy_n(src + i, n - i, buf.get() + m);
		eval(buf.get(), out, m + n - i);
		for (std::size_t k = n; k > i; k--) out[k - 1] = out[m + k - i - 1];
		while (i) {
			i -= 8;
			U mask = masks[i / 8];
			m -= __builtin_popcount(mask);
			V index = load(perm.scatter[mask]);
			V v = _mm256_permutevar8x32_epi32(load(out + m), index);
			save(out + i, _mm256_andnot_si256(_mm256_srai_epi32(index, 31), v));
		}
		return true;
	}

	struct Frac {
		V a, b;
	};
	static V blend(V a, V b, V c) { return (V)_mm256_blendv_ps((__m256)a, (__m256)b, (__m256)c); }
	template <class Eval> void divide(const Query *src, U *out, std::size_t n, Eval eval) const {
		auto den = std::make_unique_for_overwrite<U[]>(n);
		V d = set(one);
		std::size_t i = 0;
		for (; i + 8 <= n; i += 8) {
			auto a = eval(src + i, n - i);
			save(out + i, prod(a.a, d));
			save(den.get() + i, a.b);
			d = prod(d, a.b);
		}
		if (i) {
			V w = prod(inverse_product(d), set(1));
#pragma GCC unroll 2
			for (std::size_t j = i; j;) {
				j -= 8;
				V x = prod(w, load(out + j));
				save(out + j, norm(x));
				w = prod(w, load(den.get() + j));
			}
		}
		if (i < n) {
			U dst[8];
			Query tail[8]{};
			std::copy_n(src + i, n - i, tail);
			auto a = eval(tail, 8);
			save(dst, norm(prod(prod(a.a, inverse_product(a.b)), set(1))));
			std::copy_n(dst, n - i, out + i);
		}
	}
};
}
#endif

#line 1 "components/prime_binomial_table.hpp"



#line 1 "components/barrett32.hpp"



#line 6 "components/barrett32.hpp"

struct Barrett32 {
	std::uint32_t mod;
	std::uint64_t reciprocal;
	explicit Barrett32(std::uint32_t m) : mod(m), reciprocal(m > 1 ? std::uint64_t((__uint128_t(1) << 64) / m) : 0) {
		assert(m > 0);
	}
	std::uint32_t reduce(std::uint64_t x) const {
		if (mod == 1) return 0;
		std::uint64_t q = (__uint128_t(x) * reciprocal) >> 64, r = x - q * mod;
		return r < mod ? r : r - mod;
	}
	std::uint32_t mul(std::uint32_t a, std::uint32_t b) const { return reduce(std::uint64_t(a) * b); }
	std::uint32_t pow(std::uint32_t a, std::uint64_t e) const {
		std::uint32_t r = mod == 1 ? 0 : 1;
		for (; e; e >>= 1, a = mul(a, a)) if (e & 1) r = mul(r, a);
		return r;
	}
};


#line 5 "components/prime_binomial_table.hpp"
#include <algorithm>
#line 8 "components/prime_binomial_table.hpp"
#include <vector>

namespace prime_binomial_detail {
class Table {
	using U = std::uint32_t;
	using W = std::uint64_t;
	Barrett32 ring;
	std::vector<U> fact, finv;

	U digit(U n, U k) const {
		return ring.mul(fact[n], ring.mul(finv[k], finv[n - k]));
	}
public:
	Table(U prime, W max_n)
		: ring(prime), fact(std::min<W>(max_n, prime - 1) + 1), finv(fact.size()) {
		assert(prime >= 2);
		const U last = U(fact.size() - 1);
		fact[0] = 1;
		for (U i = 1; i <= last; ++i) fact[i] = ring.mul(fact[i - 1], i);
		finv[last] = last == prime - 1 ? prime - 1 : ring.pow(fact[last], prime - 2);
		for (U i = last; i; --i) finv[i - 1] = ring.mul(finv[i], i);
	}
	[[nodiscard]] U comb(W n, W k) const {
		const U p = ring.mod;
		assert(n < fact.size() || fact.size() == p);
		if (k > n) return 0;
		if (n < p) return digit(U(n), U(k));
		if (p == 2) return (n & k) == k;
		U value = 1;
		while (k) {
			const U a = U(n % p), b = U(k % p);
			if (a < b) return 0;
			value = ring.mul(value, digit(a, b));
			n /= p;
			k /= p;
		}
		return value;
	}
};
}


#line 7 "math/prime_binomial_batch.hpp"
#include <cstddef>
#line 9 "math/prime_binomial_batch.hpp"
#include <optional>
#include <span>
#include <stdexcept>
#include <utility>
#line 14 "math/prime_binomial_batch.hpp"
#if defined(__linux__) && defined(__AVX2__)
#include <sys/mman.h>
#endif

#if CP_GNU_X86 && defined(__AVX2__)
namespace binomial_batch_detail {
struct Factorials : Ring {
	static constexpr int bits = 3, step = 1 << bits;
	std::unique_ptr<U[]> table;
	U twice_div;
	bool full;
	Factorials(U p, U n) : Ring(p), twice_div(mul(1, 2)), full(p <= (1u << 20) && n >= (p - 1) / 2) {
		if (full) build<1>(p - 1);
		else build<8>(n);
	}
	template <U width> void build(U n) {
		U p = mod;
		U sz = (n + width / 2) / width;
		U len = ((sz + 63) / 64) * 8;
		table = std::make_unique_for_overwrite<U[]>(1 + len * 8);
		U *t = table.get();
#if defined(MADV_HUGEPAGE) && defined(__linux__)
		std::uintptr_t begin = (std::uintptr_t(t) + 4095) & ~4095ull;
		if (len >= 131072)
			madvise((void *)begin, (std::uintptr_t(t + 8 * len + 1) - begin) & ~4095ull, MADV_HUGEPAGE);
#endif
		t[0] = one;
		if (!sz) return;
		U coeff[width + 1][8];
		for (U i = 0; i < 8; i++) {
			U a[width + 1];
			for (U j = 0; j <= width; j++) {
				a[j] = one;
				for (U k = 1; k <= width; k++) a[j] = mul(a[j], ((i * len + j) * width + k) % p);
			}
			for (U j = 0; j <= width; j++) {
				coeff[j][i] = a[0];
				for (U k = 0; k + j < width; k++) a[k] = a[k + 1] >= a[k] ? a[k + 1] - a[k] : a[k + 1] + p - a[k];
			}
		}
		V diff[width + 1];
		for (U i = 0; i <= width; ++i) diff[i] = load(coeff[i]);
		V cur = set(one);
		for (U i = 0; i < len; i += 8) {
			V x[8];
			for (U j = 0; j < 8; ++j) {
				x[j] = cur = prod(cur, diff[0]);
#pragma GCC unroll 8
				for (U k = 0; k < width; ++k) diff[k] = addv(diff[k], diff[k + 1]);
			}
			transpose(x, t + i + 1, len);
		}
		U last[8];
		save(last, norm(cur));
		U base = last[0];
		for (U lane = 1; lane < 8; ++lane) {
			U *dest = t + 1 + lane * len;
			for (U j = 0; j < len; j += 8) save(dest + j, prod(load(dest + j), set(base)));
			base = mul(base, last[lane]);
		}
		if (sz * width >= p) t[sz] = p - one;
	}
	inline V gather(V index) const { return _mm256_i32gather_epi32((int *)table.get(), index, 4); }
	__attribute__((always_inline)) inline V dense(const Query *src) const {
		V n, k;
		deinterleave(src, n, k);
		V low = _mm256_min_epu32(n, k);
		V good = _mm256_cmpeq_epi32(k, low);
		V invk = _mm256_sub_epi32(set(mod - 1), low);
		V invr = _mm256_sub_epi32(set(mod - 1), _mm256_sub_epi32(n, low));
		V v = prod(gather(n), prod(gather(invk), gather(invr)));
		v = norm(prod(v, set(1)));
		v = blend(v, _mm256_sub_epi32(set(mod), v), _mm256_slli_epi32(n, 31));
		return _mm256_and_si256(good, v);
	}
	inline Frac lookup(V x) const {
		V idx = _mm256_srli_epi32(_mm256_add_epi32(x, set(step / 2)), bits);
		V mark = _mm256_min_epu32(set(mod - 1), _mm256_slli_epi32(idx, bits));
		V before = _mm256_min_epu32(x, mark);
		V dist = _mm256_abs_epi32(_mm256_sub_epi32(mark, x));
		V start = gather(idx);
		V backward = _mm256_cmpgt_epi32(mark, x);

		V u = _mm256_add_epi32(before, set(1)), v = _mm256_add_epi32(before, dist);
		V pair = prod(u, v);
		V mid = blend(set(one), _mm256_add_epi32(before, set(2)), _mm256_cmpeq_epi32(dist, set(3)));
		V second = blend(mid, addv(pair, set(twice_div)), _mm256_cmpeq_epi32(dist, set(4)));
		V left = blend(set(one), u, _mm256_cmpeq_epi32(dist, set(1)));
		left = blend(left, pair, _mm256_cmpgt_epi32(dist, set(1)));
		V z = prod(prod(left, second), blend(start, set(one), backward));
		return {blend(z, start, backward), blend(set(one), z, backward)};
	}
	__attribute__((always_inline)) inline Frac ratio(const Query *src) const {
		V n, k;
		deinterleave(src, n, k);
		V good = _mm256_cmpeq_epi32(_mm256_min_epu32(n, k), k);
		k = _mm256_and_si256(good, k);
		V r = _mm256_sub_epi32(n, k);
		auto a = lookup(n), b = lookup(k), c = lookup(r);
		return {_mm256_and_si256(good, prod(a.a, prod(b.b, c.b))), prod(a.b, prod(b.a, c.a))};
	}
	void solve(const Query *src, U *out, std::size_t n) const {
		if (full) {
			std::size_t i = 0;
			for (; i + 8 <= n; i += 8) {
				if (i + 32 <= n)
					for (std::size_t j = i + 24; j < i + 32; j++) {
						auto [x, k] = src[j];
						U y = std::min(x, k);
						__builtin_prefetch(table.get() + x);
						__builtin_prefetch(table.get() + (mod - 1 - y));
						__builtin_prefetch(table.get() + (mod - 1 - x + y));
					}
				save(out + i, dense(src + i));
			}
			if (i < n) {
				U dst[8];
				Query tail[8]{};
				std::copy_n(src + i, n - i, tail);
				save(dst, dense(tail));
				std::copy_n(dst, n - i, out + i);
			}
			return;
		}

		divide(src, out, n, [&](const Query *cur, std::size_t size) {
			if (size >= 40) {
				const auto *v = cur + 32;
				const auto *t = table.get();
#pragma GCC unroll 8
				for (int j = 0; j < 8; ++j) {
					U x = v[j].first, k = std::min(x, v[j].second);
					__builtin_prefetch(t + ((x + step / 2) >> bits));
					__builtin_prefetch(t + ((k + step / 2) >> bits));
					__builtin_prefetch(t + ((x - k + step / 2) >> bits));
				}
			}
			return ratio(cur);
		});
	}
};
}
#endif

class PrimeBinomialBatch {
	using U = std::uint32_t;
	U limit;
	bool parity;
	std::optional<prime_binomial_detail::Table> scalar;
#if CP_GNU_X86 && defined(__AVX2__)
	std::optional<binomial_batch_detail::Factorials> fast;
#endif

  public:
	PrimeBinomialBatch(U prime, U max_n) : limit(max_n), parity(prime == 2) {
		if (prime < 2 || max_n >= prime) throw std::invalid_argument("PrimeBinomialBatch parameters");
#if CP_GNU_X86 && defined(__AVX2__)
		if (prime > 2 && prime < (1u << 30)) {
			fast.emplace(prime, max_n);
			return;
		}
#endif
		scalar.emplace(prime, max_n);
	}
	[[nodiscard]] std::vector<U> comb(std::span<const std::pair<U, U>> queries) const {
		U maximum = 0;
		for (const auto &q : queries) maximum = std::max(maximum, q.first);
		if (maximum > limit) throw std::out_of_range("PrimeBinomialBatch n");
		std::vector<U> result(queries.size());
		if (parity) {
			for (std::size_t i = 0; i < queries.size(); i++) result[i] = queries[i].first >= queries[i].second;
			return result;
		}
#if CP_GNU_X86 && defined(__AVX2__)
		if (fast) {
			if (!binomial_batch_detail::Ring::compact(
			        queries.data(), result.data(), queries.size(),
			        [&](const auto *s, auto *d, std::size_t n) { fast->solve(s, d, n); }))
				fast->solve(queries.data(), result.data(), queries.size());
			return result;
		}
#endif
		for (std::size_t i = 0; i < queries.size(); ++i)
			result[i] = scalar->comb(queries[i].first, queries[i].second);
		return result;
	}
};


#line 1 "math/q_binomial_mod.hpp"



#line 10 "math/q_binomial_mod.hpp"

class QBinomialMod {
	using U = std::uint32_t;
	using I = std::int64_t;
	Barrett32 ring;
	I limit;
	U order = 0;
	std::vector<U> fact, finv;
	std::optional<prime_binomial_detail::Table> ordinary;

	static U checked(U prime, U q, I max_n) {
		if (prime < 2 || q >= prime || max_n < 0) throw std::invalid_argument("QBinomialMod parameters");
		return prime;
	}
	U digit(U n, U k) const {
		return ring.mul(fact[n], ring.mul(finv[k], finv[n - k]));
	}
public:
	QBinomialMod(U prime, U q, I max_n) : ring(checked(prime, q, max_n)), limit(max_n) {
		if (!q) return;
		if (q == 1) order = 1;
		else {
			const U end = U(std::min<I>(max_n, prime - 1));
			fact.push_back(1);
			U power = 1, product = 1;
			for (U i = 1; i <= end; ++i) {
				const U next = ring.mul(power, q);
				if (next == 1) {
					order = i;
					break;
				}
				power = next;
				product = ring.mul(product, power - 1);
				fact.push_back(product);
			}
			finv.resize(fact.size());
			const U step = ring.pow(q, prime - 2);
			finv.back() = product = ring.pow(product, prime - 2);
			for (U i = U(fact.size() - 1); i; --i) {
				product = ring.mul(product, power - 1);
				power = ring.mul(power, step);
				finv[i - 1] = product;
			}
		}
		if (order) ordinary.emplace(prime, max_n / order);
	}
	[[nodiscard]] U mod() const { return ring.mod; }
	[[nodiscard]] I max_n() const { return limit; }
	[[nodiscard]] U comb(I n, I k) const {
		if (k < 0 || k > n) return 0;
		if (n > limit) throw std::out_of_range("QBinomialMod n");
		if (!order) return fact.empty() ? 1 : digit(U(n), U(k));
		if (order == 1) return ordinary->comb(n, k);
		const U a = U(n % order), b = U(k % order);
		if (a < b) return 0;
		return ring.mul(digit(a, b), ordinary->comb(n / order, k / order));
	}
	[[nodiscard]] U operator()(I n, I k) const { return comb(n, k); }
};


#line 1 "components/q_factorial_batch.hpp"



#line 5 "components/q_factorial_batch.hpp"
#if CP_GNU_X86 && defined(__AVX2__)
#include <cstdlib>
#if defined(__linux__)
#include <sys/mman.h>
#endif

namespace binomial_batch_detail {
struct QTable : Ring {
	static U period(U p, U q, U n) {
		Montgomery32 m(p);
		U a = m.in(q), v = m.one;
		U i = 1;
		for (; i <= n && W(i) * i <= p; i++) {
			v = m.mul(v, a);
			if (v == m.one) return i;
		}
		if (i > n) return n + 1;
		U e = p - 1, t = e;
		auto factor = [&](U r) {
			do t /= r;
			while (t % r == 0);
			while (e % r == 0 && m.pow(a, e / r) == m.one) e /= r;
		};
		if (!(t & 1)) factor(2);
		for (U j = 3; W(j) * j <= t; j += 2)
			if (t % j == 0) factor(j);
		if (t > 1) factor(t);
		return std::min(e, n + 1);
	}

	U max_index;
	std::unique_ptr<U[]> mem;
	U *table = nullptr;
	bool dense = false;
	V poly[5]{};
	static U offset(U i) { return 2 * i; }
	U term(U x) const { return x + mod - one; }
	QTable(U p, U q, U n) : Ring(p), max_index(n) {
		U a = in(q);
		if (n <= (1u << 20)) {
			dense = true;
			mem = std::make_unique_for_overwrite<U[]>(n + 1);
			table = mem.get();
			table[0] = one;
			U x = one;
			for (U i = 1; i <= n; i++) {
				x = mul(x, a);
				table[i] = mul(table[i - 1], term(x));
			}
			return;
		}
		U iq = pow(a, p - 2);
		U coeff[5][8]{};
		for (int j = -4; j < 4; j++) {
			U c[5] = {one};
			U h = j < 0 ? one : a;
			for (int i = 0; i < std::abs(j); ++i) {
				for (int k = i + 1; k > 0; k--) c[k] = add(mul(c[k - 1], h), p - c[k]);
				c[0] = p - c[0];
				h = mul(h, j < 0 ? iq : a);
			}
			for (int k = 0; k <= 4; k++) coeff[k][j & 7] = c[k];
		}
		for (int i = 0; i <= 4; i++) poly[i] = load(coeff[i]);
		U count = (n + 4) / 8;
		U len = ((count + 64) / 64) * 8;
		mem = std::make_unique_for_overwrite<U[]>(16 * len + 16);
		table = mem.get() + ((-std::uintptr_t(mem.get())) & 63) / sizeof(U);
#if defined(__linux__) && defined(MADV_HUGEPAGE)
		if (len >= 65536) {
			auto begin = (std::uintptr_t(table) + 4095) & ~std::uintptr_t(4095);
			madvise((void *)begin, (std::uintptr_t(table + 16 * len) - begin) & ~std::uintptr_t(4095),
			        MADV_HUGEPAGE);
		}
#endif
		U step = pow(a, 8), jump = pow(step, len);
		U start[8] = {one};
		for (U i = 1; i < 8; i++) start[i] = mul(start[i - 1], jump);
		V x = load(start), acc = set(one);
		V s[4];
		for (U k = 0; k < 4; k++) s[k] = set(p - add(pow(a, k + 1), pow(a, 8 - k)));
		V b = set(mul(step, a));
		for (U i = 0; i < len; i += 8) {
			V prods[8], vars[8];
			for (int j = 0; j < 8; j++) {
				prods[j] = acc;
				vars[j] = x;
				V z = addv(set(one), prod(b, prod(x, x)));
				V l = prod(addv(z, prod(s[0], x)), addv(z, prod(s[1], x)));
				V h = prod(addv(z, prod(s[2], x)), addv(z, prod(s[3], x)));
				acc = prod(acc, prod(l, h));
				x = prod(x, set(step));
			}
			transpose(prods, table + 2 * i, 2 * len);
			transpose(vars, table + 2 * i + 8, 2 * len);
		}
		U last[8];
		save(last, norm(acc));
		U base = one;
		for (U lane = 0; lane < 8; lane++) {
			U *t = table + lane * len * 2;
			for (U i = 0; i < len; i += 8) {
				V cur = prod(load(t + 2 * i), set(base)), seed = load(t + 2 * i + 8);
				V lo = _mm256_unpacklo_epi32(cur, seed), hi = _mm256_unpackhi_epi32(cur, seed);
				save(t + 2 * i, _mm256_permute2x128_si256(lo, hi, 0x20));
				save(t + 2 * i + 8, _mm256_permute2x128_si256(lo, hi, 0x31));
			}
			base = mul(base, last[lane]);
		}
		if (8 * count > n) {
			U prev = offset(count - 1), dest = offset(count);
			U y = table[prev + 1], v = table[prev];
			for (U i = 0; i < (n & 7); i++) y = mul(y, a), v = mul(v, term(y));
			table[dest] = v;
			table[dest + 1] = y;
		}
	}
	inline V gather(V i) const { return _mm256_i32gather_epi32((const int *)table, i, 4); }
	__attribute__((always_inline)) inline Frac lookup(V x) const {
		V j = _mm256_srli_epi32(_mm256_add_epi32(x, set(4)), 3);

		V mark = _mm256_min_epu32(set(max_index), _mm256_slli_epi32(j, 3));
		V delta = _mm256_sub_epi32(x, mark);
		V a = _mm256_i32gather_epi64((const long long *)table, _mm256_castsi256_si128(j), 8);
		V b = _mm256_i32gather_epi64((const long long *)table, _mm256_extracti128_si256(j, 1), 8);
		V u = _mm256_permute2x128_si256(a, b, 0x20), v = _mm256_permute2x128_si256(a, b, 0x31);
		V start = (V)_mm256_shuffle_ps((__m256)u, (__m256)v, 0x88);
		V seed = (V)_mm256_shuffle_ps((__m256)u, (__m256)v, 0xdd);
		V a1 = addv(prod(seed, _mm256_permutevar8x32_epi32(poly[2], delta)),
		            _mm256_permutevar8x32_epi32(poly[1], delta));
		V a3 = addv(prod(seed, _mm256_permutevar8x32_epi32(poly[4], delta)),
		            _mm256_permutevar8x32_epi32(poly[3], delta));
		V high = prod(a3, prod(seed, seed));
		V z = addv(_mm256_permutevar8x32_epi32(poly[0], delta), prod(seed, addv(a1, high)));
		z = prod(z, blend(start, set(one), delta));
		return {blend(z, start, delta), blend(set(one), z, delta)};
	}
	__attribute__((always_inline)) inline Frac ratio(const Query *src) const {
		V n, k;
		deinterleave(src, n, k);
		V good = _mm256_cmpeq_epi32(k, _mm256_min_epu32(n, k));
		k = _mm256_min_epu32(n, k);
		V r = _mm256_sub_epi32(n, k);
		if (dense) return {_mm256_and_si256(good, gather(n)), prod(gather(k), gather(r))};
		auto a = lookup(n), b = lookup(k), c = lookup(r);
		return {_mm256_and_si256(good, prod(a.a, prod(b.b, c.b))), prod(a.b, prod(b.a, c.a))};
	}
	void solve(const Query *src, U *out, std::size_t n) const {
		divide(src, out, n, [&](const Query *s, std::size_t size) {
			if (size >= 40) {
				const Query *t = s + 32;
				if (dense) {
					if (max_index >= 16384)
						for (int j = 0; j < 8; j++) {
							U x = t[j].first, y = std::min(t[j].second, x);
							__builtin_prefetch(table + x);
							__builtin_prefetch(table + y);
							__builtin_prefetch(table + (x - y));
						}
				} else {
#pragma GCC unroll 8
					for (int j = 0; j < 8; j++) {
						U x = t[j].first, y = std::min(t[j].second, x);
						__builtin_prefetch(table + offset((x + 4) >> 3));
						__builtin_prefetch(table + offset((y + 4) >> 3));
						__builtin_prefetch(table + offset((x - y + 4) >> 3));
					}
				}
			}
			return ratio(s);
		});
	}
};
}
#endif

#line 14 "math/q_binomial_batch.hpp"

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


#line 1 "components/fast_io_residue_input.hpp"


#line 1 "components/fast_io_bulk.hpp"



#line 5 "components/fast_io_bulk.hpp"

#line 1 "components/fast_io_output.hpp"



#line 1 "components/fast_io.hpp"



#line 5 "components/fast_io.hpp"
#include <array>
#include <bit>
#line 8 "components/fast_io.hpp"
#include <charconv>
#line 11 "components/fast_io.hpp"
#include <cstdio>
#include <cstring>
#include <memory>
#line 15 "components/fast_io.hpp"
#include <string>
#include <string_view>
#include <type_traits>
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


#line 5 "components/fast_io_output.hpp"
#include <limits>
#line 7 "components/fast_io_output.hpp"

namespace fast_io_detail {
struct BulkOutput {
	static char *small(char *out, std::uint32_t value) {
		unsigned n = 1 + (value >= 10) + (value >= 100) + (value >= 1000);
		if constexpr (std::endian::native == std::endian::little) {
			std::uint32_t word;
			std::memcpy(&word, FastOutput::quads[value].data(), 4);
			word >>= (4 - n) * 8;
			std::memcpy(out, &word, 4);
		} else std::memcpy(out, FastOutput::quads[value].data() + 4 - n, n);
		return out + n;
	}
	static char *number(char *out, std::uint32_t value) {
		if (value >= 100000000) {
			out = small(out, value / 100000000);
			value %= 100000000;
			std::memcpy(out, FastOutput::quads[value / 10000].data(), 4);
			std::memcpy(out + 4, FastOutput::quads[value % 10000].data(), 4);
			return out + 8;
		}
		if (value >= 10000) {
			out = small(out, value / 10000);
			std::memcpy(out, FastOutput::quads[value % 10000].data(), 4);
			return out + 4;
		}
		return small(out, value);
	}
	template<std::size_t Fields, class Read>
#if defined(__GNUC__) || defined(__clang__)
	[[gnu::noinline]]
#endif
	static void records(FastOutput &out, std::size_t count, Read read) {
		constexpr auto bytes = 11 * Fields;
		constexpr auto block = std::max<std::size_t>(1, (1 << 16) / bytes);
		for (std::size_t base = 0; base < count;) {
			const auto n = std::min(count - base, block);
			char *begin = out.reserve(n * bytes), *p = begin;
			for (std::size_t i = 0; i < n; ++i) {
				auto values = read(base + i);
				for (std::size_t j = 0; j < Fields; ++j) {
					p = number(p, std::uint32_t(values[j]));
					*p++ = j + 1 == Fields ? '\n' : ' ';
				}
			}
			out.length += p - begin;
			base += n;
		}
	}
	static void write(FastOutput &out, std::string_view text) {
		if (text.size() <= (1 << 16)) return out.write(text);
		if (out.length && !out.flush()) throw std::runtime_error("output failed");
		std::size_t done = 0;
		while (done < text.size()) {
			const auto written = std::fwrite(text.data() + done, 1, text.size() - done, out.file);
			if (!written) throw std::runtime_error("output failed");
			done += written;
		}
	}
};

}

template<std::size_t Fields, class Read>
void write_unsigned_records(FastOutput &output, std::size_t count, Read read) {
	static_assert(Fields > 0 && Fields <= std::numeric_limits<std::size_t>::max() / 11);
	fast_io_detail::BulkOutput::records<Fields>(output, count, std::move(read));
}


#line 10 "components/fast_io_bulk.hpp"

#if CP_GCC_LINUX64
#include <immintrin.h>
#pragma GCC push_options
_Pragma("GCC target(\"avx2\")")
#pragma GCC optimize("O3")
namespace fast_io_detail {
struct BulkInput {
	alignas(32) static inline constexpr auto rows = [] {
		std::array<std::array<unsigned char, 16>, 11> r{};
		for (int n = 0; n <= 10; ++n)
			for (int i = 0; i < 16; ++i) r[n][i] = i < 16 - n ? 128 : i - (16 - n);
		return r;
	}();
	static constexpr std::size_t kChunk = 1 << 17, kCapacity = kChunk / 4 + 66;

	static unsigned separators(__m256i bytes) {
		return unsigned(_mm256_movemask_epi8(_mm256_cmpeq_epi8(_mm256_max_epu8(bytes, _mm256_set1_epi8(' ')), _mm256_set1_epi8(' '))));
	}

	template <bool Signed = false>
	[[gnu::always_inline]] static __m256i two(const char *&p, __m256i &invalid, unsigned *signs = nullptr) {
		const auto bytes = _mm256_loadu_si256(reinterpret_cast<const __m256i *>(p));
		const unsigned sep = separators(bytes), a = std::countr_zero(sep), b = std::countr_zero(sep & (sep - 1));
		unsigned n0 = 0, n1 = 0;
		if constexpr (Signed) {
			if (a < 1 || a > 11 || b <= a + 1 || b - a - 1 > 11) [[unlikely]] {
				invalid = _mm256_set1_epi32(-1);
				p += std::min(b + 1, 32u);
				*signs = 0;
				return _mm256_setzero_si256();
			}
			n0 = p[0] == '-', n1 = p[a + 1] == '-';
			*signs = n0 | (n1 << 1);
		}
		if (a < n0 + 1 || a - n0 > 10 || b <= a + n1 + 1 || b - a - n1 - 1 > 10) [[unlikely]] {
			invalid = _mm256_set1_epi32(-1);
			p += std::min(b + 1, 32u);
			return _mm256_setzero_si256();
		}
		auto window = bytes;
		if constexpr (Signed) window = _mm256_set_m128i(_mm_loadu_si128(reinterpret_cast<const __m128i *>(p + a + 1 + n1)), _mm_loadu_si128(reinterpret_cast<const __m128i *>(p + n0)));
		else window = _mm256_inserti128_si256(bytes, _mm_loadu_si128(reinterpret_cast<const __m128i *>(p + a + 1)), 1);
		const auto control = _mm256_set_m128i(_mm_loadu_si128(reinterpret_cast<const __m128i *>(rows[b - a - n1 - 1].data())),
			_mm_loadu_si128(reinterpret_cast<const __m128i *>(rows[a - n0].data())));
		const auto digits = _mm256_shuffle_epi8(_mm256_sub_epi8(window, _mm256_set1_epi8('0')), control);
		invalid = _mm256_or_si256(invalid, _mm256_subs_epu8(digits, _mm256_set1_epi8(9)));
		p += b + 1;
		return _mm256_madd_epi16(_mm256_maddubs_epi16(digits, _mm256_set1_epi16(0x010a)), _mm256_set1_epi32(0x00010064));
	}

	template <bool Signed = false>
	static std::uint32_t one(const char *&p, bool &bad) {
		bool negative = false;
		if constexpr (Signed) negative = *p == '-', p += negative;
		const auto bytes = _mm_loadu_si128(reinterpret_cast<const __m128i *>(p));
		const auto spaces = _mm_cmpeq_epi8(_mm_max_epu8(bytes, _mm_set1_epi8(' ')), _mm_set1_epi8(' '));
		const unsigned n = std::countr_zero(unsigned(_mm_movemask_epi8(spaces)) | 0x10000u);
		if (n < 1 || n > 10) [[unlikely]] {
			bad = true;
			p += std::min(n + 1, 16u);
			return 0;
		}
		const auto digits = _mm_shuffle_epi8(_mm_sub_epi8(bytes, _mm_set1_epi8('0')),
			_mm_loadu_si128(reinterpret_cast<const __m128i *>(rows[n].data())));
		const auto invalid = _mm_subs_epu8(digits, _mm_set1_epi8(9));
		bad |= !_mm_testz_si128(invalid, invalid);
		const auto groups = _mm_madd_epi16(_mm_maddubs_epi16(digits, _mm_set1_epi16(0x010a)), _mm_set1_epi32(0x00010064));
		const auto halves = _mm_madd_epi16(_mm_packus_epi32(groups, groups), _mm_set1_epi32(0x00012710));
		const std::uint64_t value = std::uint64_t(unsigned(_mm_cvtsi128_si32(halves))) * 100000000 + unsigned(_mm_extract_epi32(halves, 1));
		if constexpr (Signed) bad |= value > 2147483647ULL + negative;
		else bad |= value > 0xffffffffULL;
		p += n + 1;
		return negative ? 0u - std::uint32_t(value) : std::uint32_t(value);
	}

	static const char *after_separator(const char *p) {
		const unsigned mask = separators(_mm256_loadu_si256(reinterpret_cast<const __m256i *>(p)));
		return mask ? p + std::countr_zero(mask) + 1 : nullptr;
	}

	template <bool Signed = false>
	static std::size_t lockstep(const char *(&streams)[4], const char *const (&end)[4], unsigned *const (&out)[4], __m256i &invalid) {
		const char *p[4] = {streams[0], streams[1], streams[2], streams[3]};
		std::size_t done = 0;
		for (;;) {
			std::ptrdiff_t left = end[0] - p[0];
			for (int k = 1; k < 4; ++k) left = std::min(left, end[k] - p[k]);
			const auto steps = std::min(left / 33, std::ptrdiff_t((kCapacity - done) / 2));
			if (steps <= 0) break;
			for (auto j = steps; j; --j, done += 2) {
				unsigned signs0 = 0, signs1 = 0, signs2 = 0, signs3 = 0;
				const auto g0 = two<Signed>(p[0], invalid, &signs0), g1 = two<Signed>(p[1], invalid, &signs1), g2 = two<Signed>(p[2], invalid, &signs2), g3 = two<Signed>(p[3], invalid, &signs3);
				const auto k = _mm256_set1_epi32(0x00012710);
				const auto h01 = _mm256_castsi256_ps(_mm256_madd_epi16(_mm256_packus_epi32(g0, g1), k));
				const auto h23 = _mm256_castsi256_ps(_mm256_madd_epi16(_mm256_packus_epi32(g2, g3), k));
				const auto high = _mm256_castps_si256(_mm256_shuffle_ps(h01, h23, 0x88));
				const auto low = _mm256_castps_si256(_mm256_shuffle_ps(h01, h23, 0xdd));
				auto max_high = _mm256_set1_epi32(42), max_low = _mm256_set1_epi32(94967295);
				auto signs = _mm256_setzero_si256();
				if constexpr (Signed) {
					signs = _mm256_setr_epi32(signs0 & 1, signs1 & 1, signs2 & 1, signs3 & 1, signs0 >> 1, signs1 >> 1, signs2 >> 1, signs3 >> 1);
					max_high = _mm256_set1_epi32(21), max_low = _mm256_add_epi32(_mm256_set1_epi32(47483647), signs);
				}
				const auto overflow = _mm256_or_si256(_mm256_cmpgt_epi32(high, max_high),
					_mm256_and_si256(_mm256_cmpeq_epi32(high, max_high), _mm256_cmpgt_epi32(low, max_low)));
				invalid = _mm256_or_si256(invalid, overflow);
				auto value = _mm256_add_epi32(_mm256_mullo_epi32(high, _mm256_set1_epi32(100000000)), low);
				if constexpr (Signed) {
					const auto mask = _mm256_sub_epi32(_mm256_setzero_si256(), signs);
					value = _mm256_sub_epi32(_mm256_xor_si256(value, mask), mask);
				}
				const auto q = _mm256_permutevar8x32_epi32(value, _mm256_setr_epi32(0, 4, 1, 5, 2, 6, 3, 7));
				const auto q01 = _mm256_castsi256_si128(q), q23 = _mm256_extracti128_si256(q, 1);
				_mm_storel_epi64(reinterpret_cast<__m128i *>(out[0] + done), q01);
				_mm_storeh_pd(reinterpret_cast<double *>(out[1] + done), _mm_castsi128_pd(q01));
				_mm_storel_epi64(reinterpret_cast<__m128i *>(out[2] + done), q23);
				_mm_storeh_pd(reinterpret_cast<double *>(out[3] + done), _mm_castsi128_pd(q23));
			}
		}
		for (int k = 0; k < 4; ++k) streams[k] = p[k];
		return done;
	}

	template <bool Signed = false, class Emit>
	static std::size_t chunk_blocks(const char *&p, const char *limit, std::size_t count, unsigned *const (&out)[4], Emit &&emit) {
		const auto bytes = std::min({kChunk, 2 * (count - 32), std::size_t(limit - p) - 64}) & ~std::size_t(3);
		const std::size_t stream = bytes / 4;
		const char *p1 = after_separator(p + stream), *p2 = after_separator(p + 2 * stream);
		const char *p3 = after_separator(p + 3 * stream), *last = after_separator(p + bytes);
		if (!p1 || !p2 || !p3 || !last) return 0;
		const char *s[4] = {p, p1, p2, p3}, *const end[4] = {p1, p2, p3, last};
		auto invalid = _mm256_setzero_si256();
		const auto done = lockstep<Signed>(s, end, out, invalid);
		bool bad = !_mm256_testz_si256(invalid, invalid);
		std::size_t n[4];
		for (int k = 0; k < 4; ++k) {
			n[k] = done;
			while (s[k] < end[k] && n[k] < kCapacity) out[k][n[k]++] = one<Signed>(s[k], bad);
			bad |= s[k] != end[k];
		}
		const auto parsed = n[0] + n[1] + n[2] + n[3];
		if (bad || parsed > count) return 0;
		for (int k = 0; k < 4; ++k) emit(out[k], n[k]);
		p = last;
		return parsed;
	}

	static std::size_t chunk(const char *&p, const char *limit, unsigned *dst, std::size_t count, unsigned *scratch) {
		unsigned *const out[4] = {dst, scratch, scratch + kCapacity, scratch + 2 * kCapacity};
		bool first = true;
		unsigned *next = dst;
		return chunk_blocks(p, limit, count, out, [&](const unsigned *values, std::size_t n) {
			if (!first) std::memcpy(next, values, n * sizeof(unsigned));
			first = false;
			next += n;
		});
	}

	template <bool Signed = false, class Emit>
	static void read_blocks(FastInput &in, std::size_t count, Emit emit) {
		std::unique_ptr<unsigned[]> scratch;
		std::size_t done = 0;
		bool chunks = true;
		while (done < count) {
			const char *p = in.current;
			while (p != in.end && static_cast<unsigned char>(*p) <= ' ') ++p;
			while (chunks && count - done >= 1024 && in.end - p >= 1088) {
				const auto stride = std::min(kCapacity, count / 4 * 2 + 66);
				if (!scratch) scratch = std::make_unique_for_overwrite<unsigned[]>(4 * stride);
				unsigned *const out[4] = {scratch.get(), scratch.get() + stride, scratch.get() + 2 * stride, scratch.get() + 3 * stride};
				const auto parsed = chunk_blocks<Signed>(p, in.end, count - done, out, emit);
				if (!parsed) {
					chunks = false;
					break;
				}
				done += parsed;
			}
			unsigned tail[64];
			std::size_t used = 0;
			while (!Signed && done + 2 <= count && in.end - p >= 32) {
				const char *next = p;
				auto invalid = _mm256_setzero_si256();
				const auto groups = two(next, invalid);
				if (!_mm256_testz_si256(invalid, invalid)) break;
				const auto halves = _mm256_madd_epi16(_mm256_packus_epi32(groups, groups), _mm256_set1_epi32(0x00012710));
				const unsigned h0 = _mm256_extract_epi32(halves, 0), l0 = _mm256_extract_epi32(halves, 1);
				const unsigned h1 = _mm256_extract_epi32(halves, 4), l1 = _mm256_extract_epi32(halves, 5);
				if (h0 > 42 || (h0 == 42 && l0 > 94967295) || h1 > 42 || (h1 == 42 && l1 > 94967295)) break;
				tail[used++] = h0 * 100000000 + l0;
				tail[used++] = h1 * 100000000 + l1;
				if (used == 64) {
					emit(tail, used);
					used = 0;
				}
				done += 2;
				p = next;
			}
			if (used) emit(tail, used);
			in.current = p;
			if (done < count) {
				std::conditional_t<Signed, std::int32_t, unsigned> value = 0;
				in.read(value);
				emit(reinterpret_cast<unsigned *>(&value), 1);
				++done;
			}
		}
	}

	static void read(FastInput &in, unsigned *out, std::size_t count) {
		read_blocks(in, count, [&](const unsigned *values, std::size_t n) {
			std::memcpy(out, values, n * sizeof(unsigned));
			out += n;
		});
	}

};
}
#pragma GCC pop_options
#endif


namespace fast_io_detail {
#if CP_GCC_LINUX64
inline bool bulk_available() {
#if defined(__AVX2__)
	return true;
#else
	return __builtin_cpu_supports("avx2");
#endif
}
#endif
template <class Emit, class T, std::size_t... I>
void emit_record(Emit &emit, const T *values, std::index_sequence<I...>) {
	emit(values[I]...);
}
}

template <class Emit>
void read_unsigned_blocks(FastInput &input, std::size_t count, Emit emit) {
#if CP_GCC_LINUX64
	if (fast_io_detail::bulk_available()) {
		fast_io_detail::BulkInput::read_blocks(input, count, emit);
		return;
	}
#endif
	std::uint32_t values[64];
	while (count) {
		const auto n = std::min<std::size_t>(count, 64);
		for (std::size_t i = 0; i < n; ++i) input.read(values[i]);
		emit(values, n);
		count -= n;
	}
}

inline void read_unsigned(FastInput &input, std::span<std::uint32_t> out) {
	read_unsigned_blocks(input, out.size(), [&](const std::uint32_t *values, std::size_t count) {
		std::memcpy(out.data(), values, count * sizeof(std::uint32_t));
		out = out.subspan(count);
	});
}

template <std::size_t Fields, class Emit>
void read_unsigned_records(FastInput &input, std::size_t count, Emit emit) {
	static_assert(Fields > 0);
	if (count > std::numeric_limits<std::size_t>::max() / Fields) throw std::length_error("input size");
	std::array<std::uint32_t, Fields> pending;
	std::size_t used = 0;
	constexpr auto indices = std::make_index_sequence<Fields>();
	read_unsigned_blocks(input, count * Fields, [&](const std::uint32_t *values, std::size_t n) {
		std::size_t i = 0;
		if (used) {
			while (used < Fields && i < n) pending[used++] = values[i++];
			if (used == Fields) {
				fast_io_detail::emit_record(emit, pending.data(), indices);
				used = 0;
			}
		}
		for (; i < n && n - i >= Fields; i += Fields) fast_io_detail::emit_record(emit, values + i, indices);
		while (i < n) pending[used++] = values[i++];
	});
}

template <class Emit>
void read_signed_blocks(FastInput &input, std::size_t count, Emit emit) {
#if CP_GCC_LINUX64
	if (fast_io_detail::bulk_available()) {
		fast_io_detail::BulkInput::read_blocks<true>(input, count, [&](const unsigned *values, std::size_t n) {
			emit(reinterpret_cast<const std::int32_t *>(values), n);
		});
		return;
	}
#endif
	std::int32_t values[64];
	while (count) {
		const auto n = std::min<std::size_t>(count, 64);
		for (std::size_t i = 0; i < n; ++i) input.read(values[i]);
		emit(values, n);
		count -= n;
	}
}

template <std::size_t Fields, class Emit>
void read_signed_records(FastInput &input, std::size_t count, Emit emit) {
	static_assert(Fields > 0);
	if (count > std::numeric_limits<std::size_t>::max() / Fields) throw std::length_error("input size");
	std::array<std::int32_t, Fields> pending;
	std::size_t used = 0;
	constexpr auto indices = std::make_index_sequence<Fields>();
	read_signed_blocks(input, count * Fields, [&](const std::int32_t *values, std::size_t n) {
		std::size_t i = 0;
		if (used) {
			while (used < Fields && i < n) pending[used++] = values[i++];
			if (used == Fields) {
				fast_io_detail::emit_record(emit, pending.data(), indices);
				used = 0;
			}
		}
		for (; i < n && n - i >= Fields; i += Fields) fast_io_detail::emit_record(emit, values + i, indices);
		while (i < n) pending[used++] = values[i++];
	});
}


#line 5 "components/fast_io_residue_input.hpp"
namespace fast_io_detail {
#if CP_GCC_LINUX64
#pragma GCC push_options
_Pragma("GCC target(\"avx2\")")
#pragma GCC optimize("O3")
struct ResidueParser {
	struct alignas(32) Shuffle {
		std::array<signed char, 32> first, second;
	};
	static constexpr auto slot = [](unsigned mask) { return mask * 3718277101u >> 24; };
	static inline constexpr auto table = [] {
		struct {
			Shuffle controls[256];
			std::uint64_t keys[256];
		} t{};
		for (auto &key : t.keys) key = ~std::uint64_t(0);
		for (int i = 0; i < 81; ++i) {
			Shuffle row;
			row.first.fill(-1);
			row.second.fill(-1);
			std::uint64_t mask = 0;
			int start = 0, code = i;
			for (int j = 0; j < 4; ++j, code /= 3) {
				const int n = 7 + code % 3;
				auto &v = j % 2 ? row.second : row.first;
				for (int k = 0; k < n; ++k) v[16 * (1 + j / 2) - n + k] = start + k - 8 * j;
				mask |= 1ULL << (start + n);
				start += n + 1;
			}
			const auto index = slot(unsigned(mask >> 8));
			assert(t.keys[index] == ~std::uint64_t(0));
			t.keys[index] = mask;
			t.controls[index] = row;
		}
		return t;
	}();
	static __m256i load(const char *p) { return _mm256_loadu_si256(reinterpret_cast<const __m256i *>(p)); }
	static __m256i digits(const char *p) { return _mm256_sub_epi8(load(p), _mm256_set1_epi8('0')); }
	static unsigned separators(__m256i values) { return _mm256_movemask_epi8(values); }
	static __m256i groups(__m256i bytes, const std::array<signed char, 32> &row) {
		const auto order = _mm256_load_si256(reinterpret_cast<const __m256i *>(row.data()));
		const auto v = _mm256_shuffle_epi8(bytes, order);
		return _mm256_madd_epi16(_mm256_maddubs_epi16(v, _mm256_set1_epi16(0x010a)), _mm256_set1_epi32(0x00010064));
	}
	static __m256 halves(__m256i a, __m256i b, const Shuffle &row) {
		const auto pairs = _mm256_packus_epi32(groups(a, row.first), groups(b, row.second));
		return _mm256_castsi256_ps(_mm256_madd_epi16(pairs, _mm256_set1_epi32(0x00012710)));
	}
	static __m256i join(__m256 x, __m256 y) {
		const auto high = _mm256_castps_si256(_mm256_shuffle_ps(x, y, 0x88));
		const auto low = _mm256_castps_si256(_mm256_shuffle_ps(x, y, 0xdd));
		const auto values = _mm256_add_epi32(_mm256_mullo_epi32(high, _mm256_set1_epi32(100000000)), low);
		return _mm256_permute4x64_epi64(values, 0xd8);
	}
	static bool nine(const char *p, unsigned *out) {
		const auto a = digits(p), b = digits(p + 8), c = digits(p + 40), d = digits(p + 48);
		constexpr unsigned m0 = (1u << 9) | (1u << 19) | (1u << 29), m1 = (m0 >> 8) | (1u << 31);
		constexpr auto &row = table.controls[slot(m1)];
		const auto bad = (separators(a) ^ m0) | (separators(b) ^ m1) | (separators(c) ^ m0) | (separators(d) ^ m1);
		if (bad) return false;
		_mm256_storeu_si256(reinterpret_cast<__m256i *>(out), join(halves(a, b, row), halves(c, d, row)));
		return true;
	}
	static bool one(const char *p, unsigned *out) {
		const auto bytes = digits(p);
		if (separators(bytes) != 0xaaaaaaaa) return false;
		const auto values = _mm256_and_si256(bytes, _mm256_set1_epi16(15));
		_mm256_storeu_si256(reinterpret_cast<__m256i *>(out), _mm256_cvtepu16_epi32(_mm256_castsi256_si128(values)));
		_mm256_storeu_si256(reinterpret_cast<__m256i *>(out + 8), _mm256_cvtepu16_epi32(_mm256_extracti128_si256(values, 1)));
		return true;
	}
#if defined(__AVX512VBMI__) && defined(__AVX512VL__) && defined(__AVX512BW__) && defined(__BMI2__)
	static constexpr int batch = 6;
	static constexpr auto slot_six = [](std::uint64_t mask) { return mask * 11727473301560882149ULL >> 56; };
	struct alignas(64) Entry {
		unsigned char order[56];
		std::uint64_t key;
	};
	static inline constexpr auto table_six = [] {
		std::array<Entry, 256> a{};
		for (auto &entry : a) entry.key = ~std::uint64_t(0);
		for (int i = 0; i < 729; ++i) {
			Entry row{};
			int at = 0;
			for (int j = 0, z = i; j < 6; ++j, z /= 3) {
				const int n = 7 + z % 3;
				for (int k = 0; k < 8; ++k) row.order[8 * j + k] = n + k < 8 ? at + n : at + n + k - 8;
				row.order[48 + j] = n == 9 ? at : at + n;
				at += n;
				row.key |= 1ULL << at++;
			}
			auto &entry = a[slot_six(row.key)];
			if (entry.key == ~std::uint64_t(0) || entry.key < row.key) entry = row;
		}
		return a;
	}();
#if defined(__AVX512VBMI2__)
	static bool mixed(const char *p, const char *limit, std::size_t count) {
		int short_fields = 0;
		constexpr int sample = 16;
		const auto gap = std::min<std::size_t>((limit - p - 64) / (sample - 1), count / sample * 4);
		for (int i = 0; i < sample; ++i) {
			const auto x = _mm512_cmplt_epi8_mask(_mm512_loadu_si512(p + gap * i), _mm512_set1_epi8('0'));
			short_fields += std::popcount((x >> 10) & ~(x | (x >> 1)));
		}
		return short_fields >= 4;
	}
	[[gnu::always_inline]] static __m512i varied_six(__m512i bytes, std::uint64_t spaces, std::uint64_t &mismatch) {
		static constexpr auto layout = [] {
			struct alignas(64) Layout { signed char index[64], last[64], prev[64], shift[64]; };
			Layout t{};
			for (int i = 0; i < 64; ++i) {
				const int j = i < 48 ? i / 8 : i % 6;
				t.index[i] = i;
				t.last[i] = j;
				t.prev[i] = j - 1;
				t.shift[i] = i < 48 ? i % 8 - 8 : i < 54 ? -9 : -2;
			}
			return t;
		}();
		const auto ends = _mm512_mask_compress_epi8(_mm512_set1_epi8(-1), spaces, _mm512_load_si512(layout.index));
		const auto last = _mm512_permutexvar_epi8(_mm512_load_si512(layout.last), ends);
		const auto prev = _mm512_permutexvar_epi8(_mm512_load_si512(layout.prev), ends);
		const auto order = _mm512_add_epi8(last, _mm512_load_si512(layout.shift));
		mismatch |= _mm512_cmpgt_epu8_mask(_mm512_sub_epi8(order, prev), _mm512_set1_epi8(8)) & (63ULL << 54);
		return _mm512_maskz_permutexvar_epi8(_mm512_cmpgt_epi8_mask(order, prev), order, _mm512_sub_epi8(bytes, _mm512_set1_epi8('0')));
	}
#endif
	template <bool Flexible>
	[[gnu::always_inline]] static __m256i six(const char *&p, std::uint64_t &mismatch) {
		const auto bytes = _mm512_loadu_si512(p);
		const auto spaces = _mm512_cmplt_epi8_mask(bytes, _mm512_set1_epi8('0'));
		const auto end = _pdep_u64(32, spaces);
		const auto mask = (end ^ (end - 1)) & spaces;
		const auto &entry = table_six[slot_six(mask)];
		p += std::countr_zero(end) + 1;
		__m512i z;
#if defined(__AVX512VBMI2__)
		if (Flexible || entry.key != mask) [[unlikely]] z = varied_six(bytes, spaces, mismatch);
		else
#else
		mismatch |= entry.key ^ mask;
#endif
			z = _mm512_permutexvar_epi8(_mm512_load_si512(&entry), _mm512_subs_epu8(bytes, _mm512_set1_epi8('0')));
		const auto pairs = _mm512_maddubs_epi16(z, _mm512_set1_epi16(0x010a));
		const auto groups = _mm512_madd_epi16(pairs, _mm512_set1_epi32(0x00010064));
		const auto low = _mm256_madd_epi16(_mm512_cvtepi32_epi16(groups), _mm256_set1_epi32(0x00012710));
		const auto high = _mm256_cvtepu8_epi32(_mm512_extracti32x4_epi32(z, 3));
		return _mm256_add_epi32(low, _mm256_mullo_epi32(high, _mm256_set1_epi32(100000000)));
	}
	template <bool Flexible>
	[[gnu::always_inline]] static bool decode(const char *&s, const char *&t, unsigned *x, unsigned *y) {
		std::uint64_t mismatch = 0;
		const auto u = six<Flexible>(s, mismatch), v = six<Flexible>(t, mismatch);
		if (mismatch) return false;
		_mm256_mask_storeu_epi32(x, 63, u);
		_mm256_mask_storeu_epi32(y, 63, v);
		return true;
	}
#else
	static constexpr int batch = 4;
	[[gnu::always_inline]] static __m256 four(const char *&p, std::uint64_t &mismatch) {
		const auto a = digits(p), b = digits(p + 8);
		const unsigned high = separators(b);
		const auto mask = separators(a) | (std::uint64_t(high) << 8);
		const auto i = slot(high);
		mismatch |= table.keys[i] ^ mask;
		p = p + 40 - std::countl_zero(high);
		return halves(a, b, table.controls[i]);
	}
	template <bool Flexible>
	[[gnu::always_inline]] static bool decode(const char *&s, const char *&t, unsigned *x, unsigned *y) {
		std::uint64_t mismatch = 0;
		const auto v = join(four(s, mismatch), four(t, mismatch));
		if (mismatch) return false;
		_mm_storeu_si128(reinterpret_cast<__m128i *>(x), _mm256_castsi256_si128(v));
		_mm_storeu_si128(reinterpret_cast<__m128i *>(y), _mm256_extracti128_si256(v, 1));
		return true;
	}
#endif
	static constexpr std::size_t min_count = batch == 6 ? 256 : 1024;
	static bool enough(std::size_t count, std::ptrdiff_t bytes) {
		return count >= min_count && bytes >= (batch == 6 ? 384 : 1088);
	}
	template <bool Flexible>
	[[gnu::always_inline]] static bool pair(const char *&a, const char *&b, unsigned *x, unsigned *y, unsigned &fails) {
		const char *s = a, *t = b;
		if (!decode<Flexible>(s, t, x, y)) [[unlikely]] {
			if (!fails) return false;
			--fails;
			bool bad = false;
			for (int k = 0; k < batch; ++k) {
				x[k] = BulkInput::one(a, bad);
				y[k] = BulkInput::one(b, bad);
			}
			return !bad;
		}
		a = s;
		b = t;
		return true;
	}
	template <bool Flexible>
	[[gnu::noinline]] static void varied(const char *&p, const char *limit, unsigned *&out, std::size_t &count) {
		constexpr std::size_t stream = 32768;
		alignas(32) unsigned scratch[3][stream / 2 + 32];
		while (enough(count, limit - p)) {
			const auto cap = Flexible || batch == 4 ? (count - 64) / 2 : 2 * (count - 64);
			const auto len = std::min({stream, cap, std::size_t(limit - p - 128) / 4});
			const char *cur[4] = {p}, *end[4];
			unsigned *dst[4] = {out, scratch[0], scratch[1], scratch[2]};
			for (int i = 0; i < 4; ++i) {
				end[i] = BulkInput::after_separator(p + (i + 1) * len);
				if (!end[i]) return;
				if (i != 3) cur[i + 1] = end[i];
			}
			unsigned done = 0, fails = len / 512 + 4;
			for (;;) {
				auto left = end[0] - cur[0];
				for (int i = 1; i < 4; ++i) left = std::min(left, end[i] - cur[i]);
				if (left < 11 * batch) break;
				for (auto steps = left / (11 * batch); steps; --steps, done += batch) {
					if (!pair<Flexible>(cur[0], cur[1], dst[0] + done, dst[1] + done, fails)) return;
					if (!pair<Flexible>(cur[2], cur[3], dst[2] + done, dst[3] + done, fails)) return;
				}
			}
			bool bad = false;
			unsigned total = 0;
			for (int i = 0; i < 4; ++i) {
				unsigned n = done;
				while (cur[i] < end[i] && !bad) dst[i][n++] = BulkInput::one(cur[i], bad);
				if (bad || cur[i] != end[i] || total + n > count) return;
				if (i) std::memcpy(out + total, dst[i], n * sizeof(unsigned));
				total += n;
			}
			count -= total;
			out += total;
			p = end[3];
		}
	}
	static std::size_t read(const char *&p, const char *limit, unsigned *out, std::size_t count) {
		while (p != limit && static_cast<unsigned char>(*p) <= ' ') ++p;
		while (count >= 8 && limit - p >= 80 && nine(p, out)) p += 80, out += 8, count -= 8;
		while (count >= 16 && limit - p >= 32 && one(p, out)) p += 32, out += 16, count -= 16;
		if (enough(count, limit - p)) {
#if defined(__AVX512VBMI__) && defined(__AVX512VL__) && defined(__AVX512BW__) && defined(__BMI2__) && defined(__AVX512VBMI2__)
			if (mixed(p, limit, count)) varied<true>(p, limit, out, count);
			else
#endif
				varied<false>(p, limit, out, count);
		}
		return count;
	}
};
#pragma GCC pop_options

class ResidueInput {
	friend struct U64Parser;
	friend struct QueryParser;
	friend struct SmallInput;
	std::optional<FastInput> fallback;
	const char *p = "", *end = p;
	void *mapping = MAP_FAILED;
	std::size_t size = 0, discarded = 0;

public:
	explicit ResidueInput(FILE *file = stdin, std::size_t populate_limit = 1u << 24) {
		struct stat st;
		const auto offset = ftello(file);
		const int fd = fileno(file);
		if (__builtin_cpu_supports("avx2") && fd >= 0 && offset >= 0 && !fstat(fd, &st) && S_ISREG(st.st_mode) && st.st_size > offset) {
			size = st.st_size;
			const int flags = offset == 0 && size <= populate_limit ? MAP_PRIVATE | MAP_POPULATE : MAP_PRIVATE;
			mapping = mmap(nullptr, size, PROT_READ, flags, fd, 0);
			if (mapping != MAP_FAILED) {
				p = static_cast<const char *>(mapping) + offset;
				end = static_cast<const char *>(mapping) + size;
				return;
			}
		}
		fallback.emplace(file);
	}
	void discard_read_pages() {
		if (mapping == MAP_FAILED) return;
		long page = sysconf(_SC_PAGESIZE);
		if (page <= 0) return;
		auto *base = static_cast<char *>(mapping);
		const auto done = std::size_t((p - base) / page * page);
		if (done > discarded) {
			if (!discarded) static_cast<void>(madvise(base, size, MADV_SEQUENTIAL));
			static_cast<void>(madvise(base + discarded, done - discarded, MADV_DONTNEED));
			discarded = done;
		}
	}
	~ResidueInput() {
		if (mapping != MAP_FAILED) munmap(mapping, size);
	}
	template<class T>
	bool read(T &value) {
		if (fallback) return fallback->read(value);
		while (p != end && static_cast<unsigned char>(*p) <= ' ') ++p;
		auto r = std::from_chars(p, end, value);
		p = r.ptr;
		return r.ec == std::errc{};
	}
	friend void read_unsigned(ResidueInput &input, std::span<unsigned> values) {
		if (!input.fallback) {
			const auto left = ResidueParser::read(input.p, input.end, values.data(), values.size());
			values = values.last(left);
			if (left < ResidueParser::min_count) {
				for (auto &v : values) input.read(v);
				return;
			}
			input.fallback.emplace(std::string_view(input.p, input.end - input.p));
		}
		::read_unsigned(*input.fallback, values);
	}
};
#else
using ResidueInput = FastInput;
#endif
}

#line 1 "components/fast_io_residues.hpp"



#line 1 "components/fps_write.hpp"



#line 1 "math/mint.hpp"


#line 5 "math/mint.hpp"
#include <istream>
#include <ostream>
#line 8 "math/mint.hpp"

namespace mint_detail {
template <class I>
constexpr bool mint_integral = std::is_integral_v<I>
#if defined(__SIZEOF_INT128__)
							   || std::is_same_v<I, __int128> || std::is_same_v<I, unsigned __int128>
#endif
	;
struct [[gnu::warn_unused]] Mint {
	using mint = Mint;
	unsigned v = 0;
	[[nodiscard]] static constexpr unsigned mod() { return 998244353; }
	[[nodiscard]] static unsigned reduce(unsigned long long x) {
		return (x + (unsigned long long)(unsigned(x) * 998244351u) * mod()) >> 32;
	}
	Mint() = default;
	template <class I, std::enable_if_t<mint_integral<I>, int> = 0>
	Mint(I x) {
		long long r = x % (long long)mod();
		if (r < 0) r += mod();
		v = reduce((unsigned long long)r * 932051910);
	}
	[[nodiscard]] static Mint raw(unsigned x) {
		return word(reduce((unsigned long long)x * 932051910));
	}
	[[nodiscard]] static Mint word(unsigned x) {
		Mint a;
		a.v = x;
		return a;
	}
	[[nodiscard]] unsigned val() const {
		unsigned r = reduce(v);
		return r < mod() ? r : r - mod();
	}
	friend std::istream &operator>>(std::istream &is, Mint &x) {
		long long value;
		if (is >> value) x = Mint(value);
		return is;
	}
	friend std::ostream &operator<<(std::ostream &os, const Mint &x) {
		return os << x.val();
	}
	Mint &operator+=(Mint b) {
		v += b.v;
		if (v >= 2 * mod()) v -= 2 * mod();
		return *this;
	}
	Mint &operator-=(Mint b) {
		v -= b.v;
		if (v >> 31) v += 2 * mod();
		return *this;
	}
	Mint &operator*=(Mint b) {
		v = reduce((unsigned long long)v * b.v);
		return *this;
	}
	Mint &operator/=(Mint b) { return *this *= b.inv(); }
	Mint &operator++() { return *this += 1; }
	Mint &operator--() { return *this -= 1; }
	Mint operator++(int) {
		Mint a = *this;
		++*this;
		return a;
	}
	Mint operator--(int) {
		Mint a = *this;
		--*this;
		return a;
	}
	[[nodiscard]] Mint operator+() const { return *this; }
	[[nodiscard]] Mint operator-() const { return word(v ? 2 * mod() - v : 0); }
	[[nodiscard]] Mint operator+(Mint b) const { return Mint(*this) += b; }
	[[nodiscard]] Mint operator-(Mint b) const { return Mint(*this) -= b; }
	[[nodiscard]] Mint operator*(Mint b) const { return Mint(*this) *= b; }
	[[nodiscard]] Mint operator/(Mint b) const { return Mint(*this) /= b; }
	[[nodiscard]] bool operator==(Mint b) const { return (v < mod() ? v : v - mod()) == (b.v < mod() ? b.v : b.v - mod()); }
	[[nodiscard]] bool operator!=(Mint b) const { return !(*this == b); }
	template <class I, std::enable_if_t<mint_integral<I>, int> = 0>
	[[nodiscard]] friend Mint operator+(I a, Mint b) { return Mint(a) + b; }
	template <class I, std::enable_if_t<mint_integral<I>, int> = 0>
	[[nodiscard]] friend Mint operator-(I a, Mint b) { return Mint(a) - b; }
	template <class I, std::enable_if_t<mint_integral<I>, int> = 0>
	[[nodiscard]] friend Mint operator*(I a, Mint b) { return Mint(a) * b; }
	template <class I, std::enable_if_t<mint_integral<I>, int> = 0>
	[[nodiscard]] friend Mint operator/(I a, Mint b) { return Mint(a) / b; }
	template <class I, std::enable_if_t<mint_integral<I>, int> = 0>
	[[nodiscard]] friend bool operator==(I a, Mint b) { return Mint(a) == b; }
	template <class I, std::enable_if_t<mint_integral<I>, int> = 0>
	[[nodiscard]] friend bool operator!=(I a, Mint b) { return Mint(a) != b; }
	[[nodiscard]] Mint pow(long long n) const {
		if (!n) return 1;
		unsigned long long k = n;
		Mint r(1), a = *this;
		if (n < 0) a = inv(), k = -k;
		for (; k > 1; k >>= 1, a *= a)
			if (k & 1) r *= a;
		return r * a;
	}
#if CP_GCC_X86
	[[gnu::optimize("O3")]]
#endif
	[[nodiscard, gnu::noinline]] Mint inv() const {
		assert(*this != Mint(0));
		Mint a2 = *this * *this, a3 = a2 * *this;
		Mint a7 = a3 * a3 * *this;
		Mint a31 = a7;
		for (int i = 0; i < 2; ++i) a31 *= a31;
		a31 *= a3;
		Mint r = a7;
		for (int i = 0; i < 3; ++i) r *= r;
		r *= a3;
		r *= r;
		for (int j = 0; j < 4; ++j) {
			for (int i = 0; i < 5; ++i) r *= r;
			r *= a31;
		}
		for (int i = 0; i < 3; ++i) r *= r;
		return r * a7;
	}
};
} // namespace mint_detail

using mint = mint_detail::Mint;
using fps_mint = mint;


#line 11 "components/fps_write.hpp"

#if CP_GCC_LINUX64
#include <immintrin.h>
#pragma GCC push_options
_Pragma("GCC target(\"avx2\")")
#pragma GCC optimize("O3")
namespace fps_io_fields {

namespace detail {

struct alignas(32) Lanes {
	std::uint32_t lane[8];
};

constexpr Lanes splat(std::uint32_t x) { return {{x, x, x, x, x, x, x, x}}; }
constexpr Lanes all16(std::uint32_t x) { return splat(x * 0x10001); }

constexpr int Z = 0x80;

constexpr Lanes shuffle(const int (&b)[16]) {
	Lanes t{};
	for (int i = 0; i < 32; ++i) t.lane[i / 4] |= std::uint32_t(b[i % 16] & 0xFF) << 8 * (i % 4);
	return t;
}

struct Constants {
	Lanes div10 = splat(429496730);
	Lanes div10e5 = splat(1407374884);
	Lanes pack = splat(1 - 10000 * 65536u);
	Lanes ten = splat(10);
	Lanes tail = splat(' ' << 8 | '0');
	Lanes by100 = all16(5243), hundred = all16(100);
	Lanes by10 = all16(6554);
	Lanes tens_out = all16(2559);
	Lanes ones = splat(~0u), zero = splat(0x30303030), space = splat(0x20202020);

	Lanes chunk0[2] = {shuffle({0, 1, 2, 3, 4, 5, 6, 7, Z, Z, 8, 9, 10, 11, 12, 13}),
					shuffle({Z, Z, Z, Z, Z, Z, Z, Z, 0, 1, Z, Z, Z, Z, Z, Z})};
	Lanes chunk1[3] = {shuffle({14, 15, Z, Z, Z, Z, Z, Z, Z, Z, Z, Z, Z, Z, Z, Z}),
					shuffle({Z, Z, 4, 5, Z, Z, Z, Z, Z, Z, Z, Z, 8, 9, Z, Z}),
					shuffle({Z, Z, Z, Z, 0, 1, 2, 3, 4, 5, 6, 7, Z, Z, 8, 9})};
	Lanes chunk2[3] = {shuffle({10, 11, 12, 13, 14, 15, Z, Z, Z, Z, Z, Z, Z, Z, Z, Z}),
					shuffle({Z, Z, Z, Z, Z, Z, 12, 13, Z, Z, Z, Z, Z, Z, Z, Z}),
					shuffle({Z, Z, Z, Z, Z, Z, Z, Z, 0, 1, 2, 3, 4, 5, 6, 7})};
	Lanes chunk3[3] = {shuffle({0, 1, Z, Z, Z, Z, Z, Z, Z, Z, 4, 5, Z, Z, Z, Z}),
					shuffle({Z, Z, 8, 9, 10, 11, 12, 13, 14, 15, Z, Z, Z, Z, Z, Z}),
					shuffle({Z, Z, Z, Z, Z, Z, Z, Z, Z, Z, Z, Z, 0, 1, 2, 3})};
	Lanes chunk4[2] = {shuffle({4, 5, 6, 7, Z, Z, 8, 9, 10, 11, 12, 13, 14, 15, Z, Z}),
					shuffle({Z, Z, Z, Z, 8, 9, Z, Z, Z, Z, Z, Z, Z, Z, 12, 13})};
};

inline constexpr Constants kConstants{};

[[gnu::always_inline]] inline __m256i load(const Lanes& l) {
	return _mm256_load_si256(reinterpret_cast<const __m256i*>(&l));
}

[[gnu::always_inline]] inline __m256i shuffle(__m256i x, const Lanes& control) {
	return _mm256_shuffle_epi8(x, load(control));
}

struct Divided {
	__m256i halves, tail;
};

[[gnu::always_inline]] inline Divided divide(__m256i v, __m256i odd, const Constants& k) {
	const __m256i w = _mm256_blend_epi32(_mm256_srli_epi64(_mm256_mul_epu32(v, load(k.div10)), 32),
										_mm256_mul_epu32(odd, load(k.div10)), 0xAA);
	const __m256i h = _mm256_blend_epi32(_mm256_srli_epi64(_mm256_mul_epu32(v, load(k.div10e5)), 47),
										_mm256_srli_epi64(_mm256_mul_epu32(odd, load(k.div10e5)), 15), 0xAA);
	const __m256i halves = _mm256_add_epi32(_mm256_slli_epi32(w, 16), _mm256_mullo_epi32(h, load(k.pack)));
	const __m256i tail = _mm256_sub_epi32(_mm256_add_epi32(v, load(k.tail)), _mm256_mullo_epi32(w, load(k.ten)));
	return {halves, tail};
}

[[gnu::always_inline]] inline __m256i two_digits(__m256i z, const Constants& k) {
	const __m256i tens = _mm256_mulhi_epu16(z, load(k.by10));
	return _mm256_sub_epi16(_mm256_slli_epi16(z, 8), _mm256_mullo_epi16(tens, load(k.tens_out)));
}

[[gnu::always_inline]] inline __m256i text(__m256i digits, const Constants& k) {
	const __m256i upto = _mm256_xor_si256(digits, _mm256_add_epi64(digits, load(k.ones)));
	return _mm256_blendv_epi8(_mm256_or_si256(digits, load(k.zero)), load(k.space), upto);
}

[[gnu::always_inline]] inline void digits(const Divided& d, __m256i& lo, __m256i& hi, const Constants& k) {
	const __m256i hundreds = _mm256_srli_epi16(_mm256_mulhi_epu16(d.halves, load(k.by100)), 3);
	const __m256i rest = _mm256_sub_epi16(d.halves, _mm256_mullo_epi16(hundreds, load(k.hundred)));
	lo = text(two_digits(_mm256_unpacklo_epi16(hundreds, rest), k), k);
	hi = text(two_digits(_mm256_unpackhi_epi16(hundreds, rest), k), k);
}

[[gnu::always_inline]] inline void store(char* p, const Divided& lo, const Divided& hi, const Constants& k) {
	__m256i d01, d23, d45, d67;
	const auto either = [&](__m256i a, __m256i b) __attribute__((target("avx2"))) { return _mm256_or_si256(a, b); };
	digits(lo, d01, d23, k);
	digits(hi, d45, d67, k);
	const __m256i c0 = either(shuffle(d01, k.chunk0[0]), shuffle(lo.tail, k.chunk0[1]));
	const __m256i c1 = either(either(shuffle(d01, k.chunk1[0]), shuffle(lo.tail, k.chunk1[1])), shuffle(d23, k.chunk1[2]));
	const __m256i c2 = either(either(shuffle(d23, k.chunk2[0]), shuffle(lo.tail, k.chunk2[1])), shuffle(d45, k.chunk2[2]));
	const __m256i c3 = either(either(shuffle(hi.tail, k.chunk3[0]), shuffle(d45, k.chunk3[1])), shuffle(d67, k.chunk3[2]));
	const __m256i c4 = either(shuffle(d67, k.chunk4[0]), shuffle(hi.tail, k.chunk4[1]));

	const auto whole = [p](int c, __m256i chunk) __attribute__((target("avx2"))) { _mm256_storeu_si256(reinterpret_cast<__m256i*>(p + 64 + 16 * c), chunk); };
	const auto low = [p](int c, __m256i chunk) __attribute__((target("avx2"))) { _mm_store_si128(reinterpret_cast<__m128i*>(p + 16 * c), _mm256_castsi256_si128(chunk)); };
	whole(4, c4), whole(3, c3), whole(2, c2), whole(1, c1), whole(0, c0);
	low(0, c0), low(1, c1), low(2, c2), low(3, c3), low(4, c4);
}

[[gnu::always_inline]] inline void divide16(const std::uint32_t* x, Divided& lo, Divided& hi, const Constants& k) {
	const auto at = [x](int i) __attribute__((target("avx2"))) { return _mm256_loadu_si256(reinterpret_cast<const __m256i*>(x + i)); };
	const auto both = [x](int i) __attribute__((target("avx2"))) { return _mm256_broadcastsi128_si256(_mm_loadu_si128(reinterpret_cast<const __m128i*>(x + i))); };
	const __m256i l = _mm256_blend_epi32(at(0), both(8), 0xF0), h = _mm256_blend_epi32(at(8), both(4), 0x0F);
	lo = divide(l, _mm256_srli_epi64(l, 32), k);
	hi = divide(h, _mm256_srli_epi64(h, 32), k);
}

inline void format(char* p, const std::uint32_t* x, std::size_t count, const Constants& k) {
	Divided dl, dh;
	divide16(x, dl, dh, k);
	for (std::size_t i = 16; i < count; i += 16, p += 160) {
		Divided nl, nh;
		divide16(x + i, nl, nh, k);
		store(p, dl, dh, k);
		dl = nl, dh = nh;
	}
	store(p, dl, dh, k);
}

}

inline constexpr std::size_t kBlock = 25600;
inline constexpr std::size_t kTextBytes = 10 * kBlock;

}

namespace fps_detail {
[[gnu::always_inline]] inline __m256i io_values(__m256i x) {
	const auto p = _mm256_set1_epi32(mint::mod());
	const auto q = _mm256_mullo_epi32(x, _mm256_set1_epi32(-998244351));
	const auto even = _mm256_srli_epi64(_mm256_mul_epu32(q, p), 32);
	const auto odd = _mm256_mul_epu32(_mm256_srli_epi64(q, 32), p);
	const auto value = _mm256_sub_epi32(p, _mm256_blend_epi32(even, odd, 0xaa));
	return _mm256_min_epu32(value, _mm256_sub_epi32(value, p));
}

template <class T>
inline void write_coefficients_native(FastOutput &output, const T *in, std::size_t n) {
	alignas(32) unsigned converted[fps_io_fields::kBlock];
	alignas(32) char text[256000];
	const auto &k = fps_io_fields::detail::kConstants;
	for (std::size_t i = 0; i < n; i += 25600) {
		const auto count = std::min<std::size_t>(25600, n - i), full = count / 16 * 16;
		char *end = text;
		static constexpr char zeros[] = "0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 ";
		const auto empty = [&]() __attribute__((target("avx2"))) {
			std::size_t at = 0;
			const auto p = _mm256_set1_epi32(mint::mod());
			for (; at + 8 <= count; at += 8) {
				__m256i x;
				std::memcpy(&x, in + i + at, sizeof(x));
				x = _mm256_min_epu32(x, _mm256_sub_epi32(x, p));
				if (!_mm256_testz_si256(x, x)) return false;
			}
			for (; at < count; ++at) if (in[i + at] != T(0)) return false;
			return true;
		};
		if (empty()) {
			for (std::size_t at = 0; at < count; at += 16) std::memcpy(text + 2 * at, zeros, 32);
			end += 2 * count;
		} else {
			const unsigned *values;
			if constexpr (std::is_same_v<T, unsigned>) values = in + i;
			else {
				values = converted;
				std::size_t j = 0;
				for (; j + 8 <= count; j += 8) {
					alignas(32) unsigned words[8];
					std::memcpy(words, in + i + j, sizeof(words));
					_mm256_storeu_si256(reinterpret_cast<__m256i *>(converted + j), io_values(_mm256_load_si256(reinterpret_cast<const __m256i *>(words))));
				}
				for (; j < count; ++j) converted[j] = in[i + j].val();
			}
			auto zero = [&](std::size_t at) __attribute__((target("avx2"))) {
				auto x = _mm256_or_si256(_mm256_loadu_si256(reinterpret_cast<const __m256i *>(values + at)), _mm256_loadu_si256(reinterpret_cast<const __m256i *>(values + at + 8)));
				return _mm256_testz_si256(x, x);
			};
			std::size_t at = 0;
			while (at < full) {
				if (zero(at)) { std::memcpy(end, zeros, 32); end += 32; at += 16; }
				else {
					const auto first = at;
					do at += 16; while (at < full && !zero(at));
					fps_io_fields::detail::format(end, values + first, at - first, k);
					end += 10 * (at - first);
				}
			}
			if (full < count) {
				alignas(32) unsigned rest[16] = {};
				alignas(16) char last[160];
				std::copy_n(values + full, count - full, rest);
				bool empty = true;
				for (auto x : rest) empty &= x == 0;
				if (empty) { std::memcpy(end, zeros, 2 * (count - full)); end += 2 * (count - full); }
				else {
					fps_io_fields::detail::format(last, rest, 16, k);
					std::memcpy(end, last, 10 * (count - full));
					end += 10 * (count - full);
				}
			}
		}
		if (i + count == n) end[-1] = '\n';
		fast_io_detail::BulkOutput::write(output, std::string_view(text, end - text));
	}
	if (!n) output.write('\n');
}
}
#pragma GCC pop_options
#endif

namespace fps_detail {
inline void write_coefficients(FastOutput &output, const mint *in, std::size_t n) {
#if CP_GCC_LINUX64
	if (__builtin_cpu_supports("avx2")) return write_coefficients_native(output, in, n);
#endif
	for (std::size_t i = 0; i < n; ++i) { output.write(in[i].val()); output.write(' '); }
	output.write('\n');
}
}

#line 6 "components/fast_io_residues.hpp"

namespace fast_io_detail {
#if CP_GCC_LINUX64
#pragma GCC push_options
_Pragma("GCC target(\"avx2\")")
#pragma GCC optimize("O3")
template <std::size_t block = fps_io_fields::kBlock>
inline void write_fields(FastOutput &output, std::span<const unsigned> values) {
	static_assert(block > 0);
	alignas(32) char text[11 * block];
	while (!values.empty()) {
		const auto n = std::min(values.size(), block);
		const auto *p = values.data();
		unsigned largest = 0;
		for (std::size_t i = 0; i < n; ++i) largest = std::max(largest, p[i]);
		char *end = text;
		std::size_t i = 0;
		if (largest < 10) {
			for (; i < n; ++i) text[i * 2] = char('0' + p[i]), text[i * 2 + 1] = ' ';
			end += 2 * n;
		} else if (largest < 1000000000 && n >= 16) {
			i = n / 16 * 16;
			fps_io_fields::detail::format(end, p, i, fps_io_fields::detail::kConstants);
			end += 10 * i;
		}
		for (; i < n; ++i) {
			end = BulkOutput::number(end, p[i]);
			*end++ = ' ';
		}
		values = values.subspan(n);
		if (values.empty()) end[-1] = '\n';
		BulkOutput::write(output, {text, std::size_t(end - text)});
	}
}
#pragma GCC pop_options
#endif
inline void write_residues(FastOutput &output, std::span<const unsigned> values) {
#if CP_GCC_LINUX64
	if (values.size() >= 64 && __builtin_cpu_supports("avx2")) {
		if (values.size() <= 1024) return write_fields<1024>(output, values);
		return write_fields(output, values);
	}
#endif
	for (std::size_t i = 0; i < values.size(); ++i) {
		output.write(values[i]);
		output.write(i + 1 == values.size() ? '\n' : ' ');
	}
}
}

#line 1 "components/fast_io_small.hpp"



#line 5 "components/fast_io_small.hpp"

namespace fast_io_detail {
#if CP_GCC_LINUX64 && defined(__AVX2__)
#pragma GCC push_options
#pragma GCC optimize("O3")
struct SmallInput {
	static constexpr auto slot = [](unsigned mask) { return (mask * 2247955725u) >> 25; };
	static inline constexpr auto table = [] {
		struct alignas(64) Table {
			unsigned char shuffle[128][16];
			unsigned keys[128];
		};
		Table t{};
		for (auto &r : t.keys) r = ~0u;
		for (unsigned a = 1; a <= 7; ++a)
			for (unsigned b = 1; b <= 7; ++b) {
				unsigned key = (1u << a) | (1u << (a + b + 1)), i = slot(key);
				assert(t.keys[i] == ~0u);
				t.keys[i] = key;
				for (auto &x : t.shuffle[i]) x = 128;
				for (unsigned j = 0; j < a; ++j) t.shuffle[i][8 - a + j] = j;
				for (unsigned j = 0; j < b; ++j) t.shuffle[i][16 - b + j] = a + 1 + j;
			}
		return t;
	}();
	static __m128i get(const char *&p, unsigned &bad) {
		__m128i bytes = _mm_sub_epi8(_mm_loadu_si128((const __m128i *)p), _mm_set1_epi8('0'));
		unsigned mask = _mm_movemask_epi8(bytes), next = (mask & (mask - 1)) | 65536;
		unsigned key = mask ^ ((next & (next - 1)) & 65535);
		unsigned i = slot(key);
		bad |= table.keys[i] ^ key;
		p += std::countr_zero(next) + 1;
		return _mm_shuffle_epi8(bytes, _mm_load_si128((const __m128i *)table.shuffle[i]));
	}
	static __m256i block(const char *&s, const char *&t, unsigned &bad) {
		__m128i a = get(s, bad), b = get(t, bad);
		__m256i v = _mm256_set_m128i(b, a);
		return _mm256_madd_epi16(_mm256_maddubs_epi16(v, _mm256_set1_epi16(0x010a)), _mm256_set1_epi32(0x00010064));
	}
	static void read_loop(const char *&p, const char *limit, unsigned *&out, std::size_t &count) {
		constexpr std::size_t stream = 32768;
		alignas(32) unsigned scratch[3][stream / 2 + 32];
		while (count >= 512 && limit - p >= 1088) {
			auto len = std::min({stream, (count - 64) / 2, std::size_t(limit - p - 128) / 4});
			const char *cur[4] = {p}, *end[4];
			unsigned *dst[4] = {out, scratch[0], scratch[1], scratch[2]};
			for (int i = 0; i < 4; ++i) {
				end[i] = BulkInput::after_separator(p + (i + 1) * len);
				if (!end[i]) return;
				if (i != 3) cur[i + 1] = end[i];
			}
			unsigned done = 0;
			for (;;) {
				auto left = end[0] - cur[0];
				for (int i = 1; i < 4; ++i) left = std::min(left, end[i] - cur[i]);
				if (left < 17) break;
				unsigned bad = 0;
				const char *s0 = cur[0], *s1 = cur[1], *s2 = cur[2], *s3 = cur[3];
				for (auto steps = left / 17; steps; --steps, done += 2) {
					auto a = block(s0, s1, bad), b = block(s2, s3, bad);
					__m256i z = _mm256_madd_epi16(_mm256_packus_epi32(a, b), _mm256_set1_epi32(0x00012710));
					__m128i lo = _mm256_castsi256_si128(z), hi = _mm256_extracti128_si256(z, 1);
					_mm_storel_epi64((__m128i *)(dst[0] + done), lo);
					_mm_storel_epi64((__m128i *)(dst[1] + done), hi);
					_mm_storeh_pd((double *)(dst[2] + done), _mm_castsi128_pd(lo));
					_mm_storeh_pd((double *)(dst[3] + done), _mm_castsi128_pd(hi));
				}
				if (bad) return;
				cur[0] = s0;
				cur[1] = s1;
				cur[2] = s2;
				cur[3] = s3;
			}
			bool bad = false;
			unsigned total = 0;
			for (int i = 0; i < 4; ++i) {
				unsigned n = done;
				while (cur[i] < end[i] && !bad) dst[i][n++] = BulkInput::one(cur[i], bad);
				if (bad || cur[i] != end[i] || total + n > count) return;
				if (i) std::memcpy(out + total, dst[i], n * sizeof(unsigned));
				total += n;
			}
			count -= total;
			out += total;
			p = end[3];
		}
	}
	static void read(ResidueInput &in, std::span<unsigned> values) {
		if (!in.fallback) {
			auto *p = values.data();
			auto left = values.size();
			while (in.p != in.end && static_cast<unsigned char>(*in.p) <= ' ') ++in.p;
			while (left >= 16 && in.end - in.p >= 32 && ResidueParser::one(in.p, p))
				in.p += 32, p += 16, left -= 16;
			read_loop(in.p, in.end, p, left);
			if (left < 512) {
				for (unsigned j = 0; j < left; j++) in.read(p[j]);
				return;
			}
			values = values.last(left);
		}
		read_unsigned(in, values);
	}
};
#pragma GCC pop_options
#else
struct SmallInput {
	static void read(ResidueInput &in, std::span<unsigned> values) { read_unsigned(in, values); }
};
#endif
}


#line 6 "test/q_binomial_batch.test.cpp"

int main() {
	fast_io_detail::ResidueInput input;
	FastOutput output;
	unsigned t = 0, p = 0, q = 0;
	input.read(t);
	input.read(p);
	input.read(q);
	constexpr unsigned block = 16384;
	std::vector<unsigned> values(2 * block);
	std::vector<std::pair<unsigned, unsigned>> queries(block);
	QBinomialBatch binom(p, q, std::min(p - 1, 9999999u));
	while (t) {
		unsigned size = std::min(t, block);
		fast_io_detail::SmallInput::read(input, {values.data(), 2 * size});
		for (unsigned i = 0; i < size; ++i) queries[i] = {values[2 * i], values[2 * i + 1]};
		auto answers = binom.comb({queries.data(), size});
		fast_io_detail::write_residues(output, answers);
		t -= size;
	}
}
