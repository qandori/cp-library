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
	[[gnu::noipa]] static void fixed(const char *__restrict__ p, unsigned *__restrict__ a, unsigned n) {
		using X = __m256i;
		const X even = _mm256_setr_epi8(1, 2, 3, 4, 5, 6, 7, 8, -1, -1, -1, -1, -1, -1, -1, -1,
		                                 5, 6, 7, 8, 9, 10, 11, 12, -1, -1, -1, -1, -1, -1, -1, -1);
		const X odd = _mm256_setr_epi8(-1, -1, -1, -1, -1, -1, -1, -1, 3, 4, 5, 6, 7, 8, 9, 10,
		                                -1, -1, -1, -1, -1, -1, -1, -1, 7, 8, 9, 10, 11, 12, 13, 14);
		const X top = _mm256_setr_epi32(-256, -246, -1, -1, -252, -242, -1, -1);
		for (; n >= 8; n -= 8, p += 80, a += 8) {
			if (n >= 40) __builtin_prefetch(p + 320, 0, 0);
			auto lower = [&](const char *s, X x) __attribute__((target("avx2"))) {
				X d = _mm256_or_si256(_mm256_shuffle_epi8(x, even), _mm256_shuffle_epi8(digits(s + 8), odd));
				return _mm256_madd_epi16(_mm256_maddubs_epi16(d, _mm256_set1_epi16(0x010a)), _mm256_set1_epi32(0x00010064));
			};
			X x = digits(p), y = digits(p + 40);
			X high = _mm256_unpacklo_epi64(_mm256_shuffle_epi8(x, top), _mm256_shuffle_epi8(y, top));
			X pairs = _mm256_packus_epi32(lower(p, x), lower(p + 40, y));
			X low = _mm256_madd_epi16(pairs, _mm256_set1_epi32(0x00012710));
			X z = _mm256_add_epi32(_mm256_mullo_epi32(high, _mm256_set1_epi32(100000000)), low);
			_mm256_storeu_si256(reinterpret_cast<X *>(a), _mm256_permute4x64_epi64(z, 0xd8));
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
			return true;
		}
		auto lower = std::max<std::size_t>(2 * n, bytes > 10 * m ? bytes - 10 * m : 0);
		auto upper = std::min<std::size_t>(bytes - 2 * m, 10 * n);
		auto q = static_cast<const char *>(std::memchr(p + lower - 1, '\n', upper - lower + 1));
		if (!q) return false;
		++q;
		const char *sep = q;
		unsigned i = 0, k = std::min(n, m), budget = k / 128;
		for (; i + 320 <= k; i += batch) {
			__builtin_prefetch(p + 80 * batch, 0, 0);
			__builtin_prefetch(q + 80 * batch, 0, 0);
			if (!pair<false>(p, q, a + i, b + i, budget)) break;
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
	if (shape.blocked) {
		if (shape.n < 1024 || shape.length < (1 << 19)) return false;
	} else if (std::min(n, m) <= ntt_mod_detail::naive_limit || !ntt_mod_detail::large998::enabled(shape))
		return false;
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
	if (!Lines::decode_lines(p, end, left, right, n, m)) {
		munmap(base, st.st_size);
		return false;
	}
	if (shape.blocked)
		ntt_mod_detail::large998::multiply_blocks(x.get(), y.get(), std::max(n, m), std::min(n, m), shape);
	else ntt_mod_detail::large998::multiply(x.get(), y.get(), n, m, shape.n);
	FastOutput out;
	write(out, x.get(), shape.length);
	munmap(base, st.st_size);
	return true;
}
}
#endif
#endif
