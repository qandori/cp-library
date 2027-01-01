#line 1 "test/product_of_polynomial_sequence.test.cpp"
#define PROBLEM "https://judge.yosupo.jp/problem/product_of_polynomial_sequence"
#line 1 "test/fixtures/polynomial_product_io.hpp"


#line 1 "components/fast_io_bulk.hpp"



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


#line 5 "components/fast_io_bulk.hpp"

#line 1 "components/fast_io_output.hpp"



#line 1 "components/fast_io.hpp"



#include <algorithm>
#include <array>
#include <bit>
#line 1 "components/assert.hpp"



#include <cassert>
#ifndef assert
// oj-bundle may omit a repeated <cassert>.
#include <assert.h>
#endif


#line 8 "components/fast_io.hpp"
#include <charconv>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>
#include <stdexcept>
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
#include <utility>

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

#line 1 "components/polynomial_product_998244353.hpp"


#line 1 "components/ntt_mod_998244353.hpp"



#line 1 "components/ntt_mod_blocked.hpp"


#line 1 "components/ntt_mod_core.hpp"



#line 10 "components/ntt_mod_core.hpp"
#include <vector>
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


#line 1 "components/fps_workspace.hpp"



#line 8 "components/fps_workspace.hpp"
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

#line 7 "components/ntt_mod_998244353.hpp"

#if CP_GCC_LINUX64
#line 10 "components/ntt_mod_998244353.hpp"
#include <concepts>
#include <cstdlib>
#line 13 "components/ntt_mod_998244353.hpp"

