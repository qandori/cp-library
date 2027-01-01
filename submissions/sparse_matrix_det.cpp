#line 1 "test/sparse_matrix_det.test.cpp"
#define PROBLEM "https://judge.yosupo.jp/problem/sparse_matrix_det"
#line 1 "math/sparse_matrix_det.hpp"



#line 1 "math/sparse_matrix.hpp"



#include <algorithm>
#line 1 "components/assert.hpp"



#include <cassert>
#ifndef assert
// oj-bundle may omit a repeated <cassert>.
#include <assert.h>
#endif


#line 6 "math/sparse_matrix.hpp"
#include <cstddef>
#include <limits>
#include <numeric>
#include <span>
#include <tuple>
#include <utility>
#include <vector>

template <class T>
class [[nodiscard, gnu::warn_unused]] SparseMatrix {
	using Entry = std::pair<int, T>;
	int h = 0, w = 0;
	std::vector<int> offset{0};
	std::vector<Entry> entries;

  public:
	using value_type = T;
	using Triplet = std::tuple<int, int, T>;

	SparseMatrix() = default;
	explicit SparseMatrix(int n) : SparseMatrix(n, n) {}
	SparseMatrix(int rows, int cols, const std::vector<Triplet> &values = {}) : h(rows), w(cols) {
		assert(h >= 0 && w >= 0 && values.size() <= std::size_t(std::numeric_limits<int>::max()));
		offset.resize(std::size_t(h) + 1);
		if (values.empty()) return;
		std::vector<int> count(w), by_col(values.size()), order(values.size());
		for (const auto &[i, j, x] : values) {
			assert(0 <= i && i < h && 0 <= j && j < w);
			++offset[i + 1];
			++count[j];
		}
		std::partial_sum(count.begin(), count.end(), count.begin());
		std::partial_sum(offset.begin(), offset.end(), offset.begin());
		for (int k = int(values.size()); k-- > 0;) by_col[--count[std::get<1>(values[k])]] = k;
		auto cursor = offset;
		for (int k : by_col) order[cursor[std::get<0>(values[k])]++] = k;
		for (int i = 0; i < h; ++i) {
			int k = offset[i];
			offset[i] = int(entries.size());
			while (k < offset[i + 1]) {
				int j = std::get<1>(values[order[k]]);
				T v = std::get<2>(values[order[k++]]);
				while (k < offset[i + 1] && std::get<1>(values[order[k]]) == j) v += std::get<2>(values[order[k++]]);
				if (v != T(0)) entries.emplace_back(j, v);
			}
		}
		offset[h] = int(entries.size());
	}
	int rows() const { return h; }
	int cols() const { return w; }
	bool empty() const { return !h || !w; }
	int nnz() const { return int(entries.size()); }
	std::span<const Entry> operator[](int i) const {
		assert(0 <= i && i < h);
		return std::span<const Entry>(entries).subspan(offset[i], offset[i + 1] - offset[i]);
	}
	[[nodiscard]] T operator()(int i, int j) const {
		assert(0 <= j && j < w);
		auto row = (*this)[i];
		auto it = std::lower_bound(row.begin(), row.end(), j, [](const Entry &e, int col) { return e.first < col; });
		return it != row.end() && it->first == j ? it->second : T(0);
	}
	[[nodiscard]] SparseMatrix transpose() const {
		SparseMatrix result(w, h);
		for (const auto &[j, x] : entries) ++result.offset[j + 1];
		std::partial_sum(result.offset.begin(), result.offset.end(), result.offset.begin());
		auto cursor = result.offset;
		result.entries.resize(entries.size());
		for (int i = 0; i < h; ++i) for (const auto &[j, x] : (*this)[i])
			result.entries[cursor[j]++] = {i, x};
		return result;
	}
	[[nodiscard]] std::vector<T> operator*(const std::vector<T> &x) const {
		assert(x.size() == std::size_t(w));
		std::vector<T> y(h, T(0));
		for (int i = 0; i < h; ++i) for (const auto &[j, v] : (*this)[i]) y[i] += v * x[j];
		return y;
	}
	[[nodiscard]] std::vector<T> multiply_transpose(const std::vector<T> &x) const {
		assert(x.size() == std::size_t(h));
		std::vector<T> y(w, T(0));
		for (int i = 0; i < h; ++i) for (const auto &[j, v] : (*this)[i]) y[j] += v * x[i];
		return y;
	}
};


