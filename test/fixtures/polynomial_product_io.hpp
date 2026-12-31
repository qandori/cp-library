#ifndef TEST_POLYNOMIAL_PRODUCT_IO_HPP
#define TEST_POLYNOMIAL_PRODUCT_IO_HPP
#include "components/fast_io_bulk.hpp"
#include "components/fps_write.hpp"
#include "components/polynomial_product_998244353.hpp"
#include <algorithm>
#include <array>
#include <bit>
#include <charconv>
#include <cstdint>
#include <cstring>
#include <span>
#include <vector>

#if CP_GCC_LINUX64
#include <immintrin.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#endif
namespace polynomial_product_io {
#if CP_GCC_LINUX64
#pragma GCC push_options
_Pragma("GCC target(\"avx2\")")
#pragma GCC optimize("O3")
namespace detail {
using namespace ntt_mod_detail::large998;
struct Sequence : polynomial_detail::small_product::Product {
	using Product::Product;
	template <int D> inline void uniform_blocks(const U *&p, U &left) {
		while (std::size_t(left) * 2 >= capacity * (D + 2)) {
			U err = 0;
			U *out = pool + cursor[D];
			for (U j = 0; j < capacity; j++) {
				err |= p[(D + 2) * j] ^ D;
				std::memcpy(out + j * (D + 1), p + j * (D + 2) + 1, (D + 1) * 4);
			}
			if (err) break;
			left -= capacity;
			p += capacity * (D + 2);
			new_block(D);
		}
	}
	[[gnu::noinline]] void ingest(const U *__restrict__ a, U n, std::vector<U> &large) {
		U sum = 0;
		const U *p = a;
		U left = n;
		if (n) {
			if (*p == 1) uniform_blocks<1>(p, left);
			else if (*p == 0)
				uniform_blocks<0>(p, left);
			else if (*p == 2)
				uniform_blocks<2>(p, left);
		}
		U *__restrict__ values = pool;
		for (U i = 0; i < left; ++i) {
			U d = *p;
			if (d >= leaf_size) [[unlikely]] {
				large.push_back(p + 1 - a);
				sum += d;
			} else {
				U pos = cursor[d];
				std::memcpy(values + pos, p + 1, 4 * 8);
				if (d >= 8) [[unlikely]]
					for (U j = 8; j <= d; j += 8) std::memcpy(values + pos + j, p + 1 + j, 4 * 8);
				cursor[d] = pos + d + 1;
				if (cursor[d] == block_end[d]) [[unlikely]]
					new_block(d);
			}
			p += std::size_t(d) + 2;
		}
		degree = U(p - a) - n * 2 - sum;
	}
	U constants() {
		skip_empty_block(0);
		U acc = 1, done = 0;
		V v[4]{};
		for (auto &x : v) x = broadcast(1);
		while (cursor[0]) {
			U i = block_end[0] - capacity;
			auto stop = cursor[0];
			for (; i + 32 <= stop; i += 32) {
				for (int j = 0; j < 4; ++j)
					v[j] = montgomery(v[j], V(_mm256_loadu_si256((const I *)(pool + i + 8 * j))));
				done += 32;
			}
			for (; i < stop; i++) acc = mult(acc, pool[i]);
			cursor[0] = block_end[0] = pool[block_end[0] - capacity - 1];
		}
		if (done) {
			acc = mult(acc, power(R, done));
			for (auto &x : v) {
				V q = canonical(x);
				for (int j = 0; j < 8; j++) acc = mult(acc, q[j]);
			}
		}
		return acc;
	}
};
}
using detail::Sequence;
#pragma GCC pop_options
#pragma GCC push_options
#pragma GCC optimize("O3")
_Pragma("GCC target(\"avx2,bmi\")")
namespace token_reader {
using U = unsigned;
using X = __m128i;
using V = __m256i;
struct alignas(32) Entry {
	signed char data[32];
};
constexpr U index(U mask) {
	return (mask * 475311462u) >> 24;
}
inline constexpr auto controls = []() {
	std::array<Entry, 256> r{};
	for (U a = 1; a <= 9; a++)
		for (U b = 1; b <= 9; b++) {
			auto &p = r[index((1u << a) + (1u << (a + b + 1)))];
			assert(!p.data[0]);
			for (int j = 0; j < 16; j++) {
				p.data[j] = int(a) + j - 16;
				p.data[16 + j] = int(b) + j - 16;
			}
		}
	return r;
}();
inline V load(const char *p) {
	return _mm256_loadu_si256((const V *)p);
}
inline V digits(V x) {
	return _mm256_sub_epi8(x, _mm256_set1_epi8('0'));
}
inline U spaces(const char *p) {
	return U(_mm256_movemask_epi8(digits(load(p))));
}
inline V pair(const char *&p) {
	auto bytes = load(p);
	U m = _mm256_movemask_epi8(digits(bytes)), s = m & (m - 1);
	U key = m ^ (s & (s - 1));
	U id = index(key);
	X b = _mm_loadu_si128((const X *)(p + 1 + _tzcnt_u32(m)));
	p += std::size_t(_tzcnt_u32(s)) + 1;
	auto v = digits(_mm256_inserti128_si256(bytes, b, 1));
	auto z = _mm256_shuffle_epi8(v, *reinterpret_cast<const V *>(controls[id].data));
	return _mm256_madd_epi16(_mm256_maddubs_epi16(z, _mm256_set1_epi16(0x10a)), _mm256_set1_epi32(0x10064));
}
inline V combine(V a, V b, V c, V d) {
	auto k = _mm256_set1_epi32(0x12710);
	auto h = _mm256_castsi256_ps(_mm256_madd_epi16(_mm256_packus_epi32(a, b), k));
	auto l = _mm256_castsi256_ps(_mm256_madd_epi16(_mm256_packus_epi32(c, d), k));
	V x = _mm256_castps_si256(_mm256_shuffle_ps(h, l, 0x88));
	V y = _mm256_castps_si256(_mm256_shuffle_ps(h, l, 0xdd));
	return _mm256_add_epi32(y, _mm256_mullo_epi32(x, _mm256_set1_epi32(100000000)));
}
[[gnu::noinline]] inline void rounds(const char **cur, const char **end, V *tmp, U *n) {
	const char *p = cur[0], *q = cur[1], *r = cur[2], *s = cur[3];
	U i = 0;
	for (;;) {
		auto rem = std::min(std::min(end[0] - p, end[1] - q), std::min(end[2] - r, end[3] - s));
		if (rem < 32) break;
		for (auto it = (rem - 12) / 20; it--;) {
			tmp[i++] = combine(pair(p), pair(q), pair(r), pair(s));
		}
	}
	cur[0] = p;
	cur[1] = q;
	cur[2] = r;
	cur[3] = s;
	*n = i;
}
inline void unpack(const V *t, U **d) {
	V x = t[0], y = t[1], z = t[2], w = t[3];
	auto a = _mm256_unpacklo_epi32(x, y), b = _mm256_unpackhi_epi32(x, y);
	auto c = _mm256_unpacklo_epi32(z, w), e = _mm256_unpackhi_epi32(z, w);
	auto write = [&](int i, V v) {
		_mm256_storeu_si256((V *)d[i], _mm256_permutevar8x32_epi32(v, _mm256_setr_epi32(0, 4, 1, 5, 2, 6, 3, 7)));
		d[i] += 8;
	};
	write(0, _mm256_unpacklo_epi64(a, c));
	write(1, _mm256_unpackhi_epi64(a, c));
	write(2, _mm256_unpacklo_epi64(b, e));
	write(3, _mm256_unpackhi_epi64(b, e));
}
[[gnu::noinline]] inline void parse(const char *p, const char *limit, U *out) {
	constexpr int step = 65536;
	alignas(64) V tmp[step / 4 + 8];
	U *dst = out;
	while (limit - p >= 4096) {
		auto len = std::min<std::ptrdiff_t>(step, (limit - p - 64) / 4);
		const char *cur[4] = {p}, *end[4];
		for (int i = 0; i < 4; i++) {
			auto s = p + len * (i + 1);
			end[i] = s + std::countr_zero(spaces(s)) + 1;
			if (i < 3) cur[i + 1] = end[i];
		}
		U n;
		rounds(cur, end, tmp, &n);
		const U done = n * 2;
		U *rel[4];
		for (int i = 0; i < 4; i++) {
			rel[i] = dst;
			dst += done;
			while (cur[i] < end[i]) {
				U x = 0;
				auto r = std::from_chars(cur[i], end[i], x);
				*dst++ = x;
				cur[i] = r.ptr + 1;
			}
		}
		U j = 0;
		for (; j + 4 <= n; j += 4) unpack(tmp + j, rel);
		for (; j < n; j++) {
			U t[8];
			std::memcpy(t, tmp + j, sizeof(t));
			for (int h = 0; h < 8; h++) *rel[h % 4]++ = t[h];
		}
		p = end[3];
	}
	while (p < limit) {
		U x = 0;
		auto r = std::from_chars(p, limit, x);
		*dst++ = x;
		if (r.ptr == limit) break;
		p = r.ptr + 1;
	}
}
}
#pragma GCC pop_options
#endif

inline void input(unsigned *a) {
#if CP_GCC_LINUX64
	struct stat st;
	if (__builtin_cpu_supports("avx2") && __builtin_cpu_supports("bmi") && fstat(0, &st) == 0 &&
		S_ISREG(st.st_mode) && st.st_size >= 4096) {
		auto n = st.st_size;
		void *p = mmap(nullptr, n, PROT_READ, MAP_PRIVATE, 0, 0);
		if (p != MAP_FAILED) {
			const char *s = static_cast<const char *>(p);
			token_reader::parse(s, s + n, a);
			munmap(p, n);
			return;
		}
	}
#endif
	FastInput in;
	in.read(*a);
	unsigned n = *a++, at = 0, parsed = 0;
	for (unsigned i = 0; i < n;) {
		unsigned need = at + 2 * (n - i);
		read_unsigned(in, std::span<unsigned>(a + parsed, need - parsed));
		parsed = need;
		while (i < n && at + 1 < parsed) {
			at += a[at] + 2;
			++i;
		}
	}
	if (at > parsed) read_unsigned(in, std::span<unsigned>(a + parsed, at - parsed));
}
}
#endif