namespace ntt_mod_detail::large998 {

inline constexpr unsigned max_block = 1u << 20;

inline bool enabled(const ConvolutionShape &shape) {
	if (shape.blocked)
		return shape.length >= (1u << 17) && shape.n >= 1024 && shape.n <= (1u << 25) &&
		       __builtin_cpu_supports("avx2");
	return shape.n >= (1u << 13) && shape.n <= (1u << 25) && __builtin_cpu_supports("avx2");
}

#pragma GCC push_options
#pragma GCC optimize("O3,no-unroll-loops,schedule-insns,sched-pressure,no-expensive-optimizations")
_Pragma("GCC target(\"avx2\")")

using U = unsigned;
using V = U __attribute__((vector_size(32)));
using L = unsigned long long __attribute__((vector_size(32)));
constexpr U P = 998244353, radix = 65536, midpoint = 32768, quotient = (P - 1) / radix;
constexpr U mult(U a, U b) { return std::uint64_t(a) * b % P; }
constexpr U power(U a, U n) {
	U r = 1;
	for (; n; n >>= 1, a = mult(a, a))
		if (n & 1) r = mult(r, a);
	return r;
}
inline V broadcast(U x) { return V(_mm256_set1_epi32(x)); }
inline V load(const U *p) { return V(_mm256_load_si256((const __m256i *)p)); }
inline void store(U *p, V x) { _mm256_store_si256((__m256i *)p, __m256i(x)); }
inline V dot(V x, V y) { return V(_mm256_madd_epi16(__m256i(x), __m256i(y))); }
template <U modulus = P> inline V shrink(V x) { return dot(x ^ midpoint, broadcast(radix * 2 - modulus / radix)); }
inline V fold(V x) { return x - V(_mm256_sign_epi32(_mm256_set1_epi32(P), __m256i(x))); }
constexpr U bias = P / 2;
constexpr U root4 = power(3, (P - 1) / 4), root8 = power(3, (P - 1) / 8), root8_cubed = mult(root8, root4);
template <U modulus = P> constexpr U center(U a) { return a > modulus / 2 ? a - modulus : a; }

inline V multiply_factor(V x, V lo, V hi) {
	x ^= midpoint;
	return dot(x, hi) + shrink(dot(x, lo));
}
#if defined(__AVX512VNNI__) && defined(__AVX512BW__) && defined(__AVX512DQ__)
using W = U __attribute__((vector_size(64)));
inline W load_wide(const U *p) { return W(_mm512_loadu_si512(p)); }
inline void store(U *p, W x) { _mm512_storeu_si512(p, __m512i(x)); }
inline W dot(W x, W y) { return W(_mm512_madd_epi16(__m512i(x), __m512i(y))); }
inline W shrink(W x) { return dot(x ^ midpoint, W{} + (radix * 2 - quotient)); }
inline W fold(W x) {
	auto p = _mm512_mask_set1_epi32(_mm512_set1_epi32(P), _mm512_movepi32_mask(__m512i(x)), -int(P));
	return x - W(_mm512_maskz_mov_epi32(_mm512_test_epi32_mask(__m512i(x), __m512i(x)), p));
}
inline W multiply_factor(W x, W lo, W hi) {
	x ^= midpoint;
	return W(_mm512_dpwssd_epi32(__m512i(dot(x, hi)), __m512i(dot(x, lo) ^ midpoint),
	                            _mm512_set1_epi32(radix * 2 - quotient)));
}
#else
using W = V;
inline W load_wide(const U *p) { return load(p); }
#endif
inline W minimum(W x, W y) { return x < y ? x : y; }
constexpr std::size_t lanes = sizeof(W) / sizeof(U);

struct Factor {
	U lo, hi;
	template <U modulus = P> static constexpr Factor make(U r) {
		U a = center<modulus>(r), b = center<modulus>(std::uint64_t(r) * radix % modulus);
		return {U(std::uint16_t(a)) + (b << 16), ((a + midpoint) >> 16) | ((b + midpoint) & 0xffff0000)};
	}
	template <class T> T operator()(T x) const { return multiply_factor(x, T{} + lo, T{} + hi); }
	V unshifted(V x) const {
		x ^= midpoint;
		return dot(x, broadcast(hi)) + shrink(dot(x, broadcast(lo)) + midpoint);
	}
};
struct Node {
	Factor v, w, t;
};
template <U modulus = P> inline V shift(V x, U r) {
	return dot(V(_mm256_add_epi16(__m256i(x), _mm256_set1_epi32(r + midpoint))),
			   broadcast(radix * 2 - modulus / radix));
}
struct Row {
	V x, y, z, t;
};
[[gnu::always_inline]] inline Row first(const U *a, U s, Factor v) {
	V p = load(a), q = load(a + s), u = load(a + 2 * s), r = load(a + 3 * s);

	V x = shrink(p), y = shrink(q), e = v(u), f = v(r);
	return {x + e + (midpoint - bias), y + f + (midpoint - bias), x - e + (midpoint + bias),
	        y - f + (midpoint + bias)};
}
template <bool unscaled = false>
[[gnu::always_inline]] inline void forward(U *a, std::size_t s, Node n) {
	constexpr U offset = unscaled ? 0 : midpoint;
	for (std::size_t j = 0; j < s; j += 8) {
		V x = shrink(load(a + j)), y = shrink(load(a + j + s)), z = n.v(load(a + j + 2 * s)),
		  t = n.v(load(a + j + 3 * s));
		V p = shift(x + z, 0u - bias), q = shift(x - z, bias), e = n.w(y + t + (midpoint - bias)),
		  f = n.t(y - t + (midpoint + bias));
		store(a + j, p + e + (offset + 1));
		store(a + j + s, p - e + offset);
		store(a + j + 2 * s, q + f + (offset + 1));
		store(a + j + 3 * s, q - f + offset);
	}
}
[[gnu::always_inline]] inline Row merge(V a, V b, V c, V e, Node n) {
	V x = shrink(~(a + b)), y = n.w(a - b + midpoint);
	V z = shrink(~(c + e)), t = n.t(c - e + midpoint);
	return {shrink(~(x + z)), shrink(~(y + t)), n.v(x - z + midpoint), n.v(y - t + midpoint)};
}
[[gnu::always_inline]] inline void backward(U *a, std::size_t s, Node n) {
	for (std::size_t j = 0; j < s; j += 8) {
		auto [x, y, z, t] = merge(load(a + j), load(a + j + s), load(a + j + 2 * s), load(a + j + 3 * s), n);
		store(a + j, x);
		store(a + j + s, y);
		store(a + j + 2 * s, z);
		store(a + j + 3 * s, t);
	}
}
inline L mul32(V x, V y) { return L(_mm256_mul_epi32(__m256i(x), __m256i(y))); }
template <U modulus = P> inline L reduce(L a) {
	static_assert(modulus % radix == 1);
	return a + mul32(V(mul32(V(a), broadcast(modulus - 2))), broadcast(modulus));
}
template <U modulus> [[gnu::always_inline]] inline V raw_product(const U *a, const U *b) {
	L x{}, y{};
#pragma GCC unroll 8
	for (int i = 0; i < 8; i++) {
		V u = broadcast(a[i]);
		x += mul32(u, V(_mm256_loadu_si256((const __m256i *)(b + 8 - i))));
		y += mul32(u, V(_mm256_loadu_si256((const __m256i *)(b + 9 - i))));
	}
	return V(_mm256_blend_epi32(__m256i(reduce<modulus>(x) >> 32), __m256i(reduce<modulus>(y)), 0xaa));
}
[[gnu::always_inline]] inline V product(const U *a, const U *b) { return fold(raw_product<P>(a, b)); }
[[gnu::always_inline]] inline void finish_leaf(U *a, const U *l, const U *b, Node n, Node r) {
	V x = product(l, b), y = product(l + 8, b + 16), z = product(l + 16, b + 32), t = product(l + 24, b + 48);
	V p = n.w(x - y + midpoint), q = shrink(x + y), u = n.t(z - t + midpoint), v = shrink(z + t);
	store(a, shrink(~(p + u)));
	store(a + 8, shrink(~(q + v)));
	store(a + 16, r.v(p - u + midpoint));
	store(a + 24, r.v(q - v + midpoint));
}
template <int rows> struct alignas(64) Block {
	U temp[rows * 96];
	[[gnu::always_inline]] inline void pack(U k, const U *a, const U *b, Node n, Node r) {
		U *left = temp + rows * 64 + 32 * k, *right = temp + 64 * k;
		V a1 = shrink(load(a)), a2 = shrink(load(a + 8)), a3 = n.v(load(a + 16)), a4 = n.v(load(a + 24));
		V x = shift(a1 + a3, 0u - bias), y = a2 + a4 + (midpoint - bias), z = shift(a1 - a3, bias),
		  t = a2 - a4 + (midpoint + bias);
		auto [u, v, w, s] = first(b, 8, n.v);
		auto prepare = [](U *o, U *p, V x, V y, V u, V v, Factor c, Factor ic) {
			V h = x, f = c(y);
			store(o, shrink(h + f + (midpoint + 1)));
			store(o + 8, shrink(h - f + midpoint));
			V e = shrink(u), g = c.unshifted(v), j = shrink(v), l = ic.unshifted(u);
			store(p, e + g);
			store(p + 8, j - l);
			store(p + 16, e - g);
			store(p + 24, j + l);
		};
		prepare(left, right, x, y, u, v, n.w, r.w);
		prepare(left + 16, right + 32, z, t, w, s, n.t, r.t);
	}
	[[gnu::always_inline]] inline void finish(U k, U *a, Node n, Node r) {
		const auto l = temp + rows * 64 + 32 * k, b = temp + 64 * k;
		finish_leaf(a, l, b, n, r);
	}
};
constexpr U add(U a, U b) {
	U x = a + b;
	return x < P ? x : x - P;
}
constexpr U sub(U a, U b) { return a >= b ? a - b : a + P - b; }

constexpr U half(U x) { return (x + P * (x & 1)) / 2; }
constexpr U inverse_radix = P - quotient;
constexpr U unshift(U y) { return mult(radix, sub(y, bias)); }
constexpr U shift_value(U x) { return add(mult(inverse_radix, x), bias); }
constexpr U scale_value(U x, U v) { return add(mult(sub(x, midpoint), v), bias); }
template <U modulus = P> constexpr U value(Factor k) {
	int x = std::int16_t(k.lo) + std::int16_t(k.hi) * int(radix);
	return x < 0 ? x + modulus : x;
}
constexpr Factor unscaled(Factor k) { return Factor::make(mult(value(k), radix)); }
struct Shift {
	U f, b;
};
struct Offsets {
	U a, b, c, d;
};
struct Stage {
	Node f, g;
	Shift subnode[4];
	Offsets before, after;
	template <bool leaves> void prepare(Node forward, Node backward, Shift at) {
		U u = value(forward.v), w = value(forward.w), t = value(forward.t);
		f = leaves ? forward : Node{forward.v, unscaled(forward.w), unscaled(forward.t)};
		g = leaves ? backward : Node{unscaled(backward.v), backward.w, backward.t};
		U a = shift_value(at.f), c = scale_value(at.f, mult(u, inverse_radix));
		auto left = add(a, c), right = sub(a, c);
		auto run = [&](int i, U x, U w) {
			U p = leaves ? shift_value(x) : x, r = scale_value(x, leaves ? mult(w, inverse_radix) : w);
			subnode[i].f = add(p, r);
			subnode[i + 1].f = sub(p, r);
		};
		run(0, left, w);
		run(2, right, t);
		if constexpr (leaves) {
			auto correction = [](U x) { return center(sub(midpoint, x)); };
			before = {correction(subnode[0].f), correction(subnode[1].f), correction(subnode[2].f),
			          correction(subnode[3].f)};
			U x = shift_value(P - 1), y = scale_value(0, mult(value(backward.w), inverse_radix)),
			  z = scale_value(0, mult(value(backward.t), inverse_radix));
			auto post = [&](U x) { return center(sub(at.b, x)); };
			U v = mult(value(backward.v), inverse_radix);
			after = {post(shift_value(add(x, x))), post(shift_value(add(y, z))), post(scale_value(0, v)),
			         post(scale_value(sub(z, y), v))};
		} else {
			U diff = sub(midpoint, mult(u, sub(at.b, bias)));
			auto backward4 = [&](int i, U x, U w) {
				U s = unshift(x), r = sub(midpoint, mult(w, s));
				subnode[i].b = half(sub(s, r));
				subnode[i + 1].b = half(add(s, r));
			};
			backward4(0, half(sub(at.b, diff)), w);
			backward4(2, half(add(at.b, diff)), t);
		}
	}
};
template <bool edge, bool guard = true>
[[gnu::noinline]] void forward4(U *a, std::size_t s, Node n, Offsets p = {}) {
	for (std::size_t j = 0; j < s; j += lanes) {
		W x = shrink(load_wide(a + j)), y = shrink(load_wide(a + s + j)), z = n.v(load_wide(a + 2 * s + j)),
		  t = n.v(load_wide(a + 3 * s + j));
		W u = x + z, v = x - z, w = n.w(y + t), h = n.t(y - t);
		if constexpr (edge) {
			u = shrink(u);
			v = shrink(v);
			store(a + j, u + w + p.a);
			store(a + j + s, u - w + p.b);
			store(a + j + 2 * s, v + h + p.c);
			store(a + j + 3 * s, v - h + p.d);
		} else {
			if constexpr (guard) {
				u = fold(u);
				v = fold(v);
			}
			store(a + j, u + w);
			store(a + j + s, u - w);
			store(a + j + 2 * s, v + h);
			store(a + j + 3 * s, v - h);
		}
	}
}
template <bool edge> [[gnu::noinline]] void backward4(U *a, std::size_t s, Node n, Offsets p = {}) {
	for (std::size_t j = 0; j < s; j += lanes) {
		W a0 = load_wide(a + j), a1 = load_wide(a + s + j), a2 = load_wide(a + 2 * s + j), a3 = load_wide(a + 3 * s + j);
		W x = shrink(a0 + a1), y = n.w(a1 - a0), z = shrink(a2 + a3), t = n.t(a3 - a2);
		W u = x + z, v = y + t, w = n.v(z - x), h = n.v(t - y);
		if constexpr (edge) {
			store(a + j, shrink(u) + p.a);
			store(a + j + s, shrink(v) + p.b);
			store(a + j + 2 * s, fold(w + p.c));
			store(a + j + 3 * s, fold(h + p.d));
		} else {
			store(a + j, u);
			store(a + j + s, fold(v));
			store(a + j + 2 * s, w);
			store(a + j + 3 * s, h);
		}
	}
}

inline U bound(Factor factor, U value) {
	U x = std::abs(std::int16_t(factor.hi)), y = std::abs(std::int16_t(factor.hi >> 16));
	return bias + midpoint + x * midpoint + y * ((value + radix - 1) >> 16);
}
inline bool large(Node n) {
	U e = bias + midpoint + bound(n.v, 2147483647);
	return e + std::max(bound(n.w, e), bound(n.t, e)) > 2147483647;
}
struct BroadcastFactor {
	W lo, hi;
	BroadcastFactor(Factor k) : lo(W{} + k.lo), hi(W{} + k.hi) {}
	W operator()(W x) const { return multiply_factor(x, lo, hi); }
};
struct BroadcastNode {
	BroadcastFactor v, w, t;
	BroadcastNode(Node n) : v(n.v), w(n.w), t(n.t) {}
};
struct RadixEight {
	BroadcastFactor v;
	BroadcastNode n[2];
	template <bool raw, bool guard> [[gnu::noinline]] void forward(U *__restrict__ a, std::size_t stride) const {
		for (std::size_t i = 0; i < stride; i += lanes) {
			auto t = [&](int j) {
				W x = load_wide(a + i + stride * j);
				W p = raw ? x : shrink(x), q = v(load_wide(a + i + stride * (4 + j)));
				return std::array<W, 2>{p + q, p - q};
			};
			auto r0 = t(0), r2 = t(2), r1 = t(1), r3 = t(3);
			auto step = [&](int k) {
				W x = shrink(r0[k]), y = shrink(r1[k]), z = n[k].v(r2[k]), t = n[k].v(r3[k]);
				W u = guard ? fold(x + z) : x + z, h = guard ? fold(x - z) : x - z, p = n[k].w(y + t),
				  q = n[k].t(y - t);
				U *to = a + i + 4 * k * stride;
				store(to, u + p);
				store(to + stride, u - p);
				store(to + stride * 2, h + q);
				store(to + stride * 3, h - q);
			};
			step(0);
			step(1);
		}
	}
	[[gnu::noinline]] void inverse(U *__restrict__ a, std::size_t stride) const {
		for (std::size_t i = 0; i < stride; i += lanes) {
			auto q = [&](int j) {
				U *p = a + i + j * stride * 2;
				W x = load_wide(p), y = load_wide(p + stride);
				const BroadcastFactor &z = j & 1 ? n[j / 2].t : n[j / 2].w;
				return std::array<W, 2>{shrink(x + y), z(y - x)};
			};
			auto r = q(0), s = q(1), t = q(2), u = q(3);
			auto step = [&](int k) {
				auto fix = [&](W x) { return k ? fold(x) : x; };
				auto put = [&](int j, W x, W y) {
					store(a + i + stride * j, shrink(x + y));
					store(a + i + stride * (j + 4), v(y - x));
				};
				put(k, fix(r[k] + s[k]), fix(t[k] + u[k]));
				put(k + 2, n[0].v(s[k] - r[k]), n[1].v(u[k] - t[k]));
			};
			step(0);
			step(1);
		}
	}
};

template <bool square = false> struct Engine {
	Factor *r;
	Node f(std::size_t k) const { return {r[k], r[2 * k], r[2 * k + 1]}; }
	Node g(U k) const {
		if (!k) return {Factor::make(P - 1), Factor::make(P - 1), Factor::make(root4)};
		auto j = k ^ (std::bit_floor(k) - 1);
		return {r[j], r[2 * j + 1], r[2 * j]};
	}
	[[gnu::noinline]] void finish_blocks(U *a, U *b, U n, U k) const {
		if (!k) {
			leaves<true>(a, b, n, k);
			return;
		}
		leaves<false>(a, b, n, k);
	}
	template <bool first_block>
	[[gnu::noipa]] void leaves(U *__restrict__ a, U *__restrict__ b, std::size_t n, std::size_t k) const {
		constexpr int m = 2;
		const Factor *table = r;
		std::size_t reversed = k ? (k ^ (std::bit_floor(k) - 1)) : 0;
		for (std::size_t h = 0; h < n; h += m * 32) {
			auto rev = [&](std::size_t j) {
				if constexpr (first_block) return g(k + j);
				std::size_t z = reversed - j;
				return Node{table[z], table[2 * z + 1], table[2 * z]};
			};
			Block<m> t;

#pragma GCC unroll 2
			for (int j = 0; j < m; ++j)
				t.pack(j, a + h + 32 * j, (square ? a : b) + h + 32 * j, f(k + j), rev(j));

			asm volatile("" : "+m"(t.temp));
#pragma GCC unroll 2
			for (int j = 0; j < m; ++j) t.finish(j, a + h + 32 * j, f(k + j), rev(j));
			k += m;
			if constexpr (!first_block) reversed -= m;
		}
	}
	template <U n, bool rev> [[gnu::noipa]] void series(U *a, U *b, U k) const {
		constexpr U s = n / 4;
		for (std::size_t i = 0; i < 2048; i += n, k++) {
			if constexpr (rev) backward(a + i, s, g(k));
			else {
				auto node = f(k);
				forward(a + i, s, node);
				if constexpr (!square) forward(b + i, s, node);
			}
		}
	}
	[[gnu::noinline]] void tile(U *a, U *b, U n, U k) const {
		series<512, false>(a, b, k * 4);
		series<128, false>(a, b, k * 16);
		finish_blocks(a, b, n, k * 64);
		series<128, true>(a, b, k * 16);
		series<512, true>(a, b, k * 4);
	}
	void solve(U *a, U *b, U n, U k, Shift sh) const {
		U s = n / 4;
		Stage p;
		if (n <= 2048) {
			p.prepare<true>(f(k), g(k), sh);
			forward4<true>(a, s, p.f, p.before);
			if constexpr (!square) forward4<true>(b, s, p.f, p.before);
			tile(a, b, n, k);
			backward4<true>(a, s, p.g, p.after);
			return;
		}
		p.prepare<false>(f(k), g(k), sh);
		if (large(p.f)) {
			forward4<false>(a, s, p.f);
			if constexpr (!square) forward4<false>(b, s, p.f);
		} else {
			forward4<false, false>(a, s, p.f);
			if constexpr (!square) forward4<false, false>(b, s, p.f);
		}
		for (U i = 0; i < 4; i++) solve(a + s * i, b + s * i, s, 4 * k + i, p.subnode[i]);
		backward4<false>(a, s, p.g);
	}
	template <int step> void eight(U *a, U *b, U n, U k, Shift sh) const {
		U s = n / 8;
		Factor v = r[k], u = g(k).v;
		U total = unshift(sh.b), dif = sub(midpoint, mult(value(v), total));
		U l = step == 0 ? sh.f : shift_value(sh.f),
		  h = scale_value(sh.f, step == 0 ? value(v) : mult(value(v), inverse_radix));
		Stage p[2];
		p[0].prepare<false>(f(2 * k), g(2 * k), {add(l, h), half(sub(total, dif))});
		p[1].prepare<false>(f(2 * k + 1), g(2 * k + 1), {sub(l, h), half(add(total, dif))});
		RadixEight forward{step ? v : unscaled(v), {p[0].f, p[1].f}}, backward{u, {p[0].g, p[1].g}};
		if (large(p[0].f) || large(p[1].f)) {
			forward.forward<step == 0, true>(a, s);
			if constexpr (!square) forward.forward<step == 0, true>(b, s);
		} else {
			forward.forward<step == 0, false>(a, s);
			if constexpr (!square) forward.forward<step == 0, false>(b, s);
		}
		for (U i = 0; i < 8; i++) {
			auto sh = p[i / 4].subnode[i % 4];
			if constexpr (step == 1) eight<2>(a + s * i, b + s * i, s, 8 * k + i, sh);
			else if constexpr (step == 0) {
				if (s >= (1 << 17)) eight<1>(a + s * i, b + s * i, s, 8 * k + i, sh);
				else solve(a + s * i, b + s * i, s, 8 * k + i, sh);
			} else solve(a + s * i, b + s * i, s, 8 * k + i, sh);
		}
		backward.inverse(a, s);
	}
	template <U modulus = P, U initial = 1> void init(U len) {
		static_assert(modulus == P || modulus == 33292289);
		r[0] = Factor::make<modulus>(initial);
		for (U k = 1; k < len; k *= 2) {
			U w = ntt_mod_detail::power<modulus>(3, (modulus - 1) / (4 * k));
			auto step = Factor::make<modulus>(std::uint64_t(w) * radix % modulus);
			if (k < 4) {
				for (U i = 0; i < k; i++) {
					r[i + k] = Factor::make<modulus>(std::uint64_t(value<modulus>(r[i])) * w % modulus);
				}
				continue;
			}
			for (U i = 0; i < k; i += 4) {
				auto transpose = [&](V x) {
					auto order = _mm256_setr_epi8(0, 1, 4, 5, 2, 3, 6, 7, 8, 9, 12, 13, 10, 11, 14, 15, 0, 1, 4, 5,
					                              2, 3, 6, 7, 8, 9, 12, 13, 10, 11, 14, 15);
					return V(_mm256_shuffle_epi8(__m256i(x), order));
				};
				V data;
				std::memcpy(&data, r + i, sizeof(data));
				auto x = transpose(data);
				V v = dot(x, broadcast(step.hi)) + shrink<modulus>(dot(x, broadcast(step.lo)));
				v = V(_mm256_min_epu32(__m256i(v), __m256i(v + modulus)));
				V result = transpose((v + (midpoint - modulus / 2)) ^ midpoint);
				std::memcpy(r + k + i, &result, sizeof(result));
			}
		}
	}
};
template <bool full = false> [[gnu::noinline]] void enter8(U *a, std::size_t s) {
	constexpr Factor i = Factor::make(mult(root4, radix)), w1 = Factor::make(root4), w2 = Factor::make(root8),
	                 w3 = Factor::make(root8_cubed);
	for (std::size_t j = 0; j < s; j += lanes) {
		W x = load_wide(a + j), y = load_wide(a + j + s), z = load_wide(a + j + 2 * s), t = load_wide(a + j + 3 * s);
		W dx = x, dy = y, dz = z, dt = t;
		if constexpr (full) {
			auto extend = [&](U k, W &sum, W &diff) {
				W high = load_wide(a + j + k * s);
				diff -= high;
				sum += high;
				sum = minimum(sum, sum - P);
			};
			extend(4, x, dx);
			extend(5, y, dy);
			extend(6, z, dz);
			extend(7, t, dt);
		}
		W u = i(dz), v = i(dt);
		auto join = [&](U k, W p, W q) {
			store(a + j + 2 * k * s, p + q);
			store(a + j + (2 * k + 1) * s, p - q);
		};
		join(0, shrink(x + z), shrink(y + t));
		join(1, shrink(x - z), w1(y - t));
		join(2, shrink(dx + u), w2(dy + v));
		join(3, shrink(dx - u), w3(dy - v));
	}
}
template <bool full = true> [[gnu::noinline]] void enter4(U *a, std::size_t s) {
	constexpr Factor c = Factor::make(root4);
	for (std::size_t j = 0; j < s; j += lanes) {
		W x = load_wide(a + j), y = load_wide(a + j + s);
		W z = full ? load_wide(a + j + 2 * s) : W{}, t = full ? load_wide(a + j + 3 * s) : W{};
		W u = shrink(x + z), v = shrink(y + t), p = shrink(x - z), q = c(y - t);
		store(a + j, u + v);
		store(a + j + s, u - v);
		store(a + j + 2 * s, p + q);
		store(a + j + 3 * s, p - q);
	}
}
struct Head {
	Shift before[8];
	Factor sc, si;
	explicit Head(U q, U offset = midpoint)
		: sc(Factor::make(mult(q, radix))), si(Factor::make(mult(mult(q, root4), radix))) {
		U iq0 = power(q, P - 2);
		U sum = add(midpoint, mult(iq0, sub(offset, bias)));
		U z = add(midpoint, mult(iq0, P - bias)), t = add(midpoint, mult(mult(iq0, P - root4), P - bias));
		U target[] = {sum, 0, half(sub(z, t)), half(add(z, t))};
		U alpha = scale_value(0, root4);
		constexpr U roots[] = {1, root4, root8, root8_cubed};
		for (U i = 0; i < 4; i++) {
			U x = i < 2 ? 0 : (i == 2 ? alpha : P - alpha);
			U p = shift_value(x), r = i ? scale_value(x, mult(roots[i], inverse_radix)) : shift_value(x);
			U v = unshift(target[i]), w = sub(midpoint, mult(roots[i], v));
			before[2 * i] = {add(p, r), half(sub(v, w))};
			before[2 * i + 1] = {sub(p, r), half(add(v, w))};
		}
	}
};
template <bool canonical = true> [[gnu::noinline]] inline void leave8(U *a, std::size_t s, Factor q, Factor qi) {
	constexpr Factor v0 = Factor::make(P - 1), v1 = Factor::make(root4), v2 = Factor::make(root8_cubed),
	                 v3 = Factor::make(root8);
	for (std::size_t j = 0; j < s; j += lanes) {
		auto get = [&](U i, Factor v) {
			W x = load_wide(a + j + 2 * i * s), y = load_wide(a + j + (2 * i + 1) * s);
			return std::array<W, 2>{shrink(x + y), v(y - x)};
		};
		auto save = [&](U i, W x, W y, W z, W t) {
			W p = q(x + y), r = q(x - y), u = q(z + t), v = qi(t - z);
			auto canon = [&](W x) {
				if constexpr (!canonical) return x;
				x = shrink(x);
				return minimum(x, x + P);
			};
			store(a + j + i * s, canon(p + u));
			store(a + j + (i + 4) * s, canon(p - u));
			store(a + j + (i + 2) * s, canon(r + v));
			store(a + j + (i + 6) * s, canon(r - v));
		};
		auto h = get(0, v0), i = get(1, v1), k = get(2, v2), l = get(3, v3);
		save(0, h[0], i[0], k[0], l[0]);
		save(1, h[1], i[1], k[1], l[1]);
	}
}
[[gnu::noinline]] inline void leave4(U *a, std::size_t s, Factor q) {
	constexpr Factor v0 = Factor::make(P - 1), v1 = Factor::make(root4);
	for (std::size_t j = 0; j < s; j += lanes) {
		W x = load_wide(a + j), y = load_wide(a + j + s), z = load_wide(a + j + 2 * s), t = load_wide(a + j + 3 * s);
		W u = shrink(x + y), v = v0(y - x), p = shrink(z + t), r = v1(t - z);
		auto put = [&](U i, W x) {
			x = shrink(q(x));
			store(a + j + i * s, minimum(x, x + P));
		};
		put(0, u + p);
		put(1, v + r);
		put(2, u - p);
		put(3, v - r);
	}
}
template <bool square = false>
inline void multiply_impl(U *a, U *b, U n, U m, U len, U *roots) {
	assert(n && m && len >= (1 << 13) && len <= (1 << 25) && std::has_single_bit(len) && n + m - 1 <= len);
	auto constant = [](const U *x, U k) {
		return std::all_of(x + 1, x + k, [&](U v) { return v == *x; });
	};
	const bool flat_a = constant(a, n), flat_b = square ? flat_a : constant(b, m);
	if (flat_a && flat_b) {
		U value = mult(*a, *b), shorter = std::min(n, m), large = std::max(n, m);
		V row;
		for (U i = 0; i < 8; ++i) row[i] = mult(value, i + 1);
		U i = 0, step = mult(value, 8);
		for (; i + 8 <= shorter; i += 8) {
			store(a + i, row);
			row += step;
			row = V(_mm256_min_epu32(__m256i(row), __m256i(row - P)));
		}
		for (; i < shorter; ++i) a[i] = mult(value, i + 1);
		std::fill(a + shorter, a + large, a[shorter - 1]);
		std::reverse_copy(a, a + shorter - 1, a + large);
		return;
	}
	if (flat_a || flat_b) {
		const U *x = flat_a ? b : a;
		U size = flat_a ? m : n, width = flat_a ? n : m, c = flat_a ? *a : *b, sum = 0;
		if (!c) {
			std::fill_n(a, n + m - 1, 0);
			return;
		}
		for (U i = 0; i < size; ++i) {
			sum = add(sum, mult(x[i], c));
			a[i] = sum;
		}
		std::fill_n(a + size, width - 1, a[size - 1]);
		for (U i = n + m - 1; i-- > width;) a[i] = sub(a[i], a[i - width]);
		return;
	}
	auto w = roots ? fps_detail::FpsWords{} : fps_detail::allocate_fps_words(len / 8);
	static_assert(sizeof(Factor) == 2 * sizeof(U));
	Engine<square> eng{::new (static_cast<void *>(roots ? roots : w.get())) Factor[len / 16]};
	eng.init(len / 16);
	const bool high = len >= (1 << 19);
	const bool wide = (std::countr_zero(len) % 2 != 0) == high;
	U parts = wide ? 8 : 4, s = len / parts;
	auto prepare = [&](U *z, U count) {
		if (count <= len / 2) {
			std::fill(z + count, z + len / 2, 0);
			if (wide) enter8(z, s);
			else enter4<false>(z, s);
		} else {
			std::fill(z + count, z + len, 0);
			if (wide) enter8<true>(z, s);
			else enter4(z, s);
		}
	};
	prepare(a, n);
	if constexpr (!square) prepare(b, m);
	U steps = std::countr_zero(s);
	U scale = high ? 3 * (steps / 2) + 14 + (s >= (1 << 20) ? 3 : 0) : 31 + 3 * ((steps - 11) / 2);
	Head head(P - mult(power(len / 8, P - 2), power(radix, scale)));
	for (U i = 0; i < parts; i++) {
		if (high) eng.template eight<0>(a + i * s, b + i * s, s, i, head.before[i]);
		else eng.solve(a + i * s, b + i * s, s, i, head.before[i]);
	}

	if (wide) leave8(a, s, head.sc, head.si);
	else leave4(a, s, head.sc);
}

inline void multiply(U *a, U *b, U n, U m, U len) {
	multiply_impl(a, b, n, m, len, nullptr);
}

struct ShortPlan {
	U len, parts, s;
	U *windows;
	Engine<> engine;
	Stage stages[8];
	Head head;