#line 1 "components/matrix_base_arithmetic.hpp"



#line 1 "components/field_base.hpp"



#include <cmath>
#include <type_traits>

namespace field_detail {
template <class T>
struct Field {
	using V = T;
	static T add(T a, T b) { return a + b; }
	static T mul(T a, T b) { return a * b; }
	static T neg(T a) { return -a; }
	static T inv(T a) { return T(1) / a; }
	static bool zero(T a, long double eps) {
		if constexpr (std::is_floating_point_v<T>) return std::abs(a) <= eps;
		else { (void)eps; return a == T(0); }
	}
	static bool better(T a, T b) {
		if constexpr (std::is_floating_point_v<T>) return std::abs(a) > std::abs(b);
		else { (void)a; (void)b; return false; }
	}
	static T dot(const T *a, const T *b, int n) {
		T result = 0;
		for (int i = 0; i < n; ++i) result += a[i] * b[i];
		return result;
	}
	static void scale(T *a, int n, T x) { for (int i = 0; i < n; ++i) a[i] *= x; }
	static void axpy(T *a, const T *b, int n, T x) { for (int i = 0; i < n; ++i) a[i] += x * b[i]; }
};

}


#line 8 "components/matrix_base_arithmetic.hpp"
#include <cstdint>
#line 13 "components/matrix_base_arithmetic.hpp"

namespace mint_detail { struct Mint; }
namespace matrix_detail {
using std::min, std::int64_t, std::size_t, std::vector, std::int32_t, std::uint32_t, std::uint64_t;

template <class T>
inline constexpr bool integer = std::is_integral_v<T> || std::is_same_v<T, __int128_t> || std::is_same_v<T, __uint128_t>;

using field_detail::Field;

template <class Ops>
struct Elimination {
	vector<int> pivots;
	typename Ops::V determinant = 1;
};

template <class Ops, bool exact = false>
Elimination<Ops> eliminate(vector<typename Ops::V> &a, int h, int stride, int columns, bool reduced, long double eps) {
	using V = typename Ops::V;
	Elimination<Ops> result;
	result.pivots.reserve(min(h, columns));
	int rank = 0;
	for (int col = 0; col < columns && rank < h; ++col) {
		int p = -1;
		for (int i = rank; i < h; ++i) {
			V x = a[size_t(i) * stride + col];
			if (!Ops::zero(x, eps) && (p < 0 || Ops::better(x, a[size_t(p) * stride + col]))) {
				p = i;
				if constexpr (!std::is_floating_point_v<V>) break;
			}
		}
		if (p < 0) continue;
		V *row = a.data() + size_t(rank) * stride;
		if (p != rank) {
			std::swap_ranges(row, row + stride, a.data() + size_t(p) * stride);
			result.determinant = Ops::neg(result.determinant);
		}
		result.determinant = Ops::mul(result.determinant, row[col]);
		Ops::scale(row + col + 1, stride - col - 1, Ops::inv(row[col]));
		row[col] = V(1);
		for (int i = rank + 1; i < h; ++i) {
			V *dst = a.data() + size_t(i) * stride;
			V x = dst[col];
			if (!Ops::zero(x, eps)) Ops::axpy(dst + col + 1, row + col + 1, stride - col - 1, Ops::neg(x));
			dst[col] = V(0);
		}
		result.pivots.push_back(col);
		++rank;
	}
	bool full = exact && rank == columns;
	if (reduced) for (int k = rank - 1; k >= 0; --k) {
		int col = result.pivots[k], start = full ? columns : col + 1;
		const V *row = a.data() + size_t(k) * stride;
		for (int i = 0; i < k; ++i) {
			V *dst = a.data() + size_t(i) * stride;
			V x = dst[col];
			if (!Ops::zero(x, eps) && (!full || start < stride)) Ops::axpy(dst + start, row + start, stride - start, Ops::neg(x));
			dst[col] = V(0);
		}
	}
	return result;
}

template <class T>
[[gnu::noinline]] T integer_determinant(const vector<T> &a, int n) {
	static_assert(std::numeric_limits<T>::is_signed);
	using W = __int128_t;
	vector<W> work(a.begin(), a.end());
	W previous = 1, sign = 1;
	if (!n) return T(1);
	for (int k = 0; k + 1 < n; ++k) {
		auto row = [&](int i) { return work.data() + size_t(i) * n; };
		int pivot = k;
		while (pivot < n && !row(pivot)[k]) ++pivot;
		if (pivot == n) return T(0);
		auto *top = row(k);
		if (pivot != k) {
			std::swap_ranges(top + k, top + n, row(pivot) + k);
			sign = -sign;
		}
		for (int i = k + 1; i < n; ++i) {
			auto *dst = row(i);
			for (int j = k + 1; j < n; ++j) {
				W value = dst[j] * top[k] - dst[k] * top[j];
				assert(value % previous == 0);
				dst[j] = value / previous;
			}
		}
		previous = top[k];
	}
	W result = sign * work.back();
	assert(result >= std::numeric_limits<T>::lowest() && result <= std::numeric_limits<T>::max());
	return T(result);
}

template <class T>
vector<T> basic_multiply(const vector<T> &a, const vector<T> &b, int n, int inner, int m) {
	vector<T> c(size_t(n) * m, T(0));
	if (!m || !inner) return c;
	if constexpr (std::is_same_v<T, mint_detail::Mint>) if (m == 1) {
		for (int i = 0; i < n; ++i) {
			__uint128_t sum = 0;
			for (int k = 0; k < inner; ++k) sum += uint64_t(a[size_t(i) * inner + k].v) * b[k].v;
			c[i] = T::word(T::reduce(sum % T::mod()));
		}
		return c;
	}
	for (int i = 0; i < n; ++i) for (int k = 0; k < inner; ++k) {
		const T &x = a[size_t(i) * inner + k];
		for (int j = 0; j < m; ++j) c[size_t(i) * m + j] += x * b[size_t(k) * m + j];
	}
	return c;
}
}


