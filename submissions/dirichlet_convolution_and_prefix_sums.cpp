#line 1 "test/dirichlet_convolution_and_prefix_sums.test.cpp"
#define PROBLEM "https://judge.yosupo.jp/problem/dirichlet_convolution_and_prefix_sums"
#define TIME_LIMIT 30
#line 1 "math/dirichlet_prefix_sums.hpp"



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


#line 1 "components/dirichlet_mint.hpp"



#line 1 "math/mint.hpp"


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


#line 5 "math/mint.hpp"
#include <istream>
#include <ostream>
#include <type_traits>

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


#line 1 "components/fps_output.hpp"



#line 1 "components/mint_arithmetic.hpp"



#line 1 "components/mint_simd.hpp"



#line 5 "components/mint_simd.hpp"
#if CP_X86
#include <immintrin.h>
#endif

namespace mint_detail {
struct SimdOps {
	typedef unsigned int U __attribute__((may_alias));
	static constexpr U mod = 998244353, twice = 2 * mod;
#if CP_X86
	static bool vectorized() {
#if defined(__AVX2__)
		return true;
#else
		static const bool available = __builtin_cpu_supports("avx2");
		return available;
#endif
	}
	using I8 = __m256i;
	[[gnu::target("avx2")]] static I8 load8(const U *a) {
		return _mm256_loadu_si256(reinterpret_cast<const I8 *>(a));
	}
	[[gnu::target("avx2")]] static void store8(U *a, I8 x) {
		_mm256_storeu_si256(reinterpret_cast<I8 *>(a), x);
	}
	__attribute__((target("avx2"), always_inline)) static inline I8 reduce8(I8 x, I8 y) {
		I8 r = _mm256_set1_epi32(998244351), p = _mm256_set1_epi32(mod);
		x = _mm256_add_epi64(x, _mm256_mul_epu32(_mm256_mul_epu32(x, r), p));
		y = _mm256_add_epi64(y, _mm256_mul_epu32(_mm256_mul_epu32(y, r), p));
		return _mm256_blend_epi32(_mm256_srli_epi64(x, 32), y, 0xaa);
	}
	[[gnu::target("avx2")]] static I8 mul8(I8 a, I8 b) {
		return reduce8(_mm256_mul_epu32(a, b), _mm256_mul_epu32(_mm256_srli_epi64(a, 32), _mm256_srli_epi64(b, 32)));
	}
	[[gnu::target("avx2")]] static I8 add8(I8 a, I8 b) {
		I8 x = _mm256_add_epi32(a, b);
		return _mm256_min_epu32(x, _mm256_sub_epi32(x, _mm256_set1_epi32(twice)));
	}
#endif
};
}


#line 5 "components/mint_arithmetic.hpp"

#if CP_GCC_X86
#pragma GCC push_options
#pragma GCC optimize("O3")
#endif

namespace mint_detail {
struct Ops : SimdOps {
	using T = mint;
	static constexpr U one = 301989884;
	static U reduce(unsigned long long x) { return T::reduce(x); }
	static U mul(U a, U b) { return reduce((unsigned long long)a * b); }
	static U add(U a, U b) {
		U c = a + b;
		return c < twice ? c : c - twice;
	}
	static U sub(U a, U b) {
		U c = a - b;
		return c < twice ? c : c + twice;
	}
	static U in(U a) { return mul(a, 932051910); }
	static U out(U a) {
		a = reduce(a);
		return a < mod ? a : a - mod;
	}
	static U quotient(U r) { return ((unsigned long long)r << 32) / mod; }
	static U fixed_mul(U a, U r, U q) {
		return a * r - U(((unsigned long long)a * q) >> 32) * mod;
	}

#if CP_X86
	__attribute__((target("avx2"))) static I8 fixed_mul8(I8 a, I8 r, I8 q) {
		I8 x = _mm256_srli_epi64(_mm256_mul_epu32(a, q), 32);
		I8 y = _mm256_mul_epu32(_mm256_srli_epi64(a, 32), q);
		I8 t = _mm256_blend_epi32(x, y, 0xaa);
		return _mm256_sub_epi32(_mm256_mullo_epi32(a, r),
								_mm256_mullo_epi32(t, _mm256_set1_epi32(mod)));
	}
	__attribute__((target("avx2"))) static I8 fixed_even8(I8 a, I8 r, I8 q) {
		I8 t = _mm256_srli_epi64(_mm256_mul_epu32(a, q), 32);
		return _mm256_sub_epi64(_mm256_mul_epu32(a, r),
								_mm256_mul_epu32(t, _mm256_set1_epi32(mod)));
	}
	__attribute__((target("avx2"))) static I8 sub8(I8 a, I8 b) {
		I8 x = _mm256_sub_epi32(a, b);
		return _mm256_min_epu32(x, _mm256_add_epi32(x, _mm256_set1_epi32(twice)));
	}

#endif
};
}