	ShortPlan(U *b, U len, U *work) : len(len), parts(std::countr_zero(len) % 2 ? 4 : 8), s(len / parts),
		windows(work + len / 8), engine{::new (static_cast<void *>(work)) Factor[len / 16]},
		head(P - mult(power(len / 8, P - 2), power(radix, 3 * std::countr_zero(s) - 2))) {
		engine.init(len / 16);
		for (U i = 0; i < parts; i++) stages[i].prepare<true>(engine.f(i), engine.g(i), head.before[i]);
		transform(b);
		for (U j = 0; j < len; j += 32) {
			Block<1> t;
			t.pack(0, b + j, b + j, engine.f(j / 32), engine.g(j / 32));
			for (U i = 0; i < 64; i += 8) store(windows + 2 * j + i, shrink(load(t.temp + i) + midpoint));
		}
	}
	template <bool rev> [[gnu::noipa]] void series(U *a, U size) const {
		for (U j = 0, k = 0; j < len; j += size, ++k) {
			if constexpr (rev) backward(a + j, size / 4, engine.g(k));
			else forward(a + j, size / 4, engine.f(k));
		}
	}
	void transform(U *a) const {
		if (parts == 4) enter4(a, s);
		else enter8<true>(a, s);
		for (U i = 0; i < parts; i++) forward4<true>(a + i * s, s / 4, stages[i].f, stages[i].before);
		for (U size = s / 4; size >= 128; size /= 4) series<false>(a, size);
	}
	[[gnu::noipa]] void products(U *a) const {
		for (U i = 0; i < len; i += 512) {
			for (U j = i; j < i + 512; j += 32) forward<true>(a + j, 8, engine.f(j / 32));
			for (U j = i; j < i + 512; j += 32)
				finish_leaf(a + j, a + j, windows + 2 * j, engine.f(j / 32), engine.g(j / 32));
		}
	}
	void multiply(U *a) const {
		transform(a);
		products(a);
		for (U size = 128; size < s; size *= 4) series<true>(a, size);
		for (U i = 0; i < parts; i++) backward4<true>(a + i * s, s / 4, stages[i].g, stages[i].after);
		if (parts == 4) leave4(a, s, head.sc);
		else leave8(a, s, head.sc, head.si);
	}
};

template <class Read, class Write, class Apply>
inline void overlap_add(std::size_t n, std::size_t m, Read read, Write write, U *row, std::size_t len, Apply apply) {
	const auto block = len - m + 1;
	auto carry = row + len;
	std::fill_n(carry, m - 1, 0);
	for (std::size_t i = 0; i < n; i += block) {
		auto count = std::min(block, n - i);
		read(i, row, count);
		std::fill(row + count, row + len, 0);
		apply(row);
		for (std::size_t j = 0; j < m - 1; ++j) {
			auto z = row[j] + carry[j];
			row[j] = z < P ? z : z - P;
		}
		write(i, row, count);
		std::copy_n(row + count, m - 1, carry);
	}
	write(n, carry, m - 1);
}

template <class Read, class Write>
inline void multiply_blocks(U *b, std::size_t n, std::size_t m, const ConvolutionShape &shape, Read read, Write write) {
	assert(shape.blocked && shape.n >= 1024 && shape.n <= (1 << 25) && n >= m);
	if (shape.n <= max_block) {
		const auto len = m <= 2048 ? 8 * std::bit_ceil(U(m)) :
		                 std::clamp(std::bit_ceil(3 * U(m)), 16384u, max_block);
		auto buffer = fps_detail::allocate_fps_words(3 * len + len / 8 + m);
		auto row = buffer.get() + 2 * len + len / 8;
		std::copy_n(b, m, row);
		std::fill(row + m, row + len, 0);
		ShortPlan plan(row, len, buffer.get());
		return overlap_add(n, m, read, write, row, len, [&](U *p) { plan.multiply(p); });
	}
	Blocked<P, 3> plan(shape.n);
	std::fill(b + m, b + shape.n, 0);
	plan.forward(b);
	auto buffer = fps_detail::allocate_fps_words(shape.n + m);
	overlap_add(n, m, read, write, buffer.get(), shape.n, [&](U *p) { plan.multiply(p, b); });
}

inline void multiply_blocks(U *a, U *b, std::size_t n, std::size_t m, const ConvolutionShape &shape) {
	auto read = [&](std::size_t i, U *p, std::size_t count) { std::copy_n(a + i, count, p); };
	auto write = [&](std::size_t i, const U *p, std::size_t count) { std::copy_n(p, count, a + i); };
	multiply_blocks(b, n, m, shape, read, write);
}

template <class T>
inline U normalize(T x) {
	if constexpr (std::integral<T> && sizeof(T) > 4) return residue(x, P);
	else {
		U r;
		if constexpr (!std::integral<T>) r = U(x.val());
		else if constexpr (std::is_signed_v<T>) r = U(x) + (x < 0 ? 3 * P : 0);
		else r = U(x);
		if constexpr (!std::integral<T> || !std::is_signed_v<T>) r = std::min(r, r - 4 * P);
		r = std::min(r, r - 2 * P);
		return std::min(r, r - P);
	}
}

inline V combine_low(__m256i a, __m256i b) {
	return V(_mm256_castps_si256(_mm256_shuffle_ps(_mm256_castsi256_ps(a), _mm256_castsi256_ps(b), 0x88)));
}
inline V reduce_once(V x, U d) {
	return V(_mm256_min_epu32(__m256i(x), __m256i(x - d)));
}
constexpr U word_radix = (1ULL << 32) % P;
inline __m256i high_residue(__m256i a) {
	constexpr U q = (std::uint64_t(word_radix) << 32) / P;
	auto est = _mm256_srli_epi64(_mm256_mul_epu32(a, _mm256_set1_epi32(q)), 32);
	return _mm256_sub_epi32(_mm256_mul_epu32(a, _mm256_set1_epi32(word_radix)),
	                        _mm256_mul_epu32(est, _mm256_set1_epi32(P)));
}
[[gnu::always_inline]] inline V narrow64(const void *p, bool is_signed) {
	constexpr U correction = P - mult(word_radix, word_radix);
	static_assert(4ULL * P + correction < (1ULL << 32));
	const auto ptr = static_cast<const __m256i_u *>(p);
	auto x = _mm256_loadu_si256(ptr), y = _mm256_loadu_si256(ptr + 1);
	auto u = _mm256_srli_epi64(x, 32), v = _mm256_srli_epi64(y, 32);
	V lo = reduce_once(reduce_once(combine_low(x, y), 4 * P), 2 * P);
	V z = lo + combine_low(high_residue(u), high_residue(v));
	if (is_signed) {
		z += V(_mm256_srai_epi32(__m256i(combine_low(u, v)), 31)) & correction;
		z = reduce_once(z, 4 * P);
	}
	z = reduce_once(reduce_once(z, 2 * P), P);
	return V(_mm256_permute4x64_epi64(__m256i(z), 0xd8));
}
template <bool stream, class T>
inline void convert(U *out, const T *in, std::size_t size) {
	std::size_t i = 0;
	if constexpr (std::integral<T> && sizeof(T) == 8) {
		for (; i + 8 <= size; i += 8) {
			auto x = narrow64(in + i, std::is_signed_v<T>);
			if constexpr (stream) _mm256_stream_si256(reinterpret_cast<__m256i *>(out + i), __m256i(x));
			else store(out + i, x);
		}
	} else if constexpr (stream && sizeof(T) <= 4) {
		for (; i + 16 <= size; i += 16) {
			alignas(32) U x[16];
			for (int j = 0; j < 16; ++j) x[j] = normalize(in[i + j]);
			_mm256_stream_si256(reinterpret_cast<__m256i *>(out + i), __m256i(load(x)));
			_mm256_stream_si256(reinterpret_cast<__m256i *>(out + i + 8), __m256i(load(x + 8)));
		}
	}
	if constexpr (stream) _mm_sfence();
	for (; i < size; ++i) out[i] = normalize(in[i]);
}
template <class T>
inline void convert(U *out, const std::vector<T> &in) {
	if (in.size() < (1u << 18)) convert<false>(out, in.data(), in.size());
	else convert<true>(out, in.data(), in.size());
}

template <class T>
auto multiply(const std::vector<T> &a, const std::vector<T> &b, const ConvolutionShape &shape) {
	if (shape.blocked) {
		const auto &x = a.size() < b.size() ? b : a, &y = a.size() < b.size() ? a : b;
		auto words = fps_detail::allocate_fps_words(shape.n);
		convert<false>(words.get(), y.data(), y.size());
		auto read = [&](std::size_t i, U *p, std::size_t count) {
			convert<false>(p, x.data() + i, count);
		};
		std::vector<std::conditional_t<std::integral<T>, U, T>> result;
		if constexpr (std::integral<T>) result.resize(shape.length);
		else result.reserve(shape.length);
		auto write = [&](std::size_t i, const U *p, std::size_t count) {
			if constexpr (std::integral<T>) std::copy_n(p, count, result.data() + i);
			else
				for (std::size_t j = 0; j < count; ++j) result.push_back(T::raw(p[j]));
		};
		multiply_blocks(words.get(), x.size(), y.size(), shape, read, write);
		return result;
	}
	const bool square = &a == &b, small = shape.n < (1u << 19);
	const auto count = small ? 2 * shape.n : shape.n;
	auto x = fps_detail::allocate_fps_words(count + (small ? shape.n / 8 : 0));
	U *table = small ? x.get() + count : nullptr;
	convert(x.get(), a);
	if (square) multiply_impl<true>(x.get(), x.get(), a.size(), a.size(), shape.n, table);
	else {
		auto w = small ? fps_detail::FpsWords{} : fps_detail::allocate_fps_words(shape.n);
		auto y = small ? x.get() + shape.n : w.get();
		convert(y, b);
		multiply_impl(x.get(), y, a.size(), b.size(), shape.n, table);
	}
	if constexpr (std::integral<T>) return std::vector<U>(x.get(), x.get() + shape.length);
	else {
		std::vector<T> out;
		out.reserve(shape.length);
		for (std::size_t i = 0; i < shape.length; ++i) out.push_back(T::raw(x[i]));
		return out;
	}
}

#pragma GCC pop_options
}
#endif