#line 1 "fps/berlekamp_massey.hpp"



#line 1 "components/convolution_mod_backend.hpp"



namespace convolution_mod_detail { struct FullBackend; }
#ifndef CP_CONVOLUTION_MOD_BACKEND
#define CP_CONVOLUTION_MOD_BACKEND 1
namespace convolution_mod_detail { using DefaultBackend = FullBackend; }
#endif

#line 1 "components/convolution_mod_core.hpp"



#line 1 "components/ntt_mod_core.hpp"



#line 5 "components/ntt_mod_core.hpp"
#include <bit>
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


#line 6 "components/convolution_mod_core.hpp"
#include <array>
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


#line 1 "components/fps_workspace.hpp"



#line 7 "components/fps_workspace.hpp"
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


#line 1 "components/field_arithmetic.hpp"



#line 1 "components/simd_capabilities.hpp"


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


#line 4 "components/simd_capabilities.hpp"

#if CP_GCC_X86
_Pragma("GCC push_options")
_Pragma("GCC target(\"no-avx512f,avx512f\")")
#ifdef __AVX512F__
#define CP_LIBRARY_AVX512 1
#else
#define CP_LIBRARY_AVX512 0
#endif
_Pragma("GCC pop_options")
#elif CP_X86 && defined(__clang__)
#define CP_LIBRARY_AVX512 1
#else
#define CP_LIBRARY_AVX512 0
#endif


#line 11 "components/field_arithmetic.hpp"
#include <cstdlib>
#line 14 "components/field_arithmetic.hpp"
#if CP_GNU_X86
#include <immintrin.h>
#endif

