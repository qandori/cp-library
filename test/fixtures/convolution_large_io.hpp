#ifndef TEST_CONVOLUTION_LARGE_IO_HPP
#define TEST_CONVOLUTION_LARGE_IO_HPP
#include "convolution/convolution_large.hpp"
#include "components/fast_io_residue_input.hpp"
#include "components/fast_io_residues.hpp"

#if CP_GCC_LINUX64
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
namespace convolution_large_io {
#pragma GCC push_options
_Pragma("GCC target(\"avx2\")")
#pragma GCC optimize("O3")
struct Lines : fast_io_detail::ResidueParser {
	struct alignas(32) Order {
		signed char bytes[2][32];
	};
	static constexpr auto reverse_slot = [](unsigned mask) { return mask * 1726645329u >> 24; };
	template <bool Backward>
	static inline constexpr auto order = [] {
		struct {
			Order rows[256];
			std::uint64_t keys[256];
		} t{};
		for (auto &key : t.keys) key = ~std::uint64_t(0);
		for (int i = 0; i < 81; ++i) {
			Order row;
			for (auto &part : row.bytes) for (auto &c : part) c = -1;
			int start = 0;
			if constexpr (Backward) {
				start = 40;
				for (int j = 0, code = i; j < 4; ++j, code /= 3) start -= 8 + code % 3;
			}
			std::uint64_t mask = 0;
			for (int j = 0, code = i; j < 4; ++j, code /= 3) {
				const int len = 7 + code % 3;
				mask |= 1ULL << (Backward ? start : start + len);
				const int pos = start + int(Backward);
				if (len == 9) row.bytes[0][16 * (j / 2) + 8 + 4 * (j % 2)] = pos - 16 * (j / 2);
				for (int k = 1; k <= std::min(8, len); ++k) row.bytes[j % 2][8 * j + 8 - k] = pos + len - k - 8 * j;
				start += len + 1;
			}
			auto index = Backward ? reverse_slot(unsigned(mask)) : slot(unsigned(mask >> 8));
			assert(t.keys[index] == ~std::uint64_t(0));
			t.rows[index] = row;
			t.keys[index] = mask;
		}
		return t;
	}();
	struct Parts { __m256i leading, groups; };
	template <bool Backward>
	[[gnu::always_inline]] static Parts split(const char *&p, std::uint64_t &mismatch) {
		const char *base = Backward ? p - 41 : p;
		auto a = digits(base), b = digits(base + 8);
		const unsigned lo = separators(a), hi = separators(b);
		const auto index = Backward ? reverse_slot(lo) : slot(hi);
		mismatch |= (lo | (std::uint64_t(hi) << 8)) ^ order<Backward>.keys[index];
		if constexpr (Backward) p -= 40 - std::countr_zero(lo);
		else p += 40 - std::countl_zero(hi);
		const auto &row = order<Backward>.rows[index].bytes;
		auto x = _mm256_shuffle_epi8(a, _mm256_load_si256(reinterpret_cast<const __m256i *>(row[0])));
		auto y = _mm256_shuffle_epi8(b, _mm256_load_si256(reinterpret_cast<const __m256i *>(row[1])));
		auto pairs = _mm256_maddubs_epi16(_mm256_blend_epi32(x, y, 0xcc), _mm256_set1_epi16(0x010a));
		return {x, _mm256_madd_epi16(pairs, _mm256_set1_epi32(0x00010064))};
	}
	static void previous(const char *&p, unsigned &value) {
		const char *last = p - 1;
		do --p; while (p[-1] >= '0');
		std::from_chars(p, last, value);
	}
	template <bool Backward>
	[[gnu::always_inline]] static bool read_pair(const char *&p, const char *&q, unsigned *a, unsigned *b, unsigned &budget) {
		const char *s = p, *t = q;
		std::uint64_t mismatch = 0;
		auto x = split<Backward>(s, mismatch), y = split<Backward>(t, mismatch);
		auto high = _mm256_unpackhi_epi64(x.leading, y.leading);
		auto low = _mm256_madd_epi16(_mm256_packus_epi32(x.groups, y.groups), _mm256_set1_epi32(0x00012710));
		auto v = _mm256_add_epi32(_mm256_mullo_epi32(high, _mm256_set1_epi32(100000000)), low);
		v = _mm256_permute4x64_epi64(v, 0xd8);
		if (mismatch) [[unlikely]] {
			if (!budget) return false;
			--budget;
			bool bad = false;
			if constexpr (Backward) {
				for (int i = 3; i >= 0; --i) {
					previous(p, a[i]);
					previous(q, b[i]);
				}
			} else {
				for (int i = 0; i < 4; ++i) {
					a[i] = fast_io_detail::BulkInput::one(p, bad);
					b[i] = fast_io_detail::BulkInput::one(q, bad);
				}
			}
			return !bad;
		}
		p = s;
		q = t;
		_mm_storeu_si128(reinterpret_cast<__m128i *>(a), _mm256_castsi256_si128(v));
		_mm_storeu_si128(reinterpret_cast<__m128i *>(b), _mm256_extracti128_si256(v, 1));
		return true;
	}
	[[gnu::noipa]] static void fixed(const char *__restrict__ p, unsigned *__restrict__ a, unsigned n) {
		using X = __m256i;
		const X even = _mm256_setr_epi8(1, 2, 3, 4, 5, 6, 7, 8, -1, -1, -1, -1, -1, -1, -1, -1,
		                                 5, 6, 7, 8, 9, 10, 11, 12, -1, -1, -1, -1, -1, -1, -1, -1);
		const X odd = _mm256_setr_epi8(-1, -1, -1, -1, -1, -1, -1, -1, 3, 4, 5, 6, 7, 8, 9, 10,
		                                -1, -1, -1, -1, -1, -1, -1, -1, 7, 8, 9, 10, 11, 12, 13, 14);
		const X top = _mm256_setr_epi32(-256, -246, -1, -1, -252, -242, -1, -1);
		for (; n >= 8; n -= 8, p += 80, a += 8) {
			auto lower = [&](const char *s, X x) __attribute__((target("avx2"))) {
				X d = _mm256_or_si256(_mm256_shuffle_epi8(x, even), _mm256_shuffle_epi8(digits(s + 8), odd));
				return _mm256_madd_epi16(_mm256_maddubs_epi16(d, _mm256_set1_epi16(0x010a)), _mm256_set1_epi32(0x00010064));
			};
			X x = digits(p), y = digits(p + 40);
			X high = _mm256_unpacklo_epi64(_mm256_shuffle_epi8(x, top), _mm256_shuffle_epi8(y, top));
			X pairs = _mm256_packus_epi32(lower(p, x), lower(p + 40, y));
			X low = _mm256_madd_epi16(pairs, _mm256_set1_epi32(0x00012710));
			X z = _mm256_add_epi32(_mm256_mullo_epi32(high, _mm256_set1_epi32(100000000)), low);
			_mm256_stream_si256(reinterpret_cast<X *>(a), _mm256_permute4x64_epi64(z, 0xd8));
		}
		for (; n; n--, p += 10) std::from_chars(p, p + 9, *a++);
	}
	[[gnu::noinline]] static void rest(const char *p, const char *end, unsigned *a, unsigned n) {
		auto left = read(p, end, a, n);
		for (auto i = n - left; i < n; i++) p = std::from_chars(p, end, a[i]).ptr + 1;
	}
	static bool decode_lines(const char *p, const char *end, unsigned *a, unsigned *b, unsigned n, unsigned m) {
		auto bytes = std::size_t(end - p);
		if (bytes == 10 * (n + m) && p[10 * n - 1] == '\n') {
			fixed(p, a, n);
			fixed(p + 10 * n, b, m);
			_mm_sfence();
			return true;
		}
		auto lower = std::max<std::size_t>(2 * n, bytes > 10 * m ? bytes - 10 * m : 0);
		auto upper = std::min<std::size_t>(bytes - 2 * m, 10 * n);
		auto q = static_cast<const char *>(std::memchr(p + lower - 1, '\n', upper - lower + 1));
		if (!q) return false;
		++q;
		const char *sep = q;
		unsigned i = 0, budget = std::min(n, m) / 128;
		constexpr unsigned block = 64;
		if (std::min(n, m) >= 2 * block + 512) {
			while (n % 16) {
				--n;
				previous(sep, a[n]);
			}
			while (m % 16) {
				--m;
				previous(end, b[m]);
			}
			alignas(64) unsigned buf[4][block];
			while (i + 2 * block + 512 <= std::min(n, m)) {
				const char *s = p, *t = q, *u = sep, *v = end;
				unsigned j = 0;
				for (; j < block; j += 4) {
					__builtin_prefetch(s + 320, 0, 3);
					__builtin_prefetch(t + 320, 0, 3);
					__builtin_prefetch(u - 320, 0, 3);
					__builtin_prefetch(v - 320, 0, 3);
					if (!read_pair<true>(u, v, buf[2] + block - j - 4, buf[3] + block - j - 4, budget) ||
					    !read_pair<false>(s, t, buf[0] + j, buf[1] + j, budget)) break;
				}
				if (j != block) break;
				auto store = [](unsigned *dst, const unsigned *src) __attribute__((target("avx2"))) {
					for (unsigned j = 0; j < block; j += 8) {
						auto x = _mm256_load_si256(reinterpret_cast<const __m256i *>(src + j));
						_mm256_stream_si256(reinterpret_cast<__m256i *>(dst + j), x);
					}
				};
				n -= block;
				m -= block;
				store(a + i, buf[0]);
				store(b + i, buf[1]);
				store(a + n, buf[2]);
				store(b + m, buf[3]);
				p = s;
				q = t;
				sep = u;
				end = v;
				i += block;
			}
			_mm_sfence();
		}
		rest(p, sep, a + i, n - i);
		rest(q, end, b + i, m - i);
		return true;
	}
};
inline void write(FastOutput &out, unsigned *a, unsigned n) {
	constexpr unsigned block = 16384;
	std::fill(a + n, a + ((n + 15) & ~15u), 0);
	alignas(64) char text[10 * block];
	for (unsigned i = 0; i < n; i += block) {
		auto k = std::min(block, n - i);
		fps_io_fields::detail::format(text, a + i, (k + 15) & ~15u, fps_io_fields::detail::kConstants);
		if (i + k == n) text[10 * k - 1] = '\n';
		fast_io_detail::BulkOutput::write(out, {text, 10 * k});
	}
}
#pragma GCC pop_options
inline bool run() {
	struct stat st;
	if (!__builtin_cpu_supports("avx2") || fstat(0, &st) || !S_ISREG(st.st_mode) || st.st_size < 65536)
		return false;
	char header[32];
	auto bytes = pread(0, header, sizeof(header), 0);
	if (bytes <= 0) return false;
	unsigned n = 0, m = 0;
	auto p = std::from_chars(header, header + bytes, n).ptr;
	if (p == header + bytes || *p != ' ') return false;
	p = std::from_chars(p + 1, header + bytes, m).ptr;
	if (!n || !m || p == header + bytes || *p != '\n') return false;
	const ntt_mod_detail::ConvolutionShape shape(std::min(n, m), std::max(n, m));
	if (std::min(n, m) <= ntt_mod_detail::naive_limit || (shape.blocked ? shape.length : shape.n) < (1 << 19) ||
	    !ntt_mod_detail::large998::enabled(shape)) return false;
	auto base = mmap(nullptr, st.st_size, PROT_READ, MAP_PRIVATE | MAP_POPULATE, 0, 0);
	if (base == MAP_FAILED) return false;
	const char *start = static_cast<const char *>(base), *end = start + st.st_size;
	p = start + (p - header) + 1;
	if (end - p < 2 * (n + m) || end - p > 10 * (n + m) || end[-1] != '\n') {
		munmap(base, st.st_size);
		return false;
	}
	auto words = shape.blocked ? (shape.length + 15) & ~std::size_t(15) : shape.n;
	auto x = fps_detail::allocate_fps_words(words);
	auto y = fps_detail::allocate_fps_words(shape.n);
	auto left = x.get(), right = y.get();
	if (shape.blocked && n < m) std::swap(left, right);
	bool decoded = Lines::decode_lines(p, end, left, right, n, m);
	munmap(base, st.st_size);
	if (!decoded) return false;
	if (shape.blocked)
		ntt_mod_detail::large998::multiply_blocks(x.get(), y.get(), std::max(n, m), std::min(n, m), shape);
	else ntt_mod_detail::large998::multiply(x.get(), y.get(), n, m, shape.n);
	y.reset();
	FastOutput out;
	write(out, x.get(), shape.length);
	return true;
}
}
#endif
#endif