#line 11 "components/polynomial_product_998244353.hpp"
#if CP_GCC_LINUX64
namespace polynomial_detail::small_product {
struct Buckets {
	using Word = unsigned;
	static constexpr int leaf_bits = 5, leaf_size = 1 << leaf_bits;
	fps_detail::FpsWords arena;
	Word *pool;
	Word capacity, cursor[leaf_size], block_end[leaf_size]{}, used_words = 0;
	Word degree = 0;
	struct Pack {
		Word pos;
		int d;
	};
	Pack *packs;
	void new_block(Word d) {
		Word prev = block_end[d];
		cursor[d] = used_words + 16;
		pool[used_words + 15] = prev;
		used_words = block_end[d] = cursor[d] + capacity * (d + 1);
	}
	explicit Buckets(Word count) {
		constexpr Word limit = (1u << 23) - 1;
		count = std::min(count, limit);
		capacity = count >= 4096 ? 512 : 16;
		std::size_t n = leaf_size + count / 8;
		std::size_t cap = count + std::min<std::size_t>(limit, std::size_t(count) * 31) +
						  (leaf_size * (leaf_size + 1) / 2) * capacity + 16 * (leaf_size + count / capacity) + 16;
		const std::size_t bytes = cap * sizeof(Word) + n * sizeof(Pack);
		arena = fps_detail::allocate_fps_words(bytes / sizeof(Word));
		auto storage = ::new (static_cast<void *>(arena.get())) std::byte[bytes];
		packs = ::new (static_cast<void *>(storage)) Pack[n];
		pool = ::new (static_cast<void *>(storage + n * sizeof(Pack))) Word[cap];
		for (int d = 0; d < leaf_size; d++) new_block(d);
	}
	void append(const Word *p, int d) {
		assert(d > 0 && d < leaf_size);
		Word pos = cursor[d];
		std::memcpy(pool + pos, p, (d + 1) * sizeof(Word));
		degree += d;
		cursor[d] = pos + d + 1;
		if (cursor[d] == block_end[d]) [[unlikely]]
			new_block(d);
	}
	void skip_empty_block(Word d) {
		if (block_end[d] - cursor[d] == capacity * (d + 1)) cursor[d] = block_end[d] = pool[cursor[d] - 1];
	}
};
}
#pragma GCC push_options
_Pragma("GCC target(\"avx2\")")
#pragma GCC optimize("O3,no-unroll-loops,schedule-insns,sched-pressure,no-expensive-optimizations")
namespace polynomial_detail::small_product {
using namespace ntt_mod_detail::large998;

struct Product : Buckets {
	using I = __m256i;
	inline V canonical(V x) { return V(_mm256_min_epu32(I(x), I(x + P))); }
	inline V montgomery(V x, V y) {
		auto e = reduce(mul32(x, y)), o = reduce(mul32(V(L(x) >> 32), V(L(y) >> 32)));
		return V(_mm256_blend_epi32(I(e >> 32), I(o), 170));
	}
	static constexpr U R = mult(radix, radix);