namespace field_detail {
template <class T, class = void>
struct SmallModint : std::false_type {};

template <class T>
struct SmallModint<T, std::void_t<decltype(std::integral_constant<std::uint32_t, T::mod()>{}),
	decltype(std::declval<T>().val()), decltype(T::raw(std::uint32_t{}))>>
	: std::bool_constant<(T::mod() > 1 && T::mod() < (std::uint32_t(1) << 31))
		&& std::is_convertible_v<decltype(std::declval<T>().val()), std::uint32_t>
		&& std::is_same_v<decltype(T::raw(std::uint32_t{})), T>> {};

template <class T>
inline constexpr bool small_modint = SmallModint<T>::value;

inline bool avx2() {
#if CP_GNU_X86 && !defined(FIELD_DISABLE_AVX2) && !defined(MATRIX_DISABLE_AVX2)
	static const bool enabled = __builtin_cpu_supports("avx2");
	return enabled;
#else
	return false;
#endif
}

template <class T>
struct ModularField {
	using V = std::uint32_t;
	static constexpr V mod = T::mod();
	static V add(V a, V b) { V c = a + b; return c < mod ? c : c - mod; }
	static V mul(V a, V b) { return std::uint64_t(a) * b % mod; }
	static V neg(V a) { return a ? mod - a : 0; }
	static V dot(const V *a, const V *b, int n) {
		constexpr int step = mod <= (V(1) << 30) ? 16 : 4;
		std::uint64_t sum = 0;
		for (int i = 0; i < n; i += step) {
			for (int j = i; j < std::min(n, i + step); ++j) sum += std::uint64_t(a[j]) * b[j];
			sum %= mod;
		}
		return sum;
	}
	static V inv(V a) {
		if constexpr (mod % 2 == 0) return (T(1) / T::raw(a)).val();
		static constexpr auto inverse = [] {
			std::array<V, 64> p{1};
			for (int i = 1; i < 64; ++i) p[i] = (p[i - 1] + (p[i - 1] & 1 ? mod : 0)) / 2;
			return p;
		}();
		assert(a);
		int s = std::countr_zero(a);
		V u = a >> s, v = mod, x = 1, y = 0;
		while (u != v) {
			int d = int(u) - int(v), k = std::countr_zero(V(d));
			if (u < v) std::swap(x, y), v = u;
			x -= y;
			y <<= k;
			u = std::abs(d) >> k;
			s += k;
		}
		assert(u == 1);
		return mul(x >> 31 ? x + mod : x, inverse[s]);
	}
	static bool zero(V a, long double) { return !a; }
	static bool better(V, V) { return false; }
	static V product(V a, V x, V q) {
		V r = a * x - V((std::uint64_t(a) * q) >> 32) * mod;
		return r < mod ? r : r - mod;
	}
#if CP_GNU_X86
	template <class Q> [[gnu::always_inline]] static void wide_mul(Q &r, const Q &a, const Q &b) {
#if CP_GCC_X86
		asm("vpmuludq {%2,%1,%0|%0,%1,%2}" : "=v"(r) : "v"(a), "vm"(b));
#else
		r = (a & UINT32_MAX) * (b & UINT32_MAX);
#endif
	}
	template <class D> [[gnu::always_inline]] static void reduce(D &r, V m) {
#if CP_GCC_X86
		asm("vpminud {%2,%1,%0|%0,%1,%2}" : "=v"(r) : "v"(r), "vm"(r - m));
#else
		r = r < r - m ? r : r - m;
#endif
	}
	template <class X>
	[[gnu::always_inline]] static void product_vector(X &a, V x, V q) {
		typedef V D __attribute__((vector_size(sizeof(X))));
		typedef std::uint64_t Q __attribute__((vector_size(sizeof(X))));
		Q even, odd, v = Q(D{} + q);
		wide_mul(even, Q(a), v);
		wide_mul(odd, Q(a) >> 32, v);
		D high = (D(Q{} + UINT32_MAX) ? D(even >> 32) : D(odd));
		D r = D(a) * x - high * mod;
		reduce(r, mod);
		a = X(r);
	}
	template <class X, bool add_to>
	[[gnu::always_inline]] static int apply_vectors(V *a, const V *b, int n, V x, V q) {
		constexpr int width = sizeof(X) / sizeof(V);
		typedef V D __attribute__((vector_size(sizeof(X))));
		int i = 0;
		for (; i + width <= n; i += width) {
			X y;
			__builtin_memcpy(&y, b + i, sizeof(y));
			product_vector(y, x, q);
			if constexpr (add_to) {
				D t;
				__builtin_memcpy(&t, a + i, sizeof(t));
				t += D(y);
				reduce(t, mod);
				y = X(t);
			}
			__builtin_memcpy(a + i, &y, sizeof(y));
		}
		return i;
	}
#if CP_LIBRARY_AVX512
	template <bool add_to>
	[[gnu::target("avx512f")]] static int apply16(V *a, const V *b, int n, V x, V q) {
		return apply_vectors<__m512i, add_to>(a, b, n, x, q);
	}
#endif
	template <bool add_to>
	[[gnu::target("avx2")]] static int apply8(V *a, const V *b, int n, V x, V q) {
		return apply_vectors<__m256i, add_to>(a, b, n, x, q);
	}
#endif
	template <bool add_to>
	static void apply(V *a, const V *b, int n, V x) {
		V q = (std::uint64_t(x) << 32) / mod;
		int i = 0;
#if CP_GNU_X86
#if CP_LIBRARY_AVX512
		if (n >= 64 && avx2() && __builtin_cpu_supports("avx512f")) i = apply16<add_to>(a, b, n, x, q);
		else
#endif
		if (n >= 16 && avx2()) i = apply8<add_to>(a, b, n, x, q);
#endif
		for (; i < n; ++i) {
			V r = product(b[i], x, q);
			if constexpr (add_to) a[i] = add(a[i], r);
			else a[i] = r;
		}
	}
	static void scale(V *a, int n, V x) { apply<false>(a, a, n, x); }
	static void axpy(V *a, const V *b, int n, V x) { apply<true>(a, b, n, x); }
};

}