#if CP_GCC_X86
#pragma GCC pop_options
#endif


#line 5 "components/fps_output.hpp"
#include <array>
#include <cstring>
#line 8 "components/fps_output.hpp"
#include <stdexcept>
#line 11 "components/fps_output.hpp"

#if CP_GCC_LINUX64
#include <immintrin.h>
#include <sys/mman.h>
#pragma GCC push_options
_Pragma("GCC target(\"avx2\")")
#pragma GCC optimize("O3")

namespace fps_detail {

inline void prepare_fps_output(std::vector<mint> &out, std::size_t n) {
	if (n <= out.capacity()) return;
	out.reserve(n);
	if (n - out.size() < (1u << 17)) return;
	const auto first = reinterpret_cast<std::uintptr_t>(out.data() + out.size());
	const auto end = reinterpret_cast<std::uintptr_t>(out.data() + n);
	[[maybe_unused]] const auto advise = [first, end](std::uintptr_t alignment, int advice) {
		const auto lo = (first + alignment - 1) & ~(alignment - 1), hi = end & ~(alignment - 1);
		if (lo < hi) static_cast<void>(madvise(reinterpret_cast<void *>(lo), hi - lo, advice));
	};
#if defined(MADV_HUGEPAGE)
	advise(2u * 1024 * 1024, MADV_HUGEPAGE);
#endif
#if defined(MADV_POPULATE_WRITE)
	advise(4096, MADV_POPULATE_WRITE);
#endif
}

template <bool montgomery>
inline void append_fps_words(std::vector<mint> &out, const unsigned *in, std::size_t n) {
	static_assert(sizeof(mint) == sizeof(unsigned) && std::is_trivially_copyable_v<mint>);
	if (n == 0) return;
	if (n > out.max_size() - out.size()) throw std::length_error("fps output");
	prepare_fps_output(out, out.size() + n);
	std::array<mint, 64> batch;
	std::size_t i = 0;
	for (; i + 64 <= n; i += 64) {
		if constexpr (montgomery) std::memcpy(static_cast<void *>(batch.data()), in + i, sizeof(batch));
		else {
#pragma GCC unroll 8
			for (int j = 0; j < 64; j += 8) {
				const auto x = mint_detail::Ops::mul8(_mm256_loadu_si256(reinterpret_cast<const __m256i *>(in + i + j)), _mm256_set1_epi32(932051910u));
				std::memcpy(static_cast<void *>(batch.data() + j), &x, sizeof(x));
			}
		}
		out.insert(out.end(), batch.begin(), batch.end());
	}
	for (; i < n; ++i) {
		if constexpr (montgomery) out.emplace_back(mint::word(in[i]));
		else out.emplace_back(mint::raw(in[i]));
	}
}
}
#pragma GCC pop_options
#endif

#line 7 "components/dirichlet_mint.hpp"
#include <algorithm>
#include <bit>
#line 12 "components/dirichlet_mint.hpp"
#include <memory>
#line 14 "components/dirichlet_mint.hpp"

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

#line 13 "math/dirichlet_prefix_sums.hpp"

template <class T>
class DirichletPrefixSums {
	using U = std::uint64_t;
	using Table = std::vector<T>;
	FloorQuotientRange points;
	struct Pair {
		T f, g;
	};
	struct Accumulator {
		std::conditional_t<std::is_same_v<T, mint>, __uint128_t, T> sum{};
		void add(Pair a, Pair b) {
			if constexpr (std::is_same_v<T, mint>) sum += U(a.f.v) * b.g.v + U(a.g.v) * b.f.v;
			else sum += a.f * b.g + a.g * b.f;
		}
		T value() const {
			if constexpr (std::is_same_v<T, mint>) return mint::word(mint::reduce(U(sum % mint::mod())));
			else return sum;
		}
	};