	Factor leaf_scale[leaf_size];
	Factor *table = nullptr;
	Engine<> engine{};

	void init(U n) {
		engine.r = table;
		for (int j = 0; j < leaf_size; j++) {
			U shift = power(R, j);
			leaf_scale[j] = Factor::make(mult(shift, power(radix, leaf_bits + 1)));
		}
		engine.init(n);
		V a[2 * leaf_size]{};
		transform_leaf(a);
		for (int i = 0; i < 2 * leaf_size; i++) leaf_offset[i] = balanced(fold(a[i] - midpoint))[0];
	}
	U leaf_offset[2 * leaf_size];
	void transform_leaf(V *a) {
		std::copy_n(a, leaf_size, a + leaf_size);
		int s = leaf_size;
		while (s >= 4) {
			s /= 4;
			stage<false>(a, 2 * leaf_size, s, 0);
		}
		if (s == 2)
			for (int i = 0; i < 2 * leaf_size; i += 2) {
				V x = shrink(a[i]), y = table[i / 2](a[i + 1]);
				a[i] = x + y;
				a[i + 1] = x - y;
			}
	}
	U *inverse_offset, *forward_offset;
	Factor *negative_inverse_root;
	Factor even_scale[24], odd_scale[24];
	void prepare_offsets(U n) {

		negative_inverse_root[0] = Factor::make(P - 1);
		for (U i = 1; i < n; i *= 2)
			for (U j = 0; j < i; j++) negative_inverse_root[i + j] = table[2 * i - 1 - j];

		inverse_offset[2] = midpoint;
		inverse_offset[3] = 0;
		forward_offset[2] = 0u - 1;
		forward_offset[3] = 0;
		for (U k = 2; k < n; k *= 2) {
			if (k < 8) {
				for (U i = 0; i < k; i++) {
					U c = inverse_offset[k + i];
					if (c >= P) c += P;
					U s = unshift(c), v = sub(mult(s, value(table[i])), midpoint);
					inverse_offset[2 * (k + i)] = center(half(add(s, v)));
					inverse_offset[2 * (k + i) + 1] = center(half(sub(s, v)));
					U x = forward_offset[k + i];
					if (x >= P) x += P;
					U p = shift_value(x), q = scale_value(x, mult(value(table[k + i]), inverse_radix));
					forward_offset[2 * (k + i)] = center(add(p, q));
					forward_offset[2 * (k + i) + 1] = center(sub(p, q));
				}
			} else
				for (U i = 0; i < k; i += 8) {
					auto multiply_roots = [&](V x, U off) {
						V l, h;
						std::memcpy(&l, table + off, sizeof(V));
						std::memcpy(&h, table + off + 4, sizeof(V));
						V lo = __builtin_shufflevector(l, h, 0, 2, 4, 6, 8, 10, 12, 14);
						V hi = __builtin_shufflevector(l, h, 1, 3, 5, 7, 9, 11, 13, 15);
						return multiply_factor(x, lo, hi);
					};
					auto interleave = [&](U *ptr, V a, V b) {
						a = balanced(a);
						b = balanced(b);
						store(ptr, __builtin_shufflevector(a, b, 0, 8, 1, 9, 2, 10, 3, 11));
						store(ptr + 8, __builtin_shufflevector(a, b, 4, 12, 5, 13, 6, 14, 7, 15));
					};
					V u = load(inverse_offset + k + i);
					V t = Factor::make(mult(R, radix / 2)).unshifted(u + (midpoint - bias)) + midpoint;
					V x = shrink(t), y = multiply_roots(t, i);
					V a = fold(x + y - (bias + midpoint / 2)), b = fold(x - y + (bias + midpoint / 2));
					interleave(inverse_offset + 2 * (k + i), a, b);
					V r = load(forward_offset + k + i);
					V p = shrink(r), q = multiply_roots(r, k + i);
					interleave(forward_offset + 2 * (k + i), p + q, p - q);
				}
		}
		for (int k = 1; k <= std::countr_zero(n); ++k) {
			U v = mult(power(radix, 2 * k - 1), power(1u << k, P - 2));
			even_scale[k] = Factor::make(v);
			odd_scale[k] = Factor::make(mult(v, root4));
		}
	}
	template <bool backward, int stride = 0>
	[[gnu::noinline]] void radix_four(V *__restrict__ a, int n, int s, int base) {
		if constexpr (stride) s = stride;
		for (int i = 0; i < n; i += 4 * s, ++base) {
			auto node = backward ? Node{negative_inverse_root[base], negative_inverse_root[base * 2],
										negative_inverse_root[base * 2 + 1]}
								 : engine.f(base);
			for (int j = 0; j < s; j++) {
				V *p = a + i + j;
				V a0 = p[0], a1 = p[s], a2 = p[2 * s], a3 = p[3 * s];
				if constexpr (backward) {
					V x = shrink(a0 + a1), y = node.w(a1 - a0), z = shrink(a2 + a3), t = node.t(a3 - a2);
					p[0] = shrink(x + z);
					p[s] = shrink(y + t);
					p[2 * s] = node.v(z - x);
					p[3 * s] = node.v(t - y);
				} else {
					V x = shrink(a0), y = shrink(a1), z = node.v(a2), t = node.v(a3);
					V h = shrink(x + z), k = shrink(x - z), u = node.w(y + t), v = node.t(y - t);
					p[0] = h + u;
					p[s] = h - u;
					p[2 * s] = k + v;
					p[3 * s] = k - v;
				}
			}
		}
	}
	template <bool back> void stage(V *a, int n, int s, int base) {
		if (s == 1) radix_four<back, 1>(a, n, s, base);
		else if (s == 2)
			radix_four<back, 2>(a, n, s, base);
		else
			radix_four<back>(a, n, s, base);
	}
	template <bool offset> void pointwise(V *__restrict__ out, V *__restrict__ rhs, int n, int start, int stop) {
		for (int i = start; i < stop; i++) {
			V b = offset ? broadcast(forward_offset[i]) : V{};
			V u = montgomery(out[i] - b, rhs[i] - b);
			out[i] = u;
			rhs[i] = fold(u + inverse_offset[n + i]);
		}
	}
	void combine(V *__restrict__ out, V *__restrict__ rhs, int n) {
		if (n == 2 * leaf_size) pointwise<false>(out, rhs, n, 0, n);
		else {
			pointwise<false>(out, rhs, n, 0, n / 2);
			pointwise<true>(out, rhs, n, n / 2, n);
		}
	}
	void inverse_half(V *rhs, int n) {
		const int k = std::countr_zero((U)n);
		int s = 1;
		if (k % 2 == 0) {
			for (int i = 0; i < n; i += 2) {
				V x = rhs[i], y = rhs[i + 1];
				rhs[i] = shrink(x + y);
				rhs[i + 1] = negative_inverse_root[i / 2](y - x);
			}
			s = 2;
		}
		for (; s < n / 2; s *= 4) stage<true>(rhs, n, s, 0);
	}
	void odd_part(V *rhs, int n) {
		int k = std::countr_zero(U(n));
		Factor f = even_scale[k], g = odd_scale[k];
		inverse_half(rhs, n);
		int s = n / 2;

		for (int i = 0; i < n / 2; i++) {
			V a = rhs[i], b = rhs[i + n / 2];
			V x = f(a + b), y = g(a - b);
			rhs[i] = x + y;
			rhs[i + n / 2] = x - y;
		}
		int base = 2;
		while (s >= 4) {
			s /= 4;
			stage<false>(rhs, n, s, base);
			base *= 4;
		}
		if (s == 2)
			for (int i = 0; i < n; i += 2) {
				V x = shrink(rhs[i]), y = table[base++](rhs[i + 1]);
				rhs[i] = x + y;
				rhs[i + 1] = x - y;
			}
	}
	V balanced(V x) {
		x = canonical(x + bias);
		return V(_mm256_min_epu32(I(x), I(x - P))) - bias;
	}
	struct Bin {
		int head = 0, stop = 0;
	};
	std::vector<Bin> bins;
	using Buckets::Buckets;
	void arrange() {
		U mask = 0;
		for (int d = 1; d < leaf_size; ++d) {
			skip_empty_block(d);
			if (!cursor[d]) continue;
			mask |= 1u << d;
			int r = (block_end[d] - cursor[d]) / (d + 1) % 8;
			for (int i = 0; i < r; i++) {
				pool[cursor[d]] = 1;
				std::fill_n(pool + cursor[d] + 1, d, 0);
				cursor[d] += d + 1;
			}
		}
		int used = 0;
		while (mask) {
			int start = used, left = leaf_size - 1;
			while (U active = mask & (~0u >> (leaf_size - 1 - left))) {
				int d = std::bit_width(active) - 1;
				U tail = cursor[d], head = block_end[d] - capacity * (d + 1);
				do {
					tail -= 8 * (d + 1);
					packs[used++] = {tail, d};
					left -= d;
				} while (tail != head && left >= d);
				cursor[d] = tail;
				if (tail == head) {
					cursor[d] = block_end[d] = pool[tail - 1];
					if (!cursor[d]) mask ^= 1u << d;
				}
			}
			bins.push_back({start, used});
		}
	}
	template <int A = 0> [[gnu::noinline]] void schoolbook(V *a, V *b, V *out, int n, int m) {
		if constexpr (A) n = m = A;
		L x[A ? A * 2 + 1 : leaf_size]{}, y[A ? A * 2 + 1 : leaf_size]{};
		for (int i = 0; i <= n; i++) {
			V p = a[i], h = V(L(p) >> 32);
			for (int j = 0; j <= m; j++) {
				V q = b[j];
				x[i + j] += mul32(p, q);
				y[i + j] += mul32(h, V(L(q) >> 32));
			}
		}
		for (int i = 0; i <= n + m; i++)
			out[i] = balanced(V(_mm256_blend_epi32(I(reduce(x[i]) >> 32), I(reduce(y[i])), 170)));
	}
	inline V combine_product(L x, L y) { return V(_mm256_blend_epi32(I(reduce(x) >> 32), I(reduce(y)), 170)); }
	[[gnu::noinline]] void diagonal(V *a, V *b, V *out, int n, int m) {
		for (int j = 0; j <= n + m; ++j) {
			L x{}, y{};
			for (int i = std::max(0, j - m); i <= std::min(n, j); ++i) {
				V u = a[i], v = b[j - i];
				x += mul32(u, v);
				y += mul32(V(L(u) >> 32), V(L(v) >> 32));
			}
			out[j] = balanced(combine_product(x, y));
		}
	}
	void multiply_small(V *a, V *b, V *c, int x, int y) {
		if (x == y) {
			if (x == 1) return schoolbook<1>(a, b, c, x, y);
			if (x == 2) return schoolbook<2>(a, b, c, x, y);
			if (x == 4) return schoolbook<4>(a, b, c, x, y);
			if (x == 8) return schoolbook<8>(a, b, c, x, y);
		}
		diagonal(a, b, c, x, y);
	}
	template <int D, bool center_inputs = false> [[gnu::always_inline]] void gather(const Pack &g, V *dst) {
		for (int i = 0; i <= D; i++) {
			V x;
			for (int j = 0; j < 8; j++) x[j] = pool[g.pos + j * (D + 1) + i];
			if constexpr (center_inputs) x = x - (x > bias ? P : 0u);
			dst[i] = x;
		}
	}
	template <int D, int E, bool keep> [[gnu::always_inline]] void fixed_product(const V *a, const V *b, V *out) {
		if constexpr (D <= 4) {
			L x[D + E + 1]{}, y[D + E + 1]{};
#pragma GCC unroll 5
			for (int i = 0; i <= D; i++) {
				V p = a[i], h = V(L(p) >> 32);
#pragma GCC unroll 5
				for (int j = 0; j <= E; j++) {
					V q = b[j];
					x[i + j] += mul32(p, q);
					y[i + j] += mul32(h, V(L(q) >> 32));
				}
			}
#pragma GCC unroll 9
			for (int i = 0; i <= D + E; i++) {
				V u = combine_product(x[i], y[i]);
				out[i] = keep ? u : balanced(u);
			}
		} else {
			for (int i = 0; i <= D + E; i++) {
				L x{}, y{};
				for (int j = std::max(0, i - E); j <= std::min(i, D); ++j) {
					V p = a[j], q = b[i - j];
					x += mul32(p, q);
					y += mul32(V(L(p) >> 32), V(L(q) >> 32));
				}
				V u = combine_product(x, y);
				out[i] = keep ? u : balanced(u);
			}
		}
	}
	template <int D, int N, int E> [[gnu::always_inline]] void reduce_pairs(V *a, V *b, V *out) {
		if constexpr (N == 2) fixed_product<D, E, true>(a, a + D + 1, out);
		else {
			for (int j = 0; j < (N - 1) / 2; j++)
				fixed_product<D, D, false>(a + 2 * j * (D + 1), a + (2 * j + 1) * (D + 1), b + j * (2 * D + 1));
			V *dst = b + (N - 1) / 2 * (2 * D + 1);
			auto src = a + ((N - 1) / 2) * 2 * (D + 1);
			if constexpr (N % 2) std::copy_n(src, E + 1, dst);
			else
				fixed_product<D, E, false>(src, src + D + 1, dst);
			reduce_pairs<2 * D, (N + 1) / 2, N % 2 ? E : D + E>(b, a, out);
		}
	}
	template <int D, int N, int E> [[gnu::noinline]] void uniform_leaf(V *out, const Pack *g) {
		V a[2 * leaf_size], b[2 * leaf_size];
		for (int j = 0; j < (N - 1) / 2; j++) {
			V x[D + 1], y[D + 1];
			gather<D, (D > 3)>(g[2 * j], x);
			gather<D, (D > 3)>(g[2 * j + 1], y);
			fixed_product<D, D, D == 1>(x, y, a + j * (2 * D + 1));
		}
		V *dst = a + (N - 1) / 2 * (2 * D + 1);
		if constexpr (N % 2) gather<E>(g[N - 1], dst);
		else {
			V x[D + 1], y[E + 1];
			gather<D, (D > 3)>(g[N - 2], x);
			gather<E, (D > 3)>(g[N - 1], y);
			fixed_product<D, E, false>(x, y, dst);
		}
		reduce_pairs<2 * D, (N + 1) / 2, N % 2 ? E : D + E>(a, b, out);
	}
	void leaf(V *o, Bin bin) {
		int n = bin.stop - bin.head;
		if (n > 1) {
			auto p = packs + bin.head;
			int d = p[0].d, m = p[n - 2].d, e = p[n - 1].d;
			if (n == 31 && d == 1 && m == 1 && e == 1) return uniform_leaf<1, 31, 1>(o, p);
			if (n == 16 && d == 2 && m == 2 && e == 1) return uniform_leaf<2, 16, 1>(o, p);
			if (n == 11 && d == 3 && m == 3 && e == 1) return uniform_leaf<3, 11, 1>(o, p);
			if (n == 8 && d == 4 && m == 4 && e == 3) return uniform_leaf<4, 8, 3>(o, p);
		}

		V a[2][2 * leaf_size];
		int d[2 * leaf_size], r = 0, t = 0;
		for (int p = bin.head; p < bin.stop; ++p) {
			auto &g = packs[p];
			d[r++] = g.d;
			for (int j = 0; j <= g.d; j++) {
				V v;
				for (int k = 0; k < 8; k++) v[k] = pool[g.pos + k * (g.d + 1) + j];
				a[0][t++] = v - (v > bias ? P : 0u);
			}
		}
		if (!r) {
			o[0] = broadcast(R);
			return;
		}
		int k = 0;
		while (r > 1) {
			int count = 0;
			V *u = a[k], *v = a[k ^ 1];
			for (int i = 0; i < r; i += 2) {
				int x = d[i], y = i + 1 < r ? d[i + 1] : 0;
				if (y) multiply_small(u, u + x + 1, v, x, y);
				else
					std::copy_n(u, x + 1, v);
				d[count++] = x + y;
				u += x + y + 1 + bool(y);
				v += x + y + 1;
			}
			k ^= 1;
			r = count;
		}
		std::copy_n(a[k], d[0] + 1, o);
	}
	template <int T> static inline void split(V &a, V &b) {
		constexpr auto ix = [](int i) { return i % 8 / T * (2 * T) + i % T + i / 8 * T; };
		V x = a, y = b;
		a = __builtin_shufflevector(x, y, ix(0), ix(1), ix(2), ix(3), ix(4), ix(5), ix(6), ix(7));
		b = __builtin_shufflevector(x, y, ix(8), ix(9), ix(10), ix(11), ix(12), ix(13), ix(14), ix(15));
	}
	template <int T> [[gnu::always_inline]] V multiply_residues(V x, V y, int k) {
		if constexpr (T == 4) return fold(montgomery(x, y));
		else {
			V u = shrink(x + midpoint);
			V v = table[k].unshifted(x + midpoint);
			v = V(_mm256_blend_epi32(I(v), I(-v), 240));
			V t = shrink(y + midpoint);
			L lo{}, hi{};
			auto add = [&](V p, V q) {
				lo += mul32(p, q);
				hi += mul32(V(L(p) >> 32), V(L(q) >> 32));
			};
			if constexpr (T == 2) {
				add(u, V(_mm256_shuffle_epi32(I(t), 0x44)));
				add(V(_mm256_alignr_epi8(I(u), I(v), 8)), V(_mm256_shuffle_epi32(I(t), 0xee)));
			} else {
				auto add1 = [&](V p, V q) {
					lo += mul32(p, q);
					hi += mul32(V(L(p) >> 32), q);
				};
				add1(u, V(_mm256_shuffle_epi32(I(t), 0)));
				add1(V(_mm256_alignr_epi8(I(u), I(v), 12)), V(_mm256_shuffle_epi32(I(t), 0x55)));
				add1(V(_mm256_alignr_epi8(I(u), I(v), 8)), V(_mm256_shuffle_epi32(I(t), 0xaa)));
				add1(V(_mm256_alignr_epi8(I(u), I(v), 4)), V(_mm256_shuffle_epi32(I(t), 0xff)));
			}
			return V(_mm256_blend_epi32(I(reduce(lo) >> 32), I(reduce(hi)), 170));
		}
	}
	template <int T, bool upper> [[gnu::noinline]] void lift(const V *src, V *dest, V *scratch, int n) {
		int start = upper ? n / 2 : 0;
		for (int i = start; i < start + n / 2; ++i) {
			V x = src[2 * (i - start)], y = src[2 * (i - start) + 1];
			if constexpr (upper)
				if (n != leaf_size || T != 4) {
					x -= forward_offset[i * 2];
					y -= forward_offset[i * 2 + 1];
				}
			split<T>(x, y);
			V z = multiply_residues<T>(x, y, i);
			V w = V(_mm256_permute2x128_si256(I(z), I(z), 1));
			V p = shrink(z + w + midpoint);
			V q = negative_inverse_root[i].unshifted(z - w + midpoint);
			V v = V(_mm256_blend_epi32(I(p), I(q), 240));
			if constexpr (T > 1) dest[i] = v;
			scratch[i] = fold(v + inverse_offset[n + i]);
		}
	}
	template <int T> void merge_lanes(V *a, V *high, V *scratch, int n) {
		lift<T, false>(a, a, scratch, n);
		lift<T, true>(high, a, scratch, n);
		if constexpr (T == 1) inverse_half(scratch, n);
		else
			odd_part(scratch, n);
	}
	void tree(V *a, int n, int idx) {
		if (n == leaf_size) {
			std::fill_n(a, n, V{});
			leaf(a, bins[idx]);
			int number = bins[idx].stop - bins[idx].head;
			transform_leaf(a);
			auto c = leaf_scale[number];
			for (int j = 0; j < n * 2; j++) a[j] = c.unshifted(a[j] - leaf_offset[j]);
			return;
		}
		tree(a, n / 2, idx);
		int middle = idx + n / (2 * leaf_size);
		if (middle < int(bins.size())) {
			tree(a + n, n / 2, middle);
			combine(a, a + n, n);
		} else {
			if (n > 2 * leaf_size)
				for (int j = n / 2; j < n; j++) a[j] = fold(a[j] - forward_offset[j]);
			for (int j = 0; j < n; j++) a[n + j] = fold(a[j] + inverse_offset[n + j]);
		}
		odd_part(a + n, n);
	}
	template <class Emit> void finish_to(U scale, Emit emit) {
		assert(degree < (1u << 23) && scale < P);
		if (!degree) {
			emit(&scale, 1);
			return;
		}
		arrange();
		const U len = leaf_size * std::bit_ceil(U(bins.size()));

		auto storage = fps_detail::allocate_fps_words(32 * len);
		auto data = ::new (static_cast<void *>(storage.get())) std::byte[32 * len * sizeof(U)];
		auto a = ::new (static_cast<void *>(data)) V[2 * len];
		auto scratch = ::new (static_cast<void *>(data + 16 * len * sizeof(U))) V[len];
		table = ::new (static_cast<void *>(data + 24 * len * sizeof(U))) Factor[len];
		inverse_offset = ::new (static_cast<void *>(data + 26 * len * sizeof(U))) U[4 * len];
		forward_offset = inverse_offset + 2 * len;
		negative_inverse_root = ::new (static_cast<void *>(data + 30 * len * sizeof(U))) Factor[len];
		init(len);
		prepare_offsets(len);
		tree(a, len, 0);
		merge_lanes<4>(a, a + len, scratch, len);
		merge_lanes<2>(a, scratch, a + len, len);
		merge_lanes<1>(a, a + len, scratch, len);
		static constexpr U rescale = []() {
			U s = mult(2 * inverse_radix % P, R);
			for (int j = 0; j < 2; j++) s = mult(mult(s, s), mult(2 * inverse_radix % P, power(inverse_radix, 4)));
			return power(s, P - 2);
		}();
		U factor = mult(mult(rescale, scale), mult(power(radix, std::countr_zero(len)), power(len, P - 2)));
		auto c = Factor::make(factor);
		U *out = ::new (static_cast<void *>(data)) U[(degree + 8) / 8 * 8];
		U split = len / 2, first = std::min((degree + 8) / 8, split);
		for (U j = 0; j < first; j++) {
			V l = scratch[j], r = scratch[j + split];
			store(out + 8 * j, canonical(fold(c.unshifted(l + r))));
		}
		for (U j = split; 8 * j <= degree; j++) {
			V l = scratch[j - split], r = scratch[j];
			store(out + 8 * j, canonical(fold(c.unshifted(l - r))));
		}
		emit(out, degree + 1);
	}
	std::vector<mint> finish(U scale = 1) {
		std::vector<mint> result(degree + 1);
		finish_to(scale, [&](const U *values, U len) {
			for (U j = 0; j < len; j++) result[j] = mint::raw(values[j]);
		});
		return result;
	}
};
}
#pragma GCC pop_options
#endif