#line 10 "fps/berlekamp_massey.hpp"
#include <optional>
#line 14 "fps/berlekamp_massey.hpp"

namespace berlekamp_massey_detail {
template <class Ops, bool Bounded = false>
std::optional<std::vector<typename Ops::V>> restore(const std::vector<typename Ops::V> &sequence,
	std::size_t budget = 0) {
	using V = typename Ops::V;
	const int n = int(sequence.size());
	std::vector<V> reversed(sequence.rbegin(), sequence.rend()), current{V(1)}, previous{V(1)}, saved;
	current.reserve(sequence.size() + 1);
	previous.reserve(sequence.size() + 1);
	saved.reserve(sequence.size() + 1);
	int order = 0, shift = 1;
	V inverse = 1;
	for (int i = 0; i < n; ++i) {
		if constexpr (Bounded) {
			if (current.size() > budget) return std::nullopt;
			budget -= current.size();
		}
		V discrepancy = Ops::dot(current.data(), reversed.data() + n - 1 - i, int(current.size()));
		if (Ops::zero(discrepancy, 0)) {
			++shift;
			continue;
		}
		bool grow = order <= i / 2;
		if (grow) saved.assign(current.begin(), current.end());
		V factor = Ops::neg(Ops::mul(discrepancy, inverse));
		if (current.size() < previous.size() + shift) current.resize(previous.size() + shift);
		Ops::axpy(current.data() + shift, previous.data(), int(previous.size()), factor);
		if (grow) {
			order = i + 1 - order;
			previous.swap(saved);
			inverse = Ops::inv(discrepancy);
			shift = 1;
		} else ++shift;
	}
	current.resize(std::size_t(order) + 1);
	current.erase(current.begin());
	for (auto &x : current) x = Ops::neg(x);
	return current;
}

template<class Ops>
struct DivideAndConquer {
	using V = typename Ops::V;
	using Poly = std::vector<V>;
	using Matrix = std::array<Poly, 4>;
	using Samples = std::array<std::span<const V>, 2>;
	static constexpr int direct_limit = 64;
	int order = 0;