	template <bool Inverse, bool Fast>
	Table compute(const Table& f, const Table& other) const {
		if (size() == 0) return {};
		const U n = max_n(), root = points.root(), large = points.large_size();
		Table result(size());
		const Table& g = Inverse ? result : other;
		T inv = T(0);
		if constexpr (Inverse) inv = T(1) / f[0];
		std::vector<Pair> weight(root + 1), prefix(root + 1);
		for (U i = 1; i <= root; ++i) {
			weight[i].f = f[i - 1] - prefix[i - 1].f;
			prefix[i].f = f[i - 1];
		}
		for (U i = 1; i <= root; ++i) {
			T b;
			if constexpr (Inverse) b = i == 1 ? inv : (T(0) - result[i - 1]) * inv;
			else b = g[i - 1] - prefix[i - 1].g;
			weight[i].g = b;
			if constexpr (Inverse) result[i - 1] = b;
			else result[i - 1] += b * weight[1].f;
			for (U k = i + i, j = 2; k <= root; k += i, ++j) result[k - 1] += b * weight[j].f;
			if (i > 1) result[i - 1] += result[i - 2];
			prefix[i].g = g[i - 1];
		}

		std::vector<U> reciprocal;
		if constexpr (Fast) {
			reciprocal.resize(root + 1);
			for (U i = 2; i <= root; ++i) reciprocal[i] = UINT64_MAX / i + 1;
		}
		auto divide = [&](U x, U i) -> U {
			if constexpr (Fast) return U((__uint128_t(x) * reciprocal[i]) >> 64);
			else return x / i;
		};

		std::vector<Accumulator> delta(large + 1);
		T running = T(0);
		for (U i = 2; i <= root; ++i) {
			const U m = n / i, r = floor_quotient_detail::square_root(m);
			if (i > r) break;
			const U end = m / (r + 1);
			if (end >= large) continue;
			const Pair a = weight[i];
			auto row = [&](U h) {
				return a.f * (prefix[h].g - prefix[i - 1].g) + a.g * (prefix[h].f - prefix[i].f);
			};
			result[size() - end] -= row(r);
			const U fixed = root / i;
			if (fixed >= i) running += row(fixed);
			else result[size() - m / i] += a.f * a.g;
			for (U j = std::max(i, fixed) + 1; j <= r; ++j) delta[divide(m, j)].add(a, weight[j]);
		}
		for (U d = large; d; --d) {
			const U x = n / d, end = std::min(floor_quotient_detail::square_root(x), x / (d + 1));
			const U first = std::min(end, large / d), k = size() - d;
			running += delta[d].value() + result[k];
			Accumulator sum;
			for (U i = 2; i <= first; ++i) {
				const U j = size() - i * d;
				sum.add(weight[i], {f[j], g[j]});
			}
			for (U i = first + 1; i <= end; ++i) sum.add(weight[i], prefix[divide(x, i)]);
			T value = running + sum.value() + f[k] * weight[1].g - prefix[end].f * prefix[end].g;
			if constexpr (Inverse) result[k] = (T(1) - value) * inv;
			else result[k] = value + g[k] * weight[1].f;
		}
		return result;
	}
	template <bool Inverse>
	Table run(const Table& f, const Table& g) const {
		assert(f.size() == size() && g.size() == size());
#if defined(__AVX2__) && defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
		if constexpr (std::is_same_v<T, mint>)
			if (max_n() != 0 && max_n() <= (U(1) << 40)) return dirichlet_detail::Products::run<Inverse>(points, f, g);
#endif
		if (max_n() <= (U(1) << 42)) return compute<Inverse, true>(f, g);
		return compute<Inverse, false>(f, g);
	}

  public:
	explicit DirichletPrefixSums(std::uint64_t n = 0) : points(n) {}
	std::uint64_t max_n() const { return points.max_n(); }
	std::size_t size() const { return points.size(); }
	FloorQuotientRange quotients() const { return points; }
	std::size_t index(std::uint64_t x) const {
		assert(x > 0 && x <= max_n() && max_n() / (max_n() / x) == x);
		return x <= points.root() ? x - 1 : size() - max_n() / x;
	}
	std::vector<T> convolution(const std::vector<T>& f, const std::vector<T>& g) const { return run<false>(f, g); }
	std::vector<T> inverse(const std::vector<T>& f) const { return run<true>(f, f); }
};


#line 1 "test/fixtures/dirichlet_io.hpp"



#line 1 "components/fast_io_residue_input.hpp"


#line 1 "components/fast_io_bulk.hpp"



#line 5 "components/fast_io_bulk.hpp"

#line 1 "components/fast_io_output.hpp"



#line 1 "components/fast_io.hpp"



#line 8 "components/fast_io.hpp"
#include <charconv>
#line 11 "components/fast_io.hpp"
#include <cstdio>
#line 15 "components/fast_io.hpp"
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


#line 8 "components/fast_io_bulk.hpp"
#include <span>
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


#line 4 "components/fast_io_residue_input.hpp"
#include <optional>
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

#line 1 "components/fast_io_output_values.hpp"



#line 8 "components/fast_io_output_values.hpp"