#line 14 "test/fixtures/polynomial_product_io.hpp"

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

#line 1 "convolution/convolution_large.hpp"



#line 1 "convolution/convolution_ntt.hpp"



#line 1 "components/convolution_mod_backend.hpp"



namespace convolution_mod_detail { struct FullBackend; }
#ifndef CP_CONVOLUTION_MOD_BACKEND
#define CP_CONVOLUTION_MOD_BACKEND 1
namespace convolution_mod_detail { using DefaultBackend = FullBackend; }
#endif

#line 1 "components/convolution_mod_core.hpp"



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


#line 5 "convolution/convolution_ntt.hpp"
#include <concepts>
#line 7 "convolution/convolution_ntt.hpp"

namespace convolution_mod_detail {
template<Word Mod> constexpr Word ntt_root() {
	if constexpr (Mod > 2 && Mod < (Word(1) << 31) && (Mod & 1)) {
		for (Word p = 3; p <= Mod / p; p += 2) if (Mod % p == 0) return 0;
		for (Word g = 2; g < Mod; ++g) {
			if (ntt_mod_detail::power<Mod>(g, (Mod - 1) / 2) == Mod - 1) return g;
		}
	}
	return 0;
}
}

template<std::uint32_t Mod, std::integral T> requires (sizeof(T) <= 8 && !std::is_same_v<T, bool>)
std::vector<std::uint32_t> convolution_ntt(const std::vector<T> &a, const std::vector<T> &b) {
	constexpr auto root = convolution_mod_detail::ntt_root<Mod>();
	static_assert(root != 0, "convolution_ntt requires an odd prime below 2^31");
	if constexpr (root != 0) {
		if (a.empty() || b.empty()) return {};
		assert(a.size() + b.size() - 1 <= convolution_mod_detail::ntt_limit<Mod>);
		return convolution_mod_detail::multiply_as<convolution_mod_detail::FullBackend, Mod, root>(a, b);
	} else return {};
}