	static void trim(Poly &a) {
		while (!a.empty() && !a.back()) a.pop_back();
	}
	static Poly product(const Poly &a, const Poly &b) {
		if (a.empty() || b.empty()) return {};
		if (std::min(a.size(), b.size()) <= 32) return convolution_mod_detail::naive<Ops::mod>(a, b);
		return convolution_mod<V, convolution_mod_detail::FullBackend>(a, b, Ops::mod);
	}
	static Poly product_sum(const Poly &a, const Poly &b, const Poly &c, const Poly &d) {
		auto x = product(a, b), y = product(c, d);
		if (x.size() < y.size()) x.swap(y);
		for (std::size_t i = 0; i < y.size(); ++i) x[i] = Ops::add(x[i], y[i]);
		return x;
	}
	Matrix direct(const Samples &a, int start, int length) {
		std::array<std::array<V, 2 * direct_limit>, 2> reversed;
		for (int j = 0; j < 2; ++j) std::reverse_copy(a[j].begin(), a[j].end(), reversed[j].begin());
		std::array<std::array<V, direct_limit + 1>, 4> m{};
		m[0][0] = m[3][0] = 1;
		std::array<int, 4> count{1, 0, 0, 1};
		std::array<V, direct_limit + 1> saved;
		for (int i = 0; i < length; ++i) {
			const int offset = length - i - 1;
			V d = Ops::add(Ops::dot(m[0].data(), reversed[0].data() + offset, count[0]),
				Ops::dot(m[1].data(), reversed[1].data() + offset, count[1]));
			const bool grow = d && order <= (start + i) / 2;
			const V neg = Ops::neg(d), inv = grow ? Ops::inv(d) : V(0);
			for (int j = 0; j < 2; ++j) {
				auto &b = m[j + 2];
				int &size = count[j], &b_size = count[j + 2];
				const int old_size = size;
				if (grow) std::copy_n(m[j].begin(), old_size, saved.begin());
				if (d) {
					Ops::axpy(m[j].data(), b.data(), b_size, neg);
					size = std::max(size, b_size);
				}
				if (grow) {
					std::copy_n(saved.begin(), old_size, b.begin() + 1);
					Ops::scale(b.data() + 1, old_size, inv);
					b_size = old_size;
				} else std::move_backward(b.begin(), b.begin() + b_size, b.begin() + b_size + 1);
				if (b_size) ++b_size;
				b[0] = 0;
			}
			if (grow) order = start + i + 1 - order;
		}
		Matrix result;
		for (int j = 0; j < 4; ++j) {
			result[j].assign(m[j].begin(), m[j].begin() + count[j]);
			trim(result[j]);
		}
		return result;
	}
	Matrix block(const Samples &a, int start, int length, bool first_only = false) {
		if (length <= direct_limit) return direct(a, start, length);
		const int left = length / 2, right = length - left;
		auto left_basis = block({a[0].subspan(right, 2 * left), a[1].subspan(right, 2 * left)}, start, left);
		Poly x(a[0].begin() + left, a[0].end()), y(a[1].begin() + left, a[1].end());
		trim(x), trim(y);
		std::array<Poly, 2> a_next;
		for (int row = 0; row < 2; ++row) {
			auto values = product_sum(left_basis[2 * row], x, left_basis[2 * row + 1], y);
			values.resize(left + 2 * right);
			values.erase(values.begin(), values.begin() + left);
			a_next[row] = std::move(values);
		}
		auto right_basis = block({a_next[0], a_next[1]}, start + left, right, first_only);
		Matrix result;
		for (int i = 0; i < (first_only ? 2 : 4); ++i) {
			int row = i / 2, col = i % 2;
			result[i] = product_sum(right_basis[2 * row], left_basis[col], right_basis[2 * row + 1], left_basis[col + 2]);
			trim(result[i]);
		}
		return result;
	}
	Poly run(const Poly &a) {
		const int n = int(a.size());
		Poly x(2 * n), y(2 * n);
		std::copy(a.begin(), a.end(), x.begin() + n);
		std::copy(a.begin(), a.end() - 1, y.begin() + n + 1);
		auto result = block({x, y}, 0, n, true);
		auto &coefficients = result[0];
		coefficients.resize(std::size_t(order) + 1);
		const auto &auxiliary = result[1];
		for (std::size_t i = 0; i < std::min(auxiliary.size(), std::size_t(order)); ++i)
			coefficients[i + 1] = Ops::add(coefficients[i + 1], auxiliary[i]);
		coefficients.erase(coefficients.begin());
		for (auto &v : coefficients) v = Ops::neg(v);
		return std::move(coefficients);
	}
};
}