namespace fast_io_detail {
struct UnsignedValues {
	static char *padded8(char *out, std::uint32_t value) {
		char digits[16];
		BulkOutput::number(digits, value + 100000000);
		std::memcpy(out, digits + 1, 8);
		return out + 8;
	}
	static char *number(char *out, std::uint64_t value) {
		constexpr std::uint64_t block = 100000000;
		if (value >= block * block) {
			out = BulkOutput::small(out, std::uint32_t(value / (block * block)));
			value %= block * block;
			out = padded8(out, std::uint32_t(value / block));
			return padded8(out, std::uint32_t(value % block));
		}
		if (value >= block) {
			out = BulkOutput::number(out, std::uint32_t(value / block));
			return padded8(out, std::uint32_t(value % block));
		}
		return BulkOutput::number(out, std::uint32_t(value));
	}
	template<class UInt, class Read> struct Block {
		std::size_t base, count;
		Read &read;
		char separator, ending;
		std::size_t decimal_capacity() const { return count * (sizeof(UInt) <= 4 ? 11 : 21); }
		char *to_chars(char *out) const {
			char *p = out;
			for (std::size_t i = 0; i < count; ++i) {
				if constexpr (sizeof(UInt) <= 4) p = BulkOutput::number(p, std::uint32_t(read(base + i)));
				else p = number(p, std::uint64_t(read(base + i)));
				*p++ = separator;
			}
			p[-1] = ending;
			return p;
		}
	};
};
}

template<class UInt = std::uint64_t, class Read>
void write_unsigned_values(FastOutput &output, std::size_t count, Read read, char separator = ' ', char ending = '\n') {
	static_assert(std::is_integral_v<UInt> && std::is_unsigned_v<UInt> && sizeof(UInt) <= 8 && !std::is_same_v<UInt, bool>);
	constexpr std::size_t block = (1 << 16) / (sizeof(UInt) <= 4 ? 11 : 21);
	for (std::size_t base = 0; base < count;) {
		const auto n = std::min(count - base, block);
		output.write(fast_io_detail::UnsignedValues::Block<UInt, Read>{base, n, read, separator, base + n == count ? ending : separator});
		base += n;
	}
}


#line 1 "components/fps_write.hpp"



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

#line 14 "test/fixtures/dirichlet_io.hpp"

class DirichletInput {
	fast_io_detail::ResidueInput input;
	static constexpr std::size_t block = 1 << 17;
	alignas(64) unsigned buffer[block];
	std::size_t remaining = 0, pos = 0, end = 0;
	void refill() {
		end = std::min(remaining, block);
		read_unsigned(input, std::span<unsigned>(buffer, end));
		pos = 0;
		remaining -= end;
	}

public:
	int cases(unsigned tables) {
		int t = 0;
		input.read(t);
		if (t > 1) for (int i = 1; i <= t; ++i) remaining += 1 + tables * FloorQuotientRange(i).size();
		return t;
	}
	std::uint64_t read_size() {
		if (pos == end && remaining) refill();
		if (pos < end) return buffer[pos++];
		std::uint64_t n = 0;
		input.read(n);
		return n;
	}
	std::vector<mint> read_table(std::size_t size) {
		std::vector<mint> result;
#if CP_GCC_LINUX64 && defined(__AVX2__)
		fps_detail::prepare_fps_output(result, size);
#else
		result.resize(size);
#endif
		for (std::size_t offset = 0; offset < size;) {
			if (pos == end) {
				if (!remaining) remaining = size - offset;
				refill();
			}
			auto count = std::min(size - offset, end - pos);
#if CP_GCC_LINUX64 && defined(__AVX2__)
			fps_detail::append_fps_words<false>(result, buffer + pos, count);
#else
			for (std::size_t i = 0; i < count; ++i) result[offset + i] = mint::raw(buffer[pos + i]);
#endif
			pos += count;
			offset += count;
		}
		return result;
	}
};

inline void write_table(FastOutput &output, const std::vector<mint> &h) {
	if (h.size() < 1024)
		write_unsigned_values<unsigned>(output, h.size(), [&](std::size_t i) { return h[i].val(); });
	else fps_detail::write_coefficients(output, h.data(), h.size());
}


#line 5 "test/dirichlet_convolution_and_prefix_sums.test.cpp"

int main() {
	DirichletInput reader;
	FastOutput output;
	int t = reader.cases(2);
	while (t--) {
		auto n = reader.read_size();
		DirichletPrefixSums<mint> sums(n);
		auto f = reader.read_table(sums.size());
		auto g = reader.read_table(sums.size());
		const auto h = sums.convolution(f, g);
		write_table(output, h);
	}
}