template<class T> requires requires(T x) {
	std::integral_constant<std::uint32_t, T::mod()>{};
	{ T::raw(0) } -> std::same_as<T>;
	x.val();
}
std::vector<T> convolution_ntt(const std::vector<T> &a, const std::vector<T> &b) {
	auto words = [](const auto &v) {
		std::vector<std::uint32_t> result;
		result.reserve(v.size());
		for (auto x : v) result.push_back(x.val());
		return result;
	};
	if (a.empty() || b.empty()) return {};
	auto x = words(a), y = &a == &b ? std::vector<std::uint32_t>{} : words(b);
	auto values = convolution_ntt<T::mod()>(x, &a == &b ? x : y);
	std::vector<T> result;
	result.reserve(values.size());
	for (auto v : values) result.push_back(T::raw(v));
	return result;
}


#line 6 "convolution/convolution_large.hpp"

namespace convolution_large_detail {
using Word = std::uint32_t;

template<Word Mod, Word Root, class T, class Backend = convolution_mod_detail::FullBackend>
std::vector<Word> multiply(const std::vector<T> &a, const std::vector<T> &b) {
	constexpr auto limit = convolution_mod_detail::ntt_limit<Mod>;
	const auto small = std::min(a.size(), b.size()), large = std::max(a.size(), b.size());
	const auto shape = ntt_mod_detail::ConvolutionShape(small, large);
#if CP_GCC_LINUX64
	if constexpr (Mod == 998244353 && Backend::accelerated)
		if (small > ntt_mod_detail::naive_limit && (!shape.blocked || shape.n <= ntt_mod_detail::large998::max_block) &&
		    ntt_mod_detail::large998::enabled(shape))
			return ntt_mod_detail::large998::multiply(a, b, shape);
#endif
	if (small <= ntt_mod_detail::naive_limit || shape.n <= limit)
		return convolution_mod_detail::multiply_as<Backend, Mod, Root>(a, b);
	if constexpr (Backend::accelerated && Mod < (Word(1) << 30))
		if (shape.n / 8 <= limit && Backend::enabled(shape.n))
			return Backend::template multiply<Mod, Root>(a, b, 1, nullptr);

	constexpr auto block = limit / 2;
	bool vectorized = false;
#if defined(__x86_64__) || defined(__i386__)
	vectorized = __builtin_cpu_supports("avx2");
#endif
	ntt_mod_detail::Plan<Mod, Root> plan(limit, vectorized);
	auto split = [&](const std::vector<T> &input) {
		std::vector<std::vector<Word>> parts;
		parts.reserve((input.size() + block - 1) / block);
		for (std::size_t start = 0; start < input.size(); start += block) {
			auto &part = parts.emplace_back(limit);
			const auto count = std::min(block, input.size() - start);
			for (std::size_t j = 0; j < count; ++j) part[j] = ntt_mod_detail::residue(input[start + j], Mod);
			ntt_mod_detail::forward(part, plan, vectorized);
		}
		return parts;
	};
	auto x = split(a), y = &a == &b ? decltype(x){} : split(b);
	const auto &other = &a == &b ? x : y;
	std::vector<Word> result(shape.length), part(limit);
	for (std::size_t k = 0; k < x.size() + other.size() - 1; ++k) {
		std::fill(part.begin(), part.end(), 0);
		const auto first = k + 1 > other.size() ? k + 1 - other.size() : 0;
		for (std::size_t i = first; i <= k && i < x.size(); ++i) {
			const auto &u = x[i], &v = other[k - i];
			for (std::size_t j = 0; j < limit; ++j)
				part[j] = (part[j] + std::uint64_t(u[j]) * v[j]) % Mod;
		}
		ntt_mod_detail::backward(part, plan, vectorized);
		std::reverse(part.begin() + 1, part.end());
		ntt_mod_detail::scale<Mod>(part, Mod - (Mod - 1) / limit, vectorized);
		const auto start = k * block, count = std::min(limit, result.size() - start);
		for (std::size_t j = 0; j < count; ++j) {
			const Word sum = result[start + j] + part[j];
			result[start + j] = sum < Mod ? sum : sum - Mod;
		}
	}
	return result;
}
}