template <class T>
std::vector<T> berlekamp_massey(const std::vector<T> &sequence) {
	static_assert(!std::is_integral_v<T> && !std::is_same_v<T, __int128_t> && !std::is_same_v<T, __uint128_t>);
	assert(sequence.size() < std::size_t(std::numeric_limits<int>::max()));
	if constexpr (field_detail::small_modint<T>) {
		using Ops = field_detail::ModularField<T>;
		std::vector<std::uint32_t> values(sequence.size());
		for (std::size_t i = 0; i < sequence.size(); ++i) values[i] = sequence[i].val();
		auto coefficients = (1u << 14) < values.size() && values.size() <= (1u << 23)
			? berlekamp_massey_detail::restore<Ops, true>(values, 64 * values.size())
			: berlekamp_massey_detail::restore<Ops>(values);
		if (!coefficients) coefficients = berlekamp_massey_detail::DivideAndConquer<Ops>{}.run(values);
		std::vector<T> result;
		result.reserve(coefficients->size());
		for (auto x : *coefficients) result.push_back(T::raw(x));
		return result;
	} else return *berlekamp_massey_detail::restore<field_detail::Field<T>>(sequence);
}


#line 9 "math/sparse_matrix_det.hpp"
#include <random>

namespace sparse_det_detail {
template <class T>
T peel(const SparseMatrix<T> &a, SparseMatrix<T> &rest) {
	const int n = a.rows();
	if (a.nnz() < n) return T(0);
	const auto b = a.transpose();
	std::vector<int> degree(2 * n), order(2 * n, -1), queue;
	auto edges = [&](int i) { return i < n ? a[i] : b[i - n]; };
	auto opposite = [&](int i, int j) { return i < n ? j + n : j; };
	for (int i = 0; i < 2 * n; ++i) {
		degree[i] = int(edges(i).size());
		if (!degree[i]) return T(0);
		if (degree[i] == 1) queue.push_back(i);
	}
	int used = 0;
	T factor(1);
	while (!queue.empty()) {
		int i = queue.back();
		queue.pop_back();
		if (order[i] >= 0) continue;
		if (!degree[i]) return T(0);
		for (const auto &[col, value] : edges(i)) {
			int j = opposite(i, col);
			if (order[j] >= 0) continue;
			factor *= value;
			order[std::min(i, j)] = used;
			order[std::max(i, j)] = n + used;
			++used;
			for (const auto &[k, x] : edges(j)) {
				int v = opposite(j, k);
				if (order[v] == -1 && --degree[v] == 1) queue.push_back(v);
			}
			break;
		}
	}
	for (int start : {0, n}) {
		int next = start + used;
		for (int i = start; i < start + n; ++i) if (order[i] < 0) order[i] = next++;
	}
	std::vector<typename SparseMatrix<T>::Triplet> values;
	for (int i = 0; i < n; ++i) if (order[i] >= used) {
		for (const auto &[j, x] : a[i]) if (order[n + j] >= n + used)
			values.emplace_back(order[i] - used, order[n + j] - n - used, x);
	}
	for (int i = 0; i < 2 * n; ++i) while (order[i] != i) {
		std::swap(order[i], order[order[i]]);
		factor = -factor;
	}
	rest = SparseMatrix<T>(n - used, n - used, values);
	return factor;
}

template <class T, class Ops>
std::optional<T> wiedemann(const SparseMatrix<T> &a, std::mt19937_64 &rng) {
	using V = typename Ops::V;
	const int n = a.rows();
	const std::uint32_t p = T::mod();
	std::vector<V> x(n), y(n), projection(n), sequence(2 * n);
	std::vector<std::pair<int, V>> nonzero;
	nonzero.reserve(a.nnz());
	std::vector<int> end(n);
	T scale(1);
	auto convert = [](T v) {
		if constexpr (field_detail::small_modint<T>) return V(v.val());
		else return v;
	};
	for (int i = 0; i < n; ++i) {
		T d = T(1 + rng() % (p - 1));
		scale *= d;
		x[i] = V(rng() % p);
		projection[i] = V(rng() % p);
		for (const auto &[j, v] : a[i]) nonzero.emplace_back(j, convert(d * v));
		end[i] = int(nonzero.size());
	}
	for (int step = 0; step < 2 * n; ++step) {
		sequence[step] = Ops::dot(x.data(), projection.data(), n);
		int k = 0;
		for (int i = 0; i < n; ++i) {
			if constexpr (field_detail::small_modint<T>) {
				constexpr int chunk = T::mod() <= (1u << 30) ? 16 : 4;
				std::uint64_t sum = 0;
				while (end[i] - k > chunk) {
					for (int j = 0; j < chunk; ++j, ++k) sum += std::uint64_t(nonzero[k].second) * x[nonzero[k].first];
					sum %= T::mod();
				}
				for (; k < end[i]; ++k) sum += std::uint64_t(nonzero[k].second) * x[nonzero[k].first];
				y[i] = sum % T::mod();
			} else {
				V sum(0);
				for (; k < end[i]; ++k) sum += nonzero[k].second * x[nonzero[k].first];
				y[i] = sum;
			}
		}
		x.swap(y);
	}
	auto recurrence = berlekamp_massey_detail::restore<Ops>(sequence);
	if (!recurrence->empty() && recurrence->back() == V(0)) return T(0);
	if (int(recurrence->size()) < n) return std::nullopt;
	T value = T(recurrence->back()) / scale;
	return n & 1 ? value : -value;
}

template <bool Fallback, class T>
std::optional<T> solve(const SparseMatrix<T> &a, std::uint64_t seed) {
	assert(a.rows() == a.cols() && a.rows() < std::numeric_limits<int>::max() / 2);
	assert(T::mod() > 1);
	SparseMatrix<T> rest;
	T factor = peel(a, rest);
	const int n = rest.rows();
	if (!n) return factor;
	std::mt19937_64 rng(seed);
	using Ops = std::conditional_t<field_detail::small_modint<T>, field_detail::ModularField<T>, field_detail::Field<T>>;
	for (int i = 0; i < (Fallback ? 3 : 1); ++i)
		if (auto v = wiedemann<T, Ops>(rest, rng)) return factor * *v;
	if constexpr (Fallback) {
		std::vector<T> dense(std::size_t(n) * n, T(0));
		for (int i = 0; i < n; ++i)
			for (const auto &[j, x] : rest[i]) dense[std::size_t(i) * n + j] = x;
		auto result = matrix_detail::eliminate<field_detail::Field<T>>(dense, n, n, n, false, 0);
		return int(result.pivots.size()) == n ? factor * result.determinant : T(0);
	}
	return std::nullopt;
}
}