template<std::uint32_t Mod = 998244353, std::integral T> requires (sizeof(T) <= 8 && !std::is_same_v<T, bool>)
std::vector<std::uint32_t> convolution_large(const std::vector<T> &a, const std::vector<T> &b) {
	constexpr auto root = convolution_mod_detail::ntt_root<Mod>();
	static_assert(root != 0, "convolution_large requires an odd prime below 2^31");
	if (a.empty() || b.empty()) return {};
	if constexpr (root != 0) return convolution_large_detail::multiply<Mod, root>(a, b);
}

template<class T> requires requires(T x) {
	std::integral_constant<std::uint32_t, T::mod()>{};
	{ T::raw(0) } -> std::same_as<T>;
	x.val();
}
std::vector<T> convolution_large(const std::vector<T> &a, const std::vector<T> &b) {
	if (a.empty() || b.empty()) return {};
#if CP_GCC_LINUX64
	if constexpr (T::mod() == 998244353) {
		const auto small = std::min(a.size(), b.size()), large = std::max(a.size(), b.size());
		const ntt_mod_detail::ConvolutionShape shape(small, large);
		if (small > ntt_mod_detail::naive_limit && ntt_mod_detail::large998::enabled(shape))
			return ntt_mod_detail::large998::multiply(a, b, shape);
	}
#endif
	auto words = [](const auto &v) {
		std::vector<std::uint32_t> result;
		result.reserve(v.size());
		for (auto x : v) result.push_back(x.val());
		return result;
	};
	auto x = words(a), y = &a == &b ? std::vector<std::uint32_t>{} : words(b);
	auto values = convolution_large<T::mod()>(x, &a == &b ? x : y);
	std::vector<T> result;
	result.reserve(values.size());
	for (auto v : values) result.push_back(T::raw(v));
	return result;
}


#line 1 "fps/polynomial_product.hpp"



#line 6 "fps/polynomial_product.hpp"
#include <functional>
#line 9 "fps/polynomial_product.hpp"

template<class F, class Multiply = std::multiplies<>>
[[nodiscard]] F polynomial_product(std::vector<F> factors, Multiply multiply = {}) {
	using T = typename F::value_type;
	std::size_t degree = 0, shift = 0;
	for (const auto &f : factors) {
		if (f.empty()) return {};
		degree += f.size() - 1;
	}

	T scale = 1;
	std::vector<F> buckets;
	for (auto &f : factors) {
		while (!f.empty() && f.back() == T(0)) f.pop_back();
		if (f.empty()) return F(degree + 1, T(0));
		std::size_t first = 0;
		while (f[first] == T(0)) ++first;
		shift += first;
		if (first + 1 == f.size()) {
			scale *= f[first];
			continue;
		}
		if (first) f.erase(f.begin(), f.begin() + first);
		for (;;) {
			const std::size_t level = std::bit_width(f.size() - 1) - 1;
			if (level >= buckets.size()) buckets.resize(level + 1);
			auto &g = buckets[level];
			if (g.empty()) {
				g.swap(f);
				break;
			}
			f = multiply(g, f);
			F().swap(g);
		}
	}

	F result;
	for (auto &f : buckets) {
		if (f.empty()) continue;
		if (result.empty()) result.swap(f);
		else result = multiply(result, f);
	}
	if (result.empty()) result.push_back(scale);
	else if (scale != T(1)) for (auto &x : result) x *= scale;
	if (shift) result.insert(result.begin(), shift, T(0));
	result.resize(degree + 1);
	return result;
}


#line 5 "test/product_of_polynomial_sequence.test.cpp"
#include <optional>

int main() {
	FastOutput out;
	constexpr unsigned max_degree = 500000, max_count = 500000;
	auto buffer = fps_detail::allocate_fps_words(max_degree + 2 * max_count + 16);
	polynomial_product_io::input(buffer.get());
	auto *a = buffer.get() + 1;
	unsigned n = buffer[0], at = 0, scale = 1;
	std::vector<unsigned> large;
#if CP_GCC_LINUX64
	std::optional<polynomial_product_io::Sequence> small;
	if (n >= 1024 && __builtin_cpu_supports("avx2")) {
		small.emplace(n);
		small->ingest(a, n, large);
	} else
#endif
		for (unsigned i = 0; i < n; ++i) {
			auto d = a[at++];
			if (!d) scale = std::uint64_t(scale) * a[at] % mint::mod();
			else
				large.push_back(at);
			at += d + 1;
		}
	using Polynomial = std::vector<mint>;
	std::vector<Polynomial> factors;
#if CP_GCC_LINUX64
	if (small) scale = small->constants();
	if (small && large.size() == 1) {
		const unsigned nlarge = a[large[0] - 1] + 1, m = small->degree + 1;
		auto p = a + large[0];
		if (m == 1) {
			if (scale != 1)
				for (unsigned j = 0; j < nlarge; ++j) p[j] = std::uint64_t(p[j]) * scale % mint::mod();
			fps_detail::write_coefficients_native(out, p, nlarge);
			return 0;
		}
		const ntt_mod_detail::ConvolutionShape shape(m, nlarge);
		if (nlarge >= m && m > ntt_mod_detail::naive_limit && ntt_mod_detail::large998::enabled(shape)) {
			auto x = buffer.get(), y = x + std::bit_ceil(max_degree + 1);
			std::memmove(x, p, sizeof(unsigned) * nlarge);
			small->finish_to(scale, [&](const unsigned *q, unsigned len) { std::copy_n(q, len, y); });
			if (shape.blocked) ntt_mod_detail::large998::multiply_blocks(x, y, nlarge, m, shape);
			else
				ntt_mod_detail::large998::multiply(x, y, nlarge, m, shape.n);
			fps_detail::write_coefficients_native(out, x, nlarge + m - 1);
			return 0;
		}
	}
	if (small && small->degree) {
		if (large.empty()) {
			small->finish_to(scale, [&](const unsigned *p, unsigned len) {
				fps_detail::write_coefficients_native(out, p, len);
			});
			return 0;
		}
		factors.push_back(small->finish(scale));
		scale = 1;
	}
#endif
	for (auto pos : large) {
		auto &f = factors.emplace_back(a[pos - 1] + 1);
		for (unsigned j = 0; j < f.size(); ++j) f[j] = mint::raw(a[pos + j]);
	}
	if (scale != 1) factors.push_back({mint::raw(scale)});
	auto answer = factors.size() == 1 ? std::move(factors[0])
									  : polynomial_product(std::move(factors), [](const auto &x, const auto &y) {
											return convolution_large(x, y);
										});
	fps_detail::write_coefficients(out, answer.data(), answer.size());
}