template <class T>
[[nodiscard]] std::optional<T> try_sparse_matrix_det(const SparseMatrix<T> &a, std::uint64_t seed = 0) {
	return sparse_det_detail::solve<false>(a, seed);
}

template <class T>
[[nodiscard]] T sparse_matrix_det(const SparseMatrix<T> &a, std::uint64_t seed = 0) {
	return *sparse_det_detail::solve<true>(a, seed);
}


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


#line 1 "components/fast_io_bulk.hpp"



#line 5 "components/fast_io_bulk.hpp"

#line 1 "components/fast_io_output.hpp"



#line 1 "components/fast_io.hpp"



#line 8 "components/fast_io.hpp"
#include <charconv>
#line 11 "components/fast_io.hpp"
#include <cstdio>
#include <cstring>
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


#line 5 "test/sparse_matrix_det.test.cpp"

int main() {
	FastInput in;
	FastOutput out;
	int n = 0, k = 0;
	in.read(n); in.read(k);
	std::vector<SparseMatrix<mint>::Triplet> values;
	values.reserve(k);
	read_unsigned_records<3>(in, k, [&](int i, int j, unsigned x) {
		values.emplace_back(i, j, mint::raw(x));
	});
	out.println(sparse_matrix_det(SparseMatrix<mint>(n, n, values)).val());
}
