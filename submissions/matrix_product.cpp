#line 1 "test/matrix_product.test.cpp"
#define PROBLEM "https://judge.yosupo.jp/problem/matrix_product"
#line 1 "components/fast_io_residue_input.hpp"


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

#line 1 "math/matrix_product.hpp"



#line 1 "math/matrix.hpp"



#line 1 "components/matrix_block_inverse.hpp"



#line 1 "components/matrix_arithmetic.hpp"



#line 1 "components/simd_capabilities.hpp"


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


#line 1 "components/matrix_base_arithmetic.hpp"



#line 1 "components/field_base.hpp"



#include <cmath>
#line 6 "components/field_base.hpp"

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


#line 12 "components/matrix_base_arithmetic.hpp"
#include <vector>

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


#line 1 "components/field_arithmetic.hpp"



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


#line 7 "components/matrix_arithmetic.hpp"

#line 18 "components/matrix_arithmetic.hpp"
#if CP_X86
#include <immintrin.h>
#endif

namespace matrix_detail {
using std::optional, std::nullopt;
using field_detail::SmallModint, field_detail::small_modint, field_detail::avx2, field_detail::ModularField;

inline auto residues(const auto &a, size_t extra = 0) {
	vector<uint32_t> b(a.size() + extra);
	for (size_t i = 0; i < a.size(); ++i) b[i] = a[i].val();
	return b;
}

template <class T, class F>
auto field(vector<T> &a, F &&f) {
	static_assert(!integer<T>);
	if constexpr (small_modint<T>) {
		auto work = residues(a);
		auto result = f.template operator()<ModularField<T>>(work);
		for (size_t i = 0; i < a.size(); ++i) a[i] = T::raw(work[i]);
		return result;
	} else return f.template operator()<Field<T>>(a);
}

#if CP_GCC_X86
#pragma GCC push_options
#pragma GCC optimize("O3")
#endif

#if CP_GNU_X86
inline bool avx512_product() {
#if CP_LIBRARY_AVX512
	static const bool supported = __builtin_cpu_supports("avx512f") && __builtin_cpu_supports("avx512dq");
	return avx2() && supported;
#else
	return false;
#endif
}

template <uint32_t mod, bool vec = false>
constexpr auto product_limits() {
	constexpr int64_t radius = mod / 2, residue = (1ULL << 32) % mod;
	constexpr int64_t bound = (1LL << 31) * residue + UINT32_MAX;
	constexpr int step = int(std::min<int64_t>(32, (INT64_MAX - bound) / (radius * (vec ? mod - 1 : radius))));
	return std::pair{step, int(residue)};
}

#if CP_LIBRARY_AVX512
template <uint32_t mod>
[[gnu::target("avx512f,avx512dq")]] __m512i reduce_product_avx512(__m512i sum) {
	const auto p = _mm512_set1_epi64(mod);
	const auto q = _mm512_cvt_roundpd_epi64(
		_mm512_mul_pd(_mm512_cvtepi64_pd(sum), _mm512_set1_pd(1.0 / mod)),
		_MM_FROUND_TO_NEG_INF | _MM_FROUND_NO_EXC);
	auto r = _mm512_sub_epi64(sum, _mm512_mullo_epi64(q, p));
	r = _mm512_mask_add_epi64(r, _mm512_cmp_epi64_mask(r, _mm512_setzero_si512(), _MM_CMPINT_LT), r, p);
	return _mm512_mask_sub_epi64(r, _mm512_cmp_epi64_mask(r, p, _MM_CMPINT_NLT), r, p);
}
#endif

template <uint32_t mod>
int32_t center(uint32_t x) {
	return x <= (mod - 1) / 2 ? int32_t(x) : int32_t(x) - int32_t(mod);
}

template <uint32_t mod, int rows, class X, class T, class Load, class Store>
[[gnu::always_inline]] inline void packed_product(const T *a, const T *b, uint32_t *c, int n, int k, int m, Load load, Store store) {
	typedef int32_t D __attribute__((vector_size(sizeof(X))));
	typedef uint64_t Q __attribute__((vector_size(sizeof(X))));
	auto mul = [](X &z, const X &x, const X &y) __attribute__((always_inline)) {
#if CP_GCC_X86
		asm("vpmuldq {%2,%1,%0|%0,%1,%2}" : "=v"(z) : "v"(x), "vm"(y));
#else
		z = (x << 32 >> 32) * (y << 32 >> 32);
#endif
	};
	constexpr int w = sizeof(X) / 4;
	constexpr bool vec = std::is_unsigned_v<T>;
	const auto [step, residue] = product_limits<mod, vec>();
	const int ld = vec ? 0 : k, full = n - n % rows;
	for (int j = 0; j < m; j += w) {
		int len = min(w, m - j);
		for (int i = 0; i < full; i += rows) {
			X s[rows][2]{};
			for (int t = 0; t < k; t += step) {
				for (int h = t; h < min(k, t + step); ++h) {
					X x;
					if constexpr (!vec) {
						auto *p = b + size_t(j) * k + size_t(h) * len;
						if (len == w) __builtin_memcpy(&x, p, sizeof(x));
						else load(x, p, len);
					}
#pragma GCC unroll 16
					for (int r = 0; r < rows; ++r) {
						if constexpr (vec) __builtin_memcpy(&x, b + size_t(h) * k + size_t(i + r) * w, sizeof(X));
						int v = vec ? center<mod>(a[h]) : a[size_t(i + r) * ld + h];
						X y = X(D{} + v), lo, hi;
						mul(lo, x, y);
						mul(hi, X(Q(x) >> 32), y);
						s[r][0] += lo;
						s[r][1] += hi;
					}
				}
				for (auto &row : s) for (X &x : row) {
					X y;
					mul(y, X(Q(x) >> 32), X{} + residue);
					x = y + (x & UINT32_MAX);
				}
			}
			for (int r = 0; r < rows; ++r) store(s[r], c + size_t(i + r) * m + j, len);
		}
	}
	if constexpr (rows > 1) if (full < n)
		packed_product<mod, rows / 2, X>(a + size_t(full) * ld, b + (vec ? size_t(full) * w : 0),
			c + size_t(full) * m, n - full, k, m, load, store);
}

#if CP_LIBRARY_AVX512
template <uint32_t mod, int rows = 8, class T>
[[gnu::target("avx512f,avx512dq")]] void product_packed_avx512(const T *a, const T *b, uint32_t *c, int n, int k, int m) {
	using X = __m512i;
	packed_product<mod, rows, X>(a, b, c, n, k, m,
		[](X &x, auto p, int w) __attribute__((target("avx512f"))) { x = _mm512_maskz_loadu_epi32((1u << w) - 1, p); },
		[](X *s, auto p, int w) __attribute__((target("avx512f,avx512dq"))) {
			auto l = reduce_product_avx512<mod>(s[0]), h = reduce_product_avx512<mod>(s[1]);
			_mm512_mask_storeu_epi32(p, (1u << w) - 1, l | _mm512_slli_epi64(h, 32));
		});
}
#endif

template <uint32_t mod, int rows = 4>
[[gnu::target("avx2")]] void product_packed_avx2(const int32_t *a, const int32_t *b, uint32_t *c, int n, int k, int m) {
	using X = __m256i;
	packed_product<mod, rows, X>(a, b, c, n, k, m,
		[](X &x, auto p, int w) __attribute__((target("avx2"))) {
			x = _mm256_maskload_epi32(p, _mm256_cmpgt_epi32(_mm256_set1_epi32(w), _mm256_setr_epi32(0, 1, 2, 3, 4, 5, 6, 7)));
		},
		[](X *s, auto p, int w) __attribute__((target("avx2"))) {
			for (int i = 0; i < w; ++i) {
				int64_t x = s[i % 2][i / 2] % int64_t(mod);
				p[i] = uint32_t(x < 0 ? x + mod : x);
			}
		});
}
#endif

template <class T>
vector<T> multiply(const vector<T> &a, const vector<T> &b, int n, int inner, int m) {
	if constexpr (!small_modint<T>) return basic_multiply(a, b, n, inner, m);
	else {
		if (m == 1 || !inner || uint64_t(n) * m <= 128u / unsigned(inner)) return basic_multiply(a, b, n, inner, m);
		vector<T> c(size_t(n) * m, T(0));
#if CP_GNU_X86
		if (m >= 8 && avx2()) {
			const int block = avx512_product() ? 16 : 8;
			auto xy = std::make_unique_for_overwrite<int32_t[]>(a.size() + b.size());
			auto *x = xy.get(), *y = x + a.size(), *out = y;
			auto z = std::make_unique_for_overwrite<uint32_t[]>(c.size());
			constexpr bool mont = std::is_same_v<T, mint_detail::Mint>;
			for (size_t i = 0; i < a.size(); ++i) {
				if constexpr (mont) x[i] = center<T::mod()>(a[i].v % T::mod());
				else x[i] = center<T::mod()>(a[i].val());
			}
			for (int j = 0; j < m; j += block) {
				int width = min(block, m - j);
				for (int i = 0; i < inner; ++i) for (int t = 0; t < width; ++t)
					*out++ = center<T::mod()>(b[size_t(i) * m + j + t].val());
			}
#if CP_LIBRARY_AVX512
			if (block == 16) product_packed_avx512<T::mod()>(x, y, z.get(), n, inner, m);
			else
#endif
			product_packed_avx2<T::mod()>(x, y, z.get(), n, inner, m);
			for (size_t i = 0; i < c.size(); ++i) {
				if constexpr (mont) c[i] = T::word(z[i]);
				else c[i] = T::raw(z[i]);
			}
			return c;
		}
#endif
		auto left = residues(a);
		vector<uint32_t> column(inner);
		for (int j = 0; j < m; ++j) {
			for (int t = 0; t < inner; ++t) column[t] = b[size_t(t) * m + j].val();
			for (int i = 0; i < n; ++i) c[size_t(i) * m + j] = T::raw(ModularField<T>::dot(left.data() + size_t(i) * inner, column.data(), inner));
		}
		return c;
	}
}

#if CP_GCC_X86
#pragma GCC pop_options
#endif
}


#line 1 "components/matrix_elimination_modular.hpp"



#line 6 "components/matrix_elimination_modular.hpp"

namespace matrix_detail {
#if CP_GCC_X86
#pragma GCC push_options
#pragma GCC optimize("O3")
#endif
template <class Ops>
struct ModularElimination {
	using V = typename Ops::V;
	using Rows = const V *const *;
	static constexpr V mod = Ops::mod;
	static constexpr V inv32 = [] { V v = mod; for (int i = 0; i < 4; ++i) v *= 2 - mod * v; return v; }();
	static constexpr int batch = mod <= (1u << 30) ? 16 : 4;
#if CP_GNU_X86
	template <int width>
	[[gnu::always_inline]] static inline void panel(V *dst, Rows src, const V *coeff, int count, int first, int length) {
		typedef V D __attribute__((vector_size(width * 4)));
		typedef uint64_t Q __attribute__((vector_size(width * 4)));
		V enc[batch];
		for (int k = 0; k < count; ++k) enc[k] = (uint64_t(coeff[k]) << 32) % mod;
		int j = 0;
		if constexpr (mod % 2) for (; j + width <= length; j += width) {
			Q e{}, o{};
			for (int k = 0; k < count; ++k) {
				Q a, x, y, b = Q(D{} + enc[k]);
				__builtin_memcpy(&a, src[k] + first + j, sizeof(a));
				Ops::wide_mul(x, a, b);
				Ops::wide_mul(y, a >> 32, b);
				e += x;
				o += y;
			}
			D r = D((e >> 32) | (o & 0xffffffff00000000ULL)), d;
			auto split = [&](Q &v) __attribute__((always_inline)) {
				Q t;
				Ops::wide_mul(t, v, Q(D{} + inv32));
				Ops::wide_mul(v, t, Q(D{} + mod));
			};
			split(e);
			split(o);
			D v = D{} + mod - D((e >> 32) | (o & 0xffffffff00000000ULL));
			__builtin_memcpy(&d, dst + j, sizeof(d));
			if constexpr (mod <= (1u << 30)) {
				Ops::reduce(r, 2 * mod);
				r += d + v;
				Ops::reduce(r, 2 * mod);
			} else {
				Ops::reduce(r, mod);
				r += v;
				Ops::reduce(r, mod);
				r += d;
			}
			Ops::reduce(r, mod);
			__builtin_memcpy(dst + j, &r, sizeof(r));
		}
		if (j < length) (width == 16 && j + 8 <= length ? update256 : scalar)(dst + j, src, coeff, count, first + j, length - j);
	}
	[[gnu::target("avx2")]] static void update256(V *dst, Rows src, const V *coeff, int count, int first, int length) {
		panel<8>(dst, src, coeff, count, first, length);
	}
#if CP_LIBRARY_AVX512
	[[gnu::target("avx512f")]] static void update512(V *dst, Rows src, const V *coeff, int count, int first, int length) {
		panel<16>(dst, src, coeff, count, first, length);
	}
#endif
#endif
	[[gnu::noinline]] static void update(V *dst, Rows src, const V *coeff, int count, int first, int length) {
		if (!length || std::none_of(coeff, coeff + count, [](V x) { return x != 0; })) return;
		if (count == 1) return Ops::axpy(dst, src[0] + first, length, coeff[0]);
#if CP_GNU_X86
#if CP_LIBRARY_AVX512
		if (length >= 32 && avx512_product()) return update512(dst, src, coeff, count, first, length);
#endif
		if (length >= 16 && avx2()) return update256(dst, src, coeff, count, first, length);
#endif
		scalar(dst, src, coeff, count, first, length);
	}
	static void scalar(V *dst, Rows src, const V *coeff, int count, int first, int length) {
		for (int j = 0; j < length; ++j) {
			uint64_t sum = dst[j];
			for (int k = 0; k < count; ++k) sum += uint64_t(src[k][first + j]) * coeff[k];
			dst[j] = sum % mod;
		}
	}
#if CP_GCC_LINUX64
#if defined(__AVX512F__)
	static constexpr int lanes = 16;
#else
	static constexpr int lanes = 8;
#endif
	typedef V U __attribute__((vector_size(lanes * 4), aligned(1), may_alias));
	typedef uint64_t X __attribute__((vector_size(lanes * 4)));
	[[gnu::target("avx2")]] static X pair(X x) {
		asm("vpmuldq {%2,%1,%0|%0,%1,%2}" : "=v"(x) : "v"(x), "v"(x >> 32));
		return x;
	}
	[[gnu::target("avx2")]] static X mont(X x) {
		X t;
		Ops::wide_mul(t, x, X{} + inv32);
		Ops::wide_mul(t, t, X{} + mod);
		return x - t;
	}
	[[gnu::target("avx2")]] static U centered(const V *a) {
		U x = *reinterpret_cast<const U *>(a);
		return x - ((x > mod / 2) & mod);
	}
	[[gnu::target("avx2")]] static int update_rows(V *a, int n, int stride, Rows src, V **f, int first) {
		constexpr int tile = 512;
		const int start = first;
		first -= (first - stride) & (lanes - 1);
		const int len = stride - first;
		n -= n % 4;
		for (int k = 0; k < batch; ++k) Ops::scale(f[k], n, (1ULL << 32) % mod);
		for (int l = 0; l < len; l += tile) {
			X b[tile / lanes][batch + 2];
			int cols = min(tile, len - l) / lanes;
			for (int j = 0; j < cols; ++j) {
				X *y = b[j];
				y[batch] = y[batch + 1] = X{};
				int at = first + l + lanes * j;
				U mask;
				for (int i = 0; i < lanes; ++i) mask[i] = -V(at + i >= start);
				for (int k = 0; k < batch; k += 2) {
					U x = centered(src[k] + at) & mask, z = centered(src[k + 1] + at) & mask;
					asm("vpunpckldq {%2,%1,%0|%0,%1,%2}" : "=v"(y[k]) : "v"(z), "v"(x));
					asm("vpunpckhdq {%2,%1,%0|%0,%1,%2}" : "=v"(y[k + 1]) : "v"(z), "v"(x));
					for (int v = 0; v < 2; ++v) y[batch + v] += pair(y[k + v]);
				}
			}
			for (int i = 0; i < n; i += 4) {
				int r[4][batch];
				V any = 0;
				int64_t sum[4]{};
				for (int u = 0; u < 4; ++u) {
					for (int k = 0; k < batch; ++k) any |= (r[u][k] = center<mod>(f[k][i + u]));
					for (int k = 0; k < batch; k += 2) sum[u] += int64_t(r[u][k]) * r[u][k + 1];
				}
				if (!any) continue;
				for (int j = 0; j < cols; ++j) {
					X *y = b[j], s[4][2];
					for (int u = 0; u < 4; ++u)
						for (int v = 0; v < 2; ++v) s[u][v] = X{} - uint64_t(sum[u]) - y[batch + v];
#pragma GCC unroll 2
					for (int k = 0; k < batch; k += 2)
						for (int u = 0; u < 4; ++u) {
							uint64_t w;
							__builtin_memcpy(&w, r[u] + k, 8);
							for (int v = 0; v < 2; ++v) s[u][v] += pair(X(U(X{} + w) + U(y[k + v])));
						}
					for (int u = 0; u < 4; ++u) {
						U *to = reinterpret_cast<U *>(a + size_t(i + u) * stride + first + l + j * lanes);
						alignas(lanes * 4) U x;
						asm("vshufps {$221,%2,%1,%0|%0,%1,%2,221}" : "=v"(x) : "v"(mont(s[u][0])), "v"(mont(s[u][1])));
						x += *to + 2 * mod;
						Ops::reduce(x, 2 * mod);
						Ops::reduce(x, mod);
						*to = x;
					}
				}
			}
		}
		return n;
	}
#endif
	static void update_many(V *a, int n, int stride, Rows src, V **f, int first, int count) {
		int next = 0;
		V c[batch];
#if CP_GCC_LINUX64
		if constexpr (mod < (1u << 30) && mod % 2)
			if (first >= (stride & (lanes - 1)) && count == batch && stride - first >= 24 && n >= 16 && avx2())
				next = update_rows(a, n, stride, src, f, first);
#endif
		for (int i = next; i < n; ++i) {
			for (int k = 0; k < count; ++k) c[k] = f[k][i];
			update(a + size_t(i) * stride + first, src, c, count, first, stride - first);
		}
	}
	template <bool det_only = false>
	static Elimination<Ops> run(vector<V> &a, int h, int stride, int columns, bool reduced) {
		auto at = [&](size_t i) { return a.data() + i * stride; };
		Elimination<Ops> result;
		result.pivots.reserve(min(h, columns));
		vector<V> factors(size_t(h) * batch);
		V *f[batch], c[batch];
		const V *src[batch];
		int rank = 0;
		for (int first = 0; first < columns && rank < h; first += batch) {
			int end = min(columns, first + batch), start = rank;
			V active = 0;
			for (int col = first; col < end && rank < h; ++col) {
				int p = rank, done = rank - start;
				V *v = f[done] = factors.data() + size_t(done) * h;
				for (int i = rank; i < h; ++i) v[i] = det_only ? at(i)[col] : std::exchange(at(i)[col], V{});
				if (active) {
					for (int k = 0; k < done; ++k) c[k] = src[k][col];
					update(v + rank, f, c, done, rank, h - rank);
				}
				while (p < h && !v[p]) ++p;
				if (p == h) {
					if constexpr (det_only) return {{}, 0};
					continue;
				}
				V *row = at(rank);
				if (p != rank) {
					std::swap_ranges(row + col + 1, row + stride, at(p) + col + 1);
					result.determinant = Ops::neg(result.determinant);
				}
				V pivot = std::exchange(v[p], v[rank]);
				if (active) {
					for (int k = 0; k < done; ++k) c[k] = std::exchange(f[k][p], f[k][rank]);
					update(row + col + 1, src, c, done, col + 1, stride - col - 1);
				}
				result.determinant = Ops::mul(result.determinant, pivot);
				V inv = Ops::inv(pivot);
				Ops::scale(row + col + 1, stride - col - 1, det_only ? Ops::neg(inv) : inv);
				row[col] = 1;
				src[done] = row;
				if constexpr (det_only) active = active || std::any_of(v + rank + 1, v + h, [](V x) { return x; });
				else for (int i = rank + 1; i < h; ++i) active |= (v[i] = Ops::neg(v[i]));
				result.pivots.push_back(col);
				++rank;
			}
			if (!active) continue;
			int count = rank - start;
			for (int k = 0; k < count; ++k) f[k] += rank;
			update_many(at(rank), h - rank, stride, src, f, end, count);
		}
		bool full = rank == columns;
		if (reduced) for (int end = rank; end > 0;) {
			int start = std::max(0, end - batch);
			for (int k = end - 1; k >= start; --k) {
				int col = result.pivots[k], first = full ? columns : col + 1;
				const V *row = at(k);
				for (int i = start; i < k; ++i) {
					V *dst = at(i);
					if (V x = dst[col]) Ops::axpy(dst + first, row + first, stride - first, Ops::neg(x));
					dst[col] = 0;
				}
			}
			int first = full ? columns : result.pivots[start] + 1;
			for (int k = start; k < end; ++k) src[k - start] = at(k);
			for (int i = 0; i < start; ++i) {
				V *dst = at(i);
				for (int k = start; k < end; ++k) c[k - start] = Ops::neg(dst[result.pivots[k]]);
				update(dst + first, src, c, end - start, first, stride - first);
				for (int k = start; k < end; ++k) dst[result.pivots[k]] = 0;
			}
			end = start;
		}
		return result;
	}
};
#if CP_GCC_X86
#pragma GCC pop_options
#endif
}


#line 1 "components/matrix_core.hpp"



#line 1 "components/matrix_series.hpp"



#line 6 "components/matrix_series.hpp"

namespace matrix_detail {
template <class M>
M binary_sum(const M &a, std::uint64_t k) {
	if (!k) return M(a.rows());
	M sum = M::identity(a.rows());
	if (k == 1) return sum;
	sum += a;
	if (k == 2) return sum;
	M power = a * a;
	auto bit = std::bit_floor(k) >> 1;
	if (k & bit) {
		sum += power;
		if (bit == 1) return sum;
		power *= a;
	}
	for (bit >>= 1; bit > 1; bit >>= 1) {
		sum += power * sum;
		power *= power;
		if (k & bit) {
			sum += power;
			power *= a;
		}
	}
	if (k & 1) sum += power * (sum + power);
	else sum += power * sum;
	return sum;
}
}


#line 10 "components/matrix_core.hpp"
#include <initializer_list>
#line 17 "components/matrix_core.hpp"

template <class T>
struct LinearSolution {
	std::vector<T> particular;
	std::vector<std::vector<T>> basis;
};

namespace matrix_detail {
template <class T>
std::optional<std::pair<T, std::vector<T>>> block_inverse(const std::vector<T> &a, int n, bool adjugate);

template <class T> struct FastMatrixArithmetic;
template <class T> struct PlainMatrixArithmetic;
#ifdef CP_MATRIX_LIGHT_API
template <class T> using DefaultMatrixArithmetic = PlainMatrixArithmetic<T>;
#else
template <class T> using DefaultMatrixArithmetic = FastMatrixArithmetic<T>;
#endif
}

template <class T, class Arithmetic = matrix_detail::DefaultMatrixArithmetic<T>>
class [[nodiscard, gnu::warn_unused]] Matrix {
	static_assert(!std::is_same_v<T, bool>);
	using Eps = long double;
	using Vec = std::vector<T>;
	using Echelon = std::pair<Matrix, std::vector<int>>;
	friend std::optional<std::pair<T, Vec>> matrix_detail::block_inverse<T>(const Vec &, int, bool);
	int h = 0, w = 0;
	Vec a;
	Matrix(Vec &&values, int rows, int cols) : h(rows), w(cols), a(std::move(values)) {}
	std::pair<T, std::vector<int>> reduce(int columns, bool reduced, Eps eps) {
		assert(eps >= 0);
		return Arithmetic::field(a, [&]<class Ops>(auto &work) {
			auto res = [&] {
				if constexpr (requires { Arithmetic::template eliminate<Ops>(work, h, w, columns, reduced, eps); })
					return Arithmetic::template eliminate<Ops>(work, h, w, columns, reduced, eps);
				else return matrix_detail::eliminate<Ops, Arithmetic::modular>(work, h, w, columns, reduced, eps);
			}();
			return std::pair{T(res.determinant), std::move(res.pivots)};
		});
	}
	static std::vector<Vec> nullspace(const Matrix &r, const std::vector<int> &piv, int vars) {
		std::vector<bool> pivot(vars);
		for (int p : piv) pivot[p] = true;
		std::vector<Vec> basis;
		basis.reserve(vars - piv.size());
		for (int col = 0; col < vars; ++col) if (!pivot[col]) {
			Vec v(vars, T(0));
			v[col] = T{1};
			for (int i = 0; i < int(piv.size()); ++i) v[piv[i]] = -r(i, col);
			basis.push_back(std::move(v));
		}
		return basis;
	}
	Matrix augment() const {
		static_assert(!matrix_detail::integer<T>);
		assert(h == w && w <= std::numeric_limits<int>::max() / 2);
		Matrix work(h, w * 2);
		for (int i = 0; i < h; ++i) {
			std::ranges::copy((*this)[i], work[i].begin());
			work(i, w + i) = T{1};
		}
		return work;
	}

	template <bool det_only = false>
	std::pair<T, int> summary(Eps eps) const {
		assert(eps >= 0);
		if constexpr (requires { Arithmetic::template summary<det_only>(a, h, w); })
			return Arithmetic::template summary<det_only>(a, h, w);
		else if constexpr (requires { Arithmetic::summary(a, h, w); }) return Arithmetic::summary(a, h, w);
		else {
			auto [d, piv] = Matrix(*this).reduce(w, false, eps);
			return {d, int(piv.size())};
		}
	}
	Echelon echelon(bool reduced, Eps eps) const {
		Matrix work = *this;
		auto piv = work.reduce(w, reduced, eps).second;
		return {std::move(work), std::move(piv)};
	}

  public:
	using value_type = T;
	using Solution = LinearSolution<T>;
	static constexpr Eps default_epsilon = std::is_floating_point_v<T> ? 1e-12L : 0;
	Matrix() = default;
	explicit Matrix(int n) : Matrix(n, n) {}
	Matrix(int rows, int columns, T value = T(0)) : h(rows), w(columns) {
		assert(rows >= 0 && columns >= 0);
		a.assign(std::size_t(h) * w, value);
	}
	Matrix(std::initializer_list<std::initializer_list<T>> values) : Matrix(int(values.size()), values.size() ? int(values.begin()->size()) : 0) {
		int i = 0;
		for (const auto &row : values) {
			assert(int(row.size()) == w);
			std::ranges::copy(row, (*this)[i++].begin());
		}
	}
	[[nodiscard]] explicit Matrix(const std::vector<Vec> &values) : Matrix(int(values.size()), values.empty() ? 0 : int(values[0].size())) {
		for (int i = 0; i < h; ++i) {
			assert(int(values[i].size()) == w);
			std::ranges::copy(values[i], (*this)[i].begin());
		}
	}
	Matrix(const Matrix &) = default;
	Matrix &operator=(const Matrix &) = default;
	Matrix(Matrix &&other) noexcept { swap(other); }
	Matrix &operator=(Matrix &&other) noexcept {
		if (this != &other) { Matrix next(std::move(other)); swap(next); }
		return *this;
	}
	void swap(Matrix &other) noexcept { std::swap(h, other.h); std::swap(w, other.w); a.swap(other.a); }
	[[nodiscard]] int rows() const { return h; }
	[[nodiscard]] int cols() const { return w; }
	[[nodiscard]] bool empty() const { return !h || !w; }
	[[nodiscard]] T *data() { return a.data(); }
	[[nodiscard]] const T *data() const { return a.data(); }
	[[nodiscard]] std::span<T> operator[](int i) { assert(0 <= i && i < h); return std::span(a).subspan(std::size_t(i) * w, w); }
	[[nodiscard]] std::span<const T> operator[](int i) const { assert(0 <= i && i < h); return std::span(a).subspan(std::size_t(i) * w, w); }
	[[nodiscard]] T &operator()(int i, int j) { assert(0 <= j && j < w); return (*this)[i][j]; }
	[[nodiscard]] const T &operator()(int i, int j) const { assert(0 <= j && j < w); return (*this)[i][j]; }
	[[nodiscard]] bool operator==(const Matrix &) const = default;
	static Matrix identity(int n) {
		Matrix res(n);
		for (int i = 0; i < n; ++i) res(i, i) = T{1};
		return res;
	}
	void fill(T value) { std::fill(a.begin(), a.end(), value); }
	Matrix transpose() const {
		Matrix res(w, h);
		for (int i = 0; i < h; i += 32) for (int j = 0; j < w; j += 32)
			for (int x = i; x < std::min(h, i + 32); ++x) for (int y = j; y < std::min(w, j + 32); ++y) res(y, x) = (*this)(x, y);
		return res;
	}
	Matrix submatrix(int row_l, int row_r, int col_l, int col_r) const {
		assert(0 <= row_l && row_l <= row_r && row_r <= h && 0 <= col_l && col_l <= col_r && col_r <= w);
		Matrix res(row_r - row_l, col_r - col_l);
		for (int i = row_l; i < row_r; ++i) std::copy((*this)[i].begin() + col_l, (*this)[i].begin() + col_r, res[i - row_l].begin());
		return res;
	}
	Matrix operator-() const { Matrix res = *this; for (auto &x : res.a) x = -x; return res; }
	Matrix &operator+=(const Matrix &b) { assert(h == b.h && w == b.w); for (std::size_t i = 0; i < a.size(); ++i) a[i] += b.a[i]; return *this; }
	Matrix &operator-=(const Matrix &b) { assert(h == b.h && w == b.w); for (std::size_t i = 0; i < a.size(); ++i) a[i] -= b.a[i]; return *this; }
	Matrix &operator*=(const Matrix &b) { return *this = *this * b; }
	Matrix &operator*=(T x) { for (auto &v : a) v *= x; return *this; }
	Matrix &operator/=(T x) { static_assert(!matrix_detail::integer<T>); assert(x != T(0)); return *this *= T{1} / x; }
	friend Matrix operator+(Matrix a, const Matrix &b) { a += b; return a; }
	friend Matrix operator-(Matrix a, const Matrix &b) { a -= b; return a; }
	friend Matrix operator*(const Matrix &a, const Matrix &b) {
		assert(a.w == b.h);
		return Matrix(Arithmetic::multiply(a.a, b.a, a.h, a.w, b.w), a.h, b.w);
	}
	friend Matrix operator*(Matrix a, T x) { a *= x; return a; }
	friend Matrix operator*(T x, Matrix a) { a *= x; return a; }
	friend Matrix operator/(Matrix a, T x) { a /= x; return a; }
	[[nodiscard]] Vec operator*(const Vec &v) const {
		assert(int(v.size()) == w);
		return Arithmetic::multiply(a, v, h, w, 1);
	}
	Matrix pow(std::uint64_t k) const {
		assert(h == w);
		if (!k) return identity(h);
		if (k == 1) return *this;
		if (auto power = Arithmetic::power(a, h, k)) return Matrix(std::move(*power), h, h);
		Matrix x = *this;
		for (; !(k & 1); k >>= 1) x *= x;
		if (k == 1) return x;
		Matrix res = x;
		for (k >>= 1; k; k >>= 1) {
			x *= x;
			if (k & 1) res *= x;
		}
		return res;
	}
	Matrix pow_sum(std::uint64_t k) const {
		assert(h == w);
		if (auto sum = Arithmetic::power(a, h, k, true)) return Matrix(std::move(*sum), h, h);
		return matrix_detail::binary_sum(*this, k);
	}
	template <class Normalize>
	Matrix pow(std::uint64_t exponent, Normalize normalize) const {
		assert(h == w);
		Matrix res = identity(h), x = *this;
		normalize(res);
		normalize(x);
		while (exponent) {
			if (exponent & 1) {
				res *= x;
				normalize(res);
			}
			exponent >>= 1;
			if (exponent) {
				x *= x;
				normalize(x);
			}
		}
		return res;
	}
	[[nodiscard]] T trace() const { assert(h == w); T res = T(0); for (int i = 0; i < h; ++i) res += (*this)(i, i); return res; }
	[[nodiscard]] T det(Eps eps = default_epsilon) const {
		assert(h == w);
		if constexpr (matrix_detail::integer<T>) {
			return matrix_detail::integer_determinant(a, h);
		} else {
			auto [value, r] = summary<true>(eps);
			return r == h ? value : T(0);
		}
	}
	[[nodiscard]] int rank(Eps eps = default_epsilon) const { return summary(eps).second; }
	[[nodiscard]] Echelon row_echelon(Eps eps = default_epsilon) const { return echelon(false, eps); }
	[[nodiscard]] Echelon rref(Eps eps = default_epsilon) const { return echelon(true, eps); }

	[[nodiscard]] std::optional<Matrix> inverse(Eps eps = default_epsilon) const {
		assert(h == w && eps >= 0);
		if constexpr (requires { Arithmetic::inverse(a, h, false); }) if (auto fast = Arithmetic::inverse(a, h, false)) {
			if (fast->second.empty()) return std::nullopt;
			return Matrix(std::move(fast->second), h, h);
		}
		auto res = gaussian<false>(eps).second;
		if (res.h != h) return std::nullopt;
		return res;
	}
	[[nodiscard]] std::vector<Vec> kernel(Eps eps = default_epsilon) const {
		auto [work, piv] = rref(eps);
		return nullspace(work, piv, w);
	}
	[[nodiscard]] std::optional<Solution> solve(const Vec &b, Eps eps = default_epsilon) const {
		assert(int(b.size()) == h && w < std::numeric_limits<int>::max());
		Matrix work(h, w + 1);
		for (int i = 0; i < h; ++i) {
			std::ranges::copy((*this)[i], work[i].begin());
			work(i, w) = b[i];
		}
		auto piv = work.reduce(w, true, eps).second;
		for (int i = int(piv.size()); i < h; ++i) if (!matrix_detail::Field<T>::zero(work(i, w), eps)) return std::nullopt;
		Solution res{Vec(w, T(0)), nullspace(work, piv, w)};
		for (int i = 0; i < int(piv.size()); ++i) res.particular[piv[i]] = work(i, w);
		return res;
	}
	[[nodiscard]] Vec characteristic_polynomial(Eps eps = default_epsilon) const {
		assert(h == w && eps >= 0);
		if constexpr (requires { Arithmetic::characteristic(a, h); })
			if (auto res = Arithmetic::characteristic(a, h)) return std::move(*res);
		auto work = a;
		return Arithmetic::field(work, [&]<class Ops>(auto &b) {
			using V = typename Ops::V;
			auto at = [&](int i, int j) -> V& { return b[std::size_t(i) * w + j]; };
			std::vector<V> factors(Arithmetic::modular ? h : 0);
			for (int k = 1; k < h; ++k) {
				int pivot = -1;
				for (int i = k; i < h; ++i) if (!Ops::zero(at(i, k - 1), eps)
					&& (pivot < 0 || Ops::better(at(i, k - 1), at(pivot, k - 1)))) pivot = i;
				if (pivot < 0) continue;
				if (pivot != k) {
					for (int j = 0; j < w; ++j) std::swap(at(k, j), at(pivot, j));
					for (int i = 0; i < h; ++i) std::swap(at(i, k), at(i, pivot));
				}
				V inverse = Ops::inv(at(k, k - 1));
				[[maybe_unused]] bool any = false;
				for (int i = k + 1; i < h; ++i) {
					V factor = Ops::mul(at(i, k - 1), inverse);
					if constexpr (Arithmetic::modular) factors[i] = factor;
					if (Ops::zero(factor, eps)) continue;
					any = true;
					Ops::axpy(b.data() + std::size_t(i) * w + k, b.data() + std::size_t(k) * w + k, w - k, Ops::neg(factor));
					at(i, k - 1) = V(0);
					if constexpr (!Arithmetic::modular)
						for (int j = 0; j < h; ++j) at(j, k) = Ops::add(at(j, k), Ops::mul(factor, at(j, i)));
				}
				if constexpr (Arithmetic::modular) if (any)
					for (int j = 0; j < h; ++j)
						at(j, k) = Ops::add(at(j, k), Ops::dot(&at(j, k) + 1, factors.data() + k + 1, h - k - 1));
			}
			std::vector<std::vector<V>> p(h + 1);
			p[0] = {V(1)};
			for (int n = 1; n <= h; ++n) {
				p[n].assign(n + 1, V(0));
				std::ranges::copy(p[n - 1], p[n].begin() + 1);
				Ops::axpy(p[n].data(), p[n - 1].data(), n, Ops::neg(at(n - 1, n - 1)));
				V product = 1;
				for (int i = n - 2; i >= 0; --i) {
					product = Ops::mul(product, at(i + 1, i));
					V factor = Ops::mul(product, at(i, n - 1));
					Ops::axpy(p[n].data(), p[i].data(), i + 1, Ops::neg(factor));
				}
			}
			Vec res(h + 1);
			for (int i = 0; i <= h; ++i) res[i] = T(p[h][i]);
			return res;
		});
	}
	Matrix adjugate(Eps eps = default_epsilon) const {
		assert(h == w && eps >= 0);
		if constexpr (requires { Arithmetic::inverse(a, h, true); }) if (auto fast = Arithmetic::inverse(a, h, true)) {
			return Matrix(std::move(fast->second), h, h);
		}
		return gaussian<true>(eps).second;
	}
  private:
	template <bool Adj>
	std::pair<T, Matrix> gaussian(Eps eps) const {
		auto work = augment();
		auto [det, piv] = work.reduce(w, true, eps);
		if (int(piv.size()) == h) {
			auto res = work.submatrix(0, h, w, w * 2);
			if constexpr (Adj) res *= det;
			return {det, std::move(res)};
		}
		if constexpr (!Adj) return {T(0), Matrix()};
		else {
			Matrix res(h);
			if (int(piv.size()) + 1 == h) {
				int col = 0;
				while (col < h - 1 && piv[col] == col) ++col;
				if ((h - 1 - col) & 1) det = -det;
				for (int i = 0; i < h; ++i) {
					T x = i == col ? det : -work(i - (i > col), col) * det;
					for (int j = 0; j < w; ++j) res(i, j) = x * work(h - 1, w + j);
				}
			}
			return {T(0), std::move(res)};
		}
	}
};


#line 7 "components/matrix_block_inverse.hpp"

namespace matrix_detail {
template <class T>
struct GaussianMatrixArithmetic {
	static constexpr bool modular = small_modint<T>;
	template <class Ops, bool det_only = false>
	static auto eliminate(vector<typename Ops::V> &a, int h, int stride, int columns, bool reduced, long double eps) {
		if constexpr (modular) if (h >= 32 && columns >= 32) return ModularElimination<Ops>::template run<det_only>(a, h, stride, columns, reduced);
		return matrix_detail::eliminate<Ops, modular>(a, h, stride, columns, reduced, eps);
	}
	template <class F>
	static auto field(vector<T> &a, F &&f) { return matrix_detail::field(a, std::forward<F>(f)); }
};

template <class T>
optional<std::pair<T, vector<T>>> block_inverse(const vector<T> &a, int n, bool adjugate) {
	if (n < 112) return nullopt;
	int h = n / 2, k = n - h;
	for (int i = 0; i < h; ++i) {
		bool row = false, column = false;
		for (int j = 0; j < h; ++j) {
			row |= a[size_t(i) * n + j] != T(0);
			column |= a[size_t(j) * n + i] != T(0);
		}
		if (!row || !column) return nullopt;
	}
	auto extract = [&](int r, int c, int rows, int cols) {
		vector<T> block(size_t(rows) * cols);
		for (int i = 0; i < rows; ++i) std::copy_n(a.data() + size_t(r + i) * n + c, cols, block.data() + size_t(i) * cols);
		return block;
	};
	auto solve = [](vector<T> block, int size, bool adj) {
		if (auto fast = block_inverse(block, size, adj)) return std::move(*fast);
		Matrix<T, GaussianMatrixArithmetic<T>> m;
		m.h = m.w = size;
		m.a = std::move(block);
		auto [det, res] = adj ? m.template gaussian<true>(0) : m.template gaussian<false>(0);
		return std::pair{det, std::move(res.a)};
	};
	auto [da, ai] = solve(extract(0, 0, h, h), h, false);
	if (ai.empty()) return nullopt;
	auto b = extract(0, h, h, k), c = extract(h, 0, k, h), d = extract(h, h, k, k);
	auto v = multiply(c, ai, k, h, h), vb = multiply(v, b, k, h, k);
	for (size_t i = 0; i < d.size(); ++i) d[i] -= vb[i];
	auto [ds, si] = solve(std::move(d), k, adjugate);
	if (si.empty()) return std::pair{T(0), vector<T>{}};
	auto u = multiply(ai, b, h, h, k);
	auto r = multiply(u, si, h, k, k), t = multiply(si, v, k, k, h);
	auto rv = multiply(r, v, h, k, h);
	for (size_t i = 0; i < ai.size(); ++i) ai[i] = (adjugate ? ai[i] * ds : ai[i]) + rv[i];
	vector<T> result(a.size());
	for (int i = 0; i < h; ++i) {
		std::copy_n(ai.data() + size_t(i) * h, h, result.data() + size_t(i) * n);
		for (int j = 0; j < k; ++j) result[size_t(i) * n + h + j] = -r[size_t(i) * k + j];
	}
	for (int i = 0; i < k; ++i) {
		for (int j = 0; j < h; ++j) result[size_t(h + i) * n + j] = -t[size_t(i) * h + j];
		std::copy_n(si.data() + size_t(i) * k, k, result.data() + size_t(h + i) * n + h);
	}
	if (adjugate) for (auto &x : result) x *= da;
	return std::pair{da * ds, std::move(result)};
}

}


#line 1 "components/matrix_power.hpp"



#line 9 "components/matrix_power.hpp"

#if CP_GCC_X86
#pragma GCC push_options
#pragma GCC optimize("O3")
#endif

namespace matrix_detail {
constexpr bool prime_modulus(uint32_t p) {
	if (p < 2) return false;
	for (uint32_t d = 2; uint64_t(d) * d <= p; ++d) if (p % d == 0) return false;
	return true;
}

template <class T>
struct FrobeniusPower {
	using Ops = ModularField<T>;
	using V = uint32_t;
	using Row = vector<V>;
	using Rows = vector<Row>;
	using Engine = ModularElimination<Ops>;
	static constexpr int count = Engine::batch;
	using Sources = const V *[count];
	using Coeff = V[count];
	static int padded(int n) { return (n + 15) & ~15; }
	int n, stride = padded(n);
	Rows basis;
	vector<int> pivots;
	Row matrix, inverses;
	uint64_t random = 0x243f6a8885a308d3ULL;
	explicit FrobeniusPower(std::span<const T> a, int size)
		: n(size), matrix(residues(a, size_t(n) * (stride - n))), inverses(size) {}
	V *tail(Row &x) { return x.data() + x.size() - stride; }
	V *upper_row(size_t i) { return basis[i].data() + stride; }
	static optional<vector<T>> functional(std::span<const T> a, int n, uint64_t k) {
		using Edge = std::pair<int, V>;
		vector<Edge> f(n);
		for (int i = 0; i < n; ++i) {
			for (int j = 0; j < n; ++j) if (V x = a[size_t(i) * n + j].val()) {
				if (f[i].second) return nullopt;
				f[i] = {j, x};
			}
		}
		vector<Edge> p(n), next(n);
		for (int i = 0; i < n; ++i) p[i] = {i, 1};
		auto step = [&](Edge e) {
			auto [j, x] = f[e.first];
			return Edge{j, Ops::mul(e.second, x)};
		};
		for (; k; k >>= 1) {
			if (k & 1) for (Edge &e : p) e = step(e);
			if (k == 1) break;
			std::transform(f.begin(), f.end(), next.begin(), step);
			f.swap(next);
		}
		vector<T> result(a.size(), T(0));
		for (int i = 0; i < n; ++i) result[size_t(i) * n + p[i].first] = T::raw(p[i].second);
		return result;
	}
	Row chain(int skip, int first, bool unit) {
		int prefix = 0;
		while (prefix < skip && pivots[prefix] == prefix) ++prefix;
		auto space = [&](int m) { return 2 * size_t(stride) + count + m - prefix; };
		Row x(space(skip));
		for (int p : pivots) x[p] = 1;
		V any = 0;
		int pos = 0;
		for (int i = n - 1; i >= 0; --i) {
			if (x[i]) {
				x[i] = 0;
				continue;
			}
			pos = i;
			if (unit) continue;
			random ^= random << 7;
			random ^= random >> 9;
			any |= (x[i] = random % Ops::mod);
		}
		if (!any) x[pos] = 1;
		for (;;) {
			const int m = int(basis.size());
			V *y = tail(x);
			std::copy_n(x.data(), stride, y);
			V *factors = x.data() + stride;
			Sources source;
			Coeff coeff;
			for (int j = std::exchange(skip, 0); j < m; j += count) {
				int used = min(count, m - j), begin = min(prefix, j);
				for (int u = 0; u < used; ++u) {
					coeff[u] = y[pivots[j + u]];
					source[u] = tail(basis[j + u]);
				}
				Engine::update(y + begin, source, coeff, used, begin, stride - begin);
			}
			std::copy(y, y + prefix, factors);
			for (int i = prefix; i < m; ++i) factors[i] = std::exchange(y[pivots[i]], V{});
			int p = prefix;
			while (p < n && !y[p]) ++p;
			if (p == n) {
				for (int i = m - 1; i >= first; --i) {
					factors[i] = Ops::mul(factors[i], inverses[i]);
					if (factors[i]) Ops::axpy(factors + first, upper_row(i) + first, i - first, Ops::neg(factors[i]));
				}
				return Row(factors, factors + m);
			}
			std::fill(factors + m + 1, y + prefix, 0);
			factors[m] = y[p];
			inverses[m] = Ops::inv(y[p]);
			y[p] = 0;
			Ops::scale(y + p, n - p, Ops::neg(inverses[m]));
			if (prefix == m && p == m) ++prefix;
			pivots.push_back(p);
			for (int i = m - m % count; i < m; ++i)
				if (V v = tail(basis[i])[p]) Ops::axpy(tail(basis[i]) + p, y + p, n - p, v);
			basis.push_back(std::move(x));
			x.assign(space(m + 1), 0);
			if (std::exchange(unit, false)) std::copy_n(matrix.data() + size_t(pos) * n, n, x.data());
#if CP_LIBRARY_AVX512
			else if (n >= 96 && avx512_product())
				product_packed_avx512<Ops::mod, 13>(basis.back().data(), matrix.data(), x.data(), stride / 16, n, 16);
#endif
			else for (int i = 0; i < n; i += count) {
				int len = min(count, n - i);
				for (int j = 0; j < len; ++j) source[j] = matrix.data() + size_t(i + j) * n;
				Engine::update(x.data(), source, basis.back().data() + i, len, 0, stride);
			}
		}
	}
	static Row power(const Row &r, uint64_t k) {
		int d = int(r.size());
		if (d == 1) {
			V x = r[0], v = 1;
			if (k && x < 2) return {x};
			for (; k; k >>= 1, x = Ops::mul(x, x)) if (k & 1) v = Ops::mul(v, x);
			return {v};
		}
		int bits = std::bit_width(k / d), width = padded(d);
		Row p((k >> bits) + 1), q, b(d + 2 * count - 2 + 15), remainders(size_t(width) * min(count, d));
		p.back() = 1;
		V *w = b.data() + count - 1;
		Sources terms, rows;
		for (int j = 0; bits && j < min(d, count); ++j) {
			terms[j] = w - j;
			V *to = remainders.data() + size_t(j) * width;
			rows[j] = to;
			if (j) {
				std::copy_n(rows[j - 1], d - 1, to + 1);
				Ops::axpy(to, r.data(), d, rows[j - 1][d - 1]);
			} else std::copy(r.begin(), r.end(), to);
		}
		while (bits) {
			int m = int(p.size()), shift = (k >> --bits) & 1;
			int length = 2 * m - 1 + shift;
			q.assign(length + 15, 0);
			for (int i = count; i < m; ++i) w[i] = Ops::add(p[i], p[i]);
			for (int i = 0; i < m; i += count) {
				int used = min(count, m - i);
				std::copy_n(p.data() + i, used, w + i);
				Engine::update(q.data() + shift + 2 * i, terms, p.data() + i, used, i, padded(m - i + used - 1));
				std::fill_n(w + i, used, 0);
			}
			for (int i = length; i > d;) {
				int used = min(count, i - d);
				i -= used;
				Engine::update(q.data() + i - d, rows, q.data() + i, used, 0, width);
			}
			q.resize(min(d, length));
			p.swap(q);
		}
		p.resize(d);
		return p;
	}
	static Row power_sum(const Row &r, uint64_t k) {
		Row extended(r.size() + 1);
		extended[0] = Ops::neg(r[0]);
		for (size_t i = 1; i < r.size(); ++i) extended[i] = Ops::add(r[i - 1], Ops::neg(r[i]));
		extended.back() = Ops::add(r.back(), 1);
		auto p = power(extended, k);
		for (size_t i = r.size(); i > 1; --i) p[i - 1] = Ops::add(p[i - 1], p[i]);
		p.erase(p.begin());
		return p;
	}
	optional<Rows> decompose(bool diagonal = true) {
		basis.reserve(n), pivots.reserve(n);
		for (int attempt = 0; attempt < 3; ++attempt) {
			basis.clear(), pivots.clear();
			Rows relations;
			bool valid = true;
			while (int(basis.size()) < n) {
				const int start = int(basis.size());
				auto rec = chain(start, diagonal ? 0 : start, start && !attempt && relations.back().size() == 1);
				const int d = int(basis.size()) - start;
				if (!diagonal && !start && d <= 2) return nullopt;
				if (diagonal && start) {
					int at = 0;
					for (const auto &prior : relations) {
						int end = at + int(prior.size());
						for (int j = end - 1; j >= at + d; --j) if (V c = rec[j]) {
							Ops::axpy(rec.data() + j - d, rec.data() + start, d, c);
							for (int k = 0; k < d; ++k) {
								int i = j - d + k;
								Ops::axpy(basis[start + k].data(), basis[i].data(), stride + i + 1, Ops::neg(c));
							}
						}
						for (int j = at; j < min(end, at + d); ++j) if (rec[j]) valid = false;
						at = end;
					}
					if (!valid) break;
				}
				relations.emplace_back(rec.begin() + start, rec.end());
			}
			if (!valid) continue;
			return relations;
		}
		return nullopt;
	}
	optional<vector<T>> characteristic() {
		bool up = true, low = true;
		for (int i = 0; i < n && (up || low); ++i) for (int j = 0; j < i; ++j) {
			up &= matrix[size_t(i) * n + j] == 0;
			low &= matrix[size_t(j) * n + i] == 0;
		}
		optional<Rows> relations;
		if (up || low) {
			relations.emplace();
			for (int i = 0; i < n; ++i) relations->push_back({matrix[size_t(i) * n + i]});
		} else relations = decompose(false);
		if (!relations) return nullopt;
		Row p{1};
		for (const auto &relation : *relations) {
			const int d = int(relation.size());
			Row next(p.size() + d);
			for (int i = 0; i < int(p.size()); ++i) {
				next[i + d] = Ops::add(next[i + d], p[i]);
				if (p[i]) Ops::axpy(next.data() + i, relation.data(), d, Ops::neg(p[i]));
			}
			p = std::move(next);
		}
		vector<T> result(p.size());
		for (size_t i = 0; i < p.size(); ++i) result[i] = T::raw(p[i]);
		return result;
	}
	template<auto evaluate = power>
	optional<vector<T>> run(uint64_t exponent, bool consume = false) {
		auto relations = decompose();
		if (!relations) return nullopt;
		Row columns, block(size_t(n) * count);
		if (consume) columns.swap(matrix);
		columns.assign(size_t(n) * stride, 0);
		auto at = [&](size_t j) { return columns.data() + j * stride; };
		V *f[count], c[count];
		Sources src;
		int start = 0;
		const Row *last = nullptr;
		Row p, lead, next;
		for (const auto &r : *relations) {
			int d = int(r.size());
			if (!last || *last != r) p = evaluate(r, exponent);
			last = &r;
			lead.resize(d), next.assign(2 * d, 0);
			for (int i = 0; i < d; ++i)
				lead[i] = Ops::add(p[d - i - 1], Ops::dot(lead.data(), r.data() + d - i, i));
			for (int i = 0; i < d;) {
				int len = min(count, d - i);
				for (int k = 0; k < len; ++k, ++i) {
					src[k] = basis[start + i].data();
					f[k] = block.data() + size_t(k) * n;
					V *x = next.data() + d - i;
					*x = p[i];
					Ops::axpy(x + 1, lead.data(), d - 1, r[i]);
					std::copy_n(x, d, f[k]);
				}
				Engine::update_many(at(start), d, stride, src, f, 0, len);
			}
			start += d;
		}
		for (int rev : {0, 1}) for (int t = 0; t < n;) {
			int first = t, len = rev ? (n - t - 1) % count + 1 : min(count, n - t);
			for (int u = 0; u < len; ++u, ++t) {
				int j = rev ? n - 1 - t : t;
				if (!rev) {
					for (int i = 0; i < u; ++i) c[i] = f[i][j];
					Engine::update(at(j), src, c, u, 0, stride);
					Ops::scale(at(j), n, inverses[j]);
				}
				src[u] = at(j);
				f[u] = block.data() + size_t(u) * n;
				for (int k = rev ? 0 : j + 1; k < (rev ? n - first - len : n); ++k)
					f[u][k] = rev ? tail(basis[k])[pivots[j]] : Ops::neg(upper_row(k)[j]);
			}
			int l = rev ? 0 : t;
			for (int i = 0; i < len; ++i) f[i] += l;
			Engine::update_many(at(l), n - t, stride, src, f, 0, len);
			if (!rev) for (int i = first; i + 1 < t; ++i) {
				for (int j = i + 1; j < t; ++j) c[j - i - 1] = tail(basis[i])[pivots[j]];
				Engine::update(at(i), src + (i + 1 - first), c, t - i - 1, 0, stride);
			}
		}
		basis.clear();
		vector<T> result(size_t(n) * n);
		for (int j = 0; j < n; ++j) for (int i = 0; i < n; ++i)
			result[size_t(pivots[j]) * n + i] = T::raw(at(j)[i]);
		return result;
	}
};
}

#if CP_GCC_X86
#pragma GCC pop_options
#endif


#line 6 "math/matrix.hpp"

namespace matrix_detail {
template <class T>
struct FastMatrixArithmetic : GaussianMatrixArithmetic<T> {
	using GaussianMatrixArithmetic<T>::modular;
	template <bool det_only = false>
	static auto summary(const vector<T> &a, int h, int w) requires modular {
		auto b = residues(a);
		auto r = GaussianMatrixArithmetic<T>::template eliminate<ModularField<T>, det_only>(b, h, w, w, false, 0);
		return std::pair{T::raw(r.determinant), int(r.pivots.size())};
	}
	static vector<T> multiply(const vector<T> &a, const vector<T> &b, int n, int inner, int m) {
		return matrix_detail::multiply(a, b, n, inner, m);
	}
	static optional<std::pair<T, vector<T>>> inverse(const vector<T> &a, int n, bool adjugate) {
		if constexpr (modular) return block_inverse(a, n, adjugate);
		return nullopt;
	}
	static optional<vector<T>> characteristic(const vector<T> &a, int n) {
		if constexpr (small_modint<T>) if constexpr (prime_modulus(T::mod())) {
			if (n >= 32) return FrobeniusPower<T>(a, n).characteristic();
		}
		return nullopt;
	}
	static optional<vector<T>> power(const vector<T> &a, int n, uint64_t k, bool sum = false) {
		if constexpr (small_modint<T>) if (n >= 16) {
			using F = FrobeniusPower<T>;
			if (!sum) if (auto p = F::functional(a, n, k)) return p;
			if constexpr (prime_modulus(T::mod())) {
				unsigned limit = sum ? (n < 64 ? 1024 : 64) : 256;
				if (n >= 128 && T::mod() >= 65536 && T::mod() < (1 << 30)) limit = sum ? 16 : 65;
				if (k < limit) return nullopt;
				F f(a, n);
				return sum ? f.template run<F::power_sum>(k, true) : f.run(k, true);
			}
		}
		return nullopt;
	}
};
}


#line 1 "components/matrix_winograd.hpp"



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


#line 17 "components/matrix_winograd.hpp"

namespace matrix_detail::winograd {
using std::size_t, std::min;

inline bool fits(int n, int k, int m) {
#if CP_GCC_LINUX64
	const int lo = min({n, k, m}), hi = std::max({n, k, m});
	return lo >= 128 && hi <= (1 << 29) && hi <= 4LL * lo && field_detail::avx2();
#else
	(void)n;
	(void)k;
	(void)m;
	return false;
#endif
}

#if CP_GCC_LINUX64
#pragma GCC push_options
_Pragma("GCC target(\"avx2\")")
#pragma GCC optimize("O3")
using X = __m256i;
constexpr int P = mint::mod(), H = P / 2, R = (1ULL << 32) % P;
constexpr std::uint64_t dot_bound = [] {
	std::uint64_t x = 0;
	for (int i = 0; i < 3; ++i) x = ((x + UINT32_MAX) >> 32) * R + UINT32_MAX + 32ULL * H * H;
	return x;
}();
static_assert(dot_bound < (std::uint64_t(2 * P) << 32) && 2LL * P < INT32_MAX);

inline X splat(int v) {
	return _mm256_set1_epi32(v);
}
inline X add(X a, X b) {
	return _mm256_add_epi32(a, b);
}
inline X sub(X a, X b) {
	return _mm256_sub_epi32(a, b);
}
inline X plus(X a, X b) {
	X s = add(a, b);
	return _mm256_min_epu32(s, sub(s, splat(2 * P)));
}
inline X minus(X a, X b) {
	X s = sub(a, b);
	return _mm256_min_epu32(s, add(s, splat(2 * P)));
}
inline X norm(X x) {
	X outside = _mm256_cmpgt_epi32(_mm256_abs_epi32(x), splat(H));
	return sub(x, _mm256_sign_epi32(splat(P), x) & outside);
}
inline X pair(X x) {
	return _mm256_mul_epi32(x, _mm256_srli_epi64(x, 32));
}
inline X fold(X x) {
	return _mm256_add_epi64(_mm256_mul_epi32(_mm256_srli_epi64(x, 32), splat(R)), x & _mm256_set1_epi64x(0xffffffffu));
}
inline X montgomery_difference(X x) {
	return _mm256_sub_epi64(x, _mm256_mul_epu32(_mm256_mul_epu32(x, splat(-998244351)), splat(P)));
}
inline X high_words(X a, X b) {
	return _mm256_castps_si256(_mm256_shuffle_ps(_mm256_castsi256_ps(a), _mm256_castsi256_ps(b), 0xdd));
}
inline X finish(X a, X b) {
	X x = high_words(montgomery_difference(a), montgomery_difference(b));
	x = add(x, _mm256_srai_epi32(high_words(a, b), 31) & splat(P));
	return _mm256_min_epu32(x, add(x, splat(2 * P)));
}
inline X negative_totals(const X *b, int k, int step) {
	X s{};
	for (int t = 0; t < k; t += 2) s = _mm256_add_epi64(s, pair(b[t / 2 * step]));
	return _mm256_sub_epi64(X{}, s);
}

[[gnu::always_inline]] inline void accumulate(X (&s)[4][2], const X *a, const X *b, int pairs) {
#pragma GCC unroll 1
	for (int h = 0; h < pairs; ++h) {
		const X *yc = b + 2 * h;
#pragma GCC unroll 4
		for (int u = 0; u < 4; ++u) {
			long long value;
			std::memcpy(&value, reinterpret_cast<const char *>(a + h) + u * 8, 8);
			X x = _mm256_set1_epi64x(value);
			for (int v = 0; v < 2; ++v) s[u][v] = _mm256_add_epi64(s[u][v], pair(add(x, yc[v])));
		}
	}
}

template <int K>
[[gnu::noinline]] void leaf(const X *a, const X *b, X *c, int n, int k, int m) {
	static_assert(K == 0 || K == 64);
	if constexpr (K) n = k = m = K;
	assert(n <= 96 && k <= 96 && m <= 96);
	constexpr int groups = K ? 2 : 3;
	X col[2 * groups * (K ? 8 : 12)];
	for (int j = 0; j < m / 8; ++j)
		for (int t = 0; t < k; t += 32) {
			col[2 * groups * j + t / 16] = negative_totals(b + j * k + t, min(32, k - t), 2);
			col[2 * groups * j + t / 16 + 1] = negative_totals(b + j * k + t + 1, min(32, k - t), 2);
		}
	for (int i = 0; i < n; i += 4, a += k / 2) {
		alignas(32) long long row[groups * 4];
		for (int t = 0; t < k; t += 32) _mm256_store_si256(reinterpret_cast<X *>(row + t / 8), negative_totals(a + t / 2, min(32, k - t), 1));
		for (int j = 0; j < m / 8; ++j, c += 4) {
			X s[4][2]{};
#pragma GCC unroll 2
			for (int t = 0; t < k; t += 32) {
#pragma GCC unroll 4
				for (int u = 0; u < 4; ++u) {
					X r = _mm256_set1_epi64x(row[u + t / 8]);
					for (int v = 0; v < 2; ++v) s[u][v] = _mm256_add_epi64(s[u][v], _mm256_add_epi64(r, col[2 * groups * j + t / 16 + v]));
				}
				const int pairs = min(16, (k - t) / 2);
				accumulate(s, a + t / 2, b + j * k + t, pairs);
				if (t + 32 < k) for (auto &v : s) for (auto &x : v) x = fold(x);
			}
#pragma GCC unroll 4
			for (int u = 0; u < 4; ++u) c[u] = finish(s[u][0], s[u][1]);
		}
	}
}

constexpr int high_bound = (H + 65535) >> 16;
constexpr int bounded_terms = UINT32_MAX / high_bound / high_bound;

inline X bounded_totals(const X *a, int k, int step, X &peak) {
	X acc{}, sum{};
#pragma GCC unroll 4
	for (int i = 0; i < k / 2; ++i) {
		X x = a[i * step];
		acc = _mm256_add_epi64(acc, pair(x));
		sum = add(sum, _mm256_madd_epi16(x, x & splat(-65536)));
	}
	peak = _mm256_max_epu32(peak, add(sum, _mm256_shuffle_epi32(sum, 0xb1)));
	return _mm256_sub_epi64(X{}, acc);
}

template <int K>
[[gnu::noinline]] void bounded_leaf(const X *a, const X *b, X *c, int n, int k, int m) {
	if constexpr (K) n = k = m = K;
	assert(n <= 96 && k <= bounded_terms && m <= 96);
	alignas(32) long long row[K ? 16 : 24][4];
	X col[K ? 8 : 12][2], peak{};
	constexpr int limit = 2 * P - (K ? K : bounded_terms) * (2 * high_bound + 1) - 1;
	static_assert(K <= bounded_terms && bounded_terms <= 96 && limit > 0);
	for (int z = 0; z < n / 4; ++z) _mm256_store_si256(reinterpret_cast<X *>(row[z]), bounded_totals(a + z * (k / 2), k, 1, peak));
	for (int z = 0; z < m / 4; ++z) {
		col[z / 2][z % 2] = bounded_totals(b + (z / 2) * k + z % 2, k, 2, peak);
		if (_mm256_movemask_epi8(_mm256_cmpeq_epi32(peak, _mm256_min_epu32(peak, splat(limit)))) != -1) [[unlikely]]
			return leaf<K>(a, b, c, n, k, m);
	}
	int j = 0;
	for (; j + 4 <= m / 8; j += 4) for (int i = 0; i < n; ++i) {
		X s[4][2];
		for (int u = 0; u < 4; ++u) for (int v = 0; v < 2; ++v)
			s[u][v] = _mm256_add_epi64(_mm256_set1_epi64x(row[i / 4][i % 4]), col[j + u][v]);
#pragma GCC unroll 2
		for (int h = 0; h < k / 2; ++h) {
			long long value;
			std::memcpy(&value, reinterpret_cast<const char *>(a + i / 4 * (k / 2) + h) + i % 4 * 8, 8);
			X x = _mm256_set1_epi64x(value);
#pragma GCC unroll 4
			for (int u = 0; u < 4; ++u) for (int v = 0; v < 2; ++v)
				s[u][v] = _mm256_add_epi64(s[u][v], pair(add(x, b[(j + u) * k + 2 * h + v])));
		}
		for (int u = 0; u < 4; ++u) c[i / 4 * (m / 2) + (j + u) * 4 + i % 4] = finish(s[u][0], s[u][1]);
	}
	for (; j < m / 8; ++j) {
		for (int i = 0; i < n / 4; ++i) {
			X s[4][2];
#pragma GCC unroll 4
			for (int u = 0; u < 4; ++u)
				for (int v = 0; v < 2; ++v) s[u][v] = _mm256_add_epi64(_mm256_set1_epi64x(row[i][u]), col[j][v]);
			accumulate(s, a + i * (k / 2), b + j * k, k / 2);
#pragma GCC unroll 4
			for (int u = 0; u < 4; ++u) c[i * (m / 2) + j * 4 + u] = finish(s[u][0], s[u][1]);
		}
	}
}

template <bool reuse = false>
inline void run(X *__restrict a, X *__restrict b, X *__restrict c, int n, int k, int m, int depth, X *__restrict work) {
	if constexpr (reuse) assert(work || (n == k && k == m));
	if (!depth) {
		if (k == 64 && m == 64 && n == 64) return bounded_leaf<64>(a, b, c, n, k, m);
		if (k > 32 && k <= bounded_terms) return bounded_leaf<0>(a, b, c, n, k, m);
		return leaf<0>(a, b, c, n, k, m);
	}
	n /= 2, m /= 2, k /= 2;
	size_t l = size_t(n) * k / 8, r = size_t(m) * k / 8, h = size_t(n) * m / 8;
	X *s = reuse ? a + 2 * l : work, *t = reuse ? b + r : s + l;
	X *p = reuse ? (h <= l ? a : (h <= r ? b : work)) : t + r;
	X *scratch = reuse ? (work ? work + (h > l && h > r ? h : 0) : c + h) : p + h;
	const auto prod = [&](X *x, X *y, X *z) { run(x, y, z, n, k, m, depth - 1, scratch); };
	for (size_t i = 0; i < l; ++i) s[i] = norm(sub(a[i], a[i + 2 * l]));
	for (size_t i = 0; i < r; ++i) t[i] = norm(sub(b[i + 3 * r], b[i + r]));
	prod(s, t, c + 2 * h);
	prod(a, b, c);
	for (size_t i = 0; i < l; ++i) s[i] = norm(add(reuse ? sub(a[i], s[i]) : a[i + 2 * l], a[i + 3 * l]));
	for (size_t i = 0; i < r; ++i) t[i] = norm(sub(reuse ? sub(b[i + 3 * r], t[i]) : b[i + r], b[i]));
	prod(s, t, c + 3 * h);
	for (size_t i = 0; i < l; ++i) s[i] = norm(sub(s[i], a[i]));
	for (size_t i = 0; i < r; ++i) t[i] = norm(sub(b[i + 3 * r], t[i]));
	if constexpr (reuse) if (!work) scratch = b;
	prod(s, t, p);
	for (size_t i = 0; i < h; ++i) {
		X x = plus(c[i], p[i]);
		c[i + h] = plus(x, c[i + 3 * h]);
		c[i + 2 * h] = plus(x, c[i + 2 * h]);
		c[i + 3 * h] = plus(c[i + 2 * h], c[i + 3 * h]);
	}
	for (size_t i = 0; i < l; ++i) s[i] = norm(sub(a[i + l], s[i]));
	for (size_t i = 0; i < r; ++i) t[i] = norm(sub(t[i], b[i + 2 * r]));
	prod(s, b + 3 * r, p);
	for (size_t i = 0; i < h; ++i) c[i + h] = plus(c[i + h], p[i]);
	prod(a + 3 * l, t, p);
	for (size_t i = 0; i < h; ++i) c[i + 2 * h] = minus(c[i + 2 * h], p[i]);
	prod(a + l, b + 2 * r, p);
	for (size_t i = 0; i < h; ++i) c[i] = plus(c[i], p[i]);
}

template <bool flip>
[[gnu::noinline]] inline void partial_product(X *a, X *b, X *c, int n, int depth) {
	if (!depth) return run(a, b, c, n, n, n, 0, nullptr);
	n /= 2;
	const size_t h = size_t(n) * n / 8;
	auto left = flip ? b : a, right = flip ? a : b;
	const size_t q = flip ? 2 * h : h, r = flip ? h : 2 * h;
	X *a0 = left, *a1 = left + q, *a2 = left + r, *a3 = left + 3 * h;
	X *b0 = right, *b1 = right + q, *b2 = right + r, *b3 = right + 3 * h;
	X *c0 = c, *c1 = c + q, *c2 = c + r, *c3 = c + 3 * h;
	auto product = [&](X *u, X *v, X *z, X *scratch) {
		run(flip ? v : u, flip ? u : v, z, n, n, n, depth - 1, scratch);
	};
	for (size_t i = 0; i < h; ++i) c3[i] = norm(sub(a0[i], a2[i]));
	for (size_t i = 0; i < h; ++i) c1[i] = norm(sub(b3[i], b1[i]));
	product(c3, c1, c2, c0);
	for (size_t i = 0; i < h; ++i) b1[i] = norm(sub(b1[i], b0[i]));
	product(a0, b0, c0, c1);
	for (size_t i = 0; i < h; ++i) c3[i] = norm(sub(a3[i], c3[i]));
	for (size_t i = 0; i < h; ++i) b1[i] = norm(sub(b3[i], b1[i]));
	product(c3, b1, c1, b0);
	product(a1, b2, b0, c3);
	for (size_t i = 0; i < h; ++i) {
		c1[i] = plus(c0[i], c1[i]);
		c2[i] = plus(c2[i], c1[i]);
		c0[i] = plus(c0[i], b0[i]);
	}
	for (size_t i = 0; i < h; ++i) c3[i] = norm(sub(a1[i], norm(sub(add(a2[i], a3[i]), a0[i]))));
	for (size_t i = 0; i < h; ++i) {
		b2[i] = norm(sub(b1[i], b2[i]));
		b1[i] = norm(sub(b3[i], b1[i]));
	}
	run<true>(flip ? b3 : c3, flip ? c3 : b3, b0, n, n, n, depth - 1, nullptr);
	for (size_t i = 0; i < h; ++i) c1[i] = plus(c1[i], b0[i]);
	for (size_t i = 0; i < h; ++i) b3[i] = norm(add(a2[i], a3[i]));
	product(b3, b1, c3, b0);
	for (size_t i = 0; i < h; ++i) {
		c1[i] = plus(c1[i], c3[i]);
		c3[i] = plus(c2[i], c3[i]);
	}
	product(a3, b2, b0, b1);
	for (size_t i = 0; i < h; ++i) c2[i] = minus(c2[i], b0[i]);
}

[[gnu::noinline]] inline void compact_product(X *a, X *b, X *z, int n, int depth) {
	n /= 2;
	--depth;
	const size_t h = size_t(n) * n / 8;
	X *a0 = a, *a1 = a + h, *a2 = a + 2 * h, *a3 = a + 3 * h;
	X *b0 = b, *b1 = b + h, *b2 = b + 2 * h, *b3 = b + 3 * h;
	X *c0 = z + h, *c1 = a2, *c2 = z, *c3 = b0;
	for (size_t i = 0; i < h; ++i) a2[i] = norm(sub(a0[i], a2[i]));
	for (size_t i = 0; i < h; ++i) b1[i] = norm(sub(b3[i], b1[i]));
	run(a2, b1, c2, n, n, n, depth, c0);
	for (size_t i = 0; i < h; ++i) b1[i] = norm(sub(sub(b3[i], b1[i]), b0[i]));
	partial_product<false>(a0, b0, c0, n, depth);
	for (size_t i = 0; i < h; ++i) {
		a2[i] = norm(add(sub(a0[i], a2[i]), a3[i]));
		a0[i] = norm(sub(a2[i], a0[i]));
	}
	partial_product<true>(a2, b1, c3, n, depth);
	for (size_t i = 0; i < h; ++i) a1[i] = norm(sub(a1[i], a0[i]));
	for (size_t i = 0; i < h; ++i) b1[i] = norm(sub(b3[i], b1[i]));
	partial_product<false>(a1, b3, c1, n, depth);
	for (size_t i = 0; i < h; ++i) a1[i] = norm(add(a1[i], a0[i]));
	partial_product<true>(a0, b1, b3, n, depth);
	for (size_t i = 0; i < h; ++i) {
		X u = plus(c0[i], b3[i]);
		c2[i] = plus(c2[i], u);
		c1[i] = plus(plus(c1[i], u), c3[i]);
		c3[i] = plus(c3[i], c2[i]);
	}
	for (size_t i = 0; i < h; ++i) b1[i] = norm(sub(b1[i], b2[i]));
	run(a3, b1, b3, n, n, n, depth, a0);
	for (size_t i = 0; i < h; ++i) c2[i] = minus(c2[i], b3[i]);
	run(a1, b2, b3, n, n, n, depth, a0);
	for (size_t i = 0; i < h; ++i) c0[i] = plus(c0[i], b3[i]);
}

template <bool left, bool transpose = false, class T>
void pack(X *v, int n, int m, int depth, int i0, int j0, const T *a, int rows, int cols) {
	if (depth) {
		for (int q = 0; q < 4; ++q)
			pack<left, transpose>(
				v + (transpose ? q / 2 + q % 2 * 2 : q) * (size_t(n) * m / 32), n / 2, m / 2, depth - 1,
				i0 + q / 2 * (n / 2), j0 + q % 2 * (m / 2), a, rows, cols);
		return;
	}
	auto get = [&](int i, int j) __attribute__((target("avx2"))) {
		X x{};
		if (i0 + i < rows && j0 + j + 8 <= cols) std::memcpy(&x, a + size_t(i0 + i) * cols + j0 + j, 32);
		else if (i0 + i < rows && j0 + j < cols) std::memcpy(&x, a + size_t(i0 + i) * cols + j0 + j, (cols - j0 - j) * 4);
		if constexpr (left && std::is_same_v<T, unsigned>) {
			field_detail::ModularField<mint>::product_vector(x, R, (std::uint64_t(R) << 32) / P);
		}
		if constexpr (std::is_same_v<T, mint>) x = _mm256_min_epu32(x, sub(x, splat(P)));
		return sub(x, _mm256_cmpgt_epi32(x, splat(H)) & splat(P));
	};
	if constexpr (transpose && left) {
		const auto pack_pairs = [](X a, X b, X c, X d, X *p, int cols) __attribute__((target("avx2"))) {
			X x0 = _mm256_unpacklo_epi64(a, b), x1 = _mm256_unpackhi_epi64(a, b);
			X y0 = _mm256_unpacklo_epi64(c, d), y1 = _mm256_unpackhi_epi64(c, d);
			p[0] = _mm256_shuffle_epi32(_mm256_permute2x128_si256(x0, y0, 0x20), 0xb1);
			if (cols > 2) p[2] = _mm256_shuffle_epi32(_mm256_permute2x128_si256(x1, y1, 0x20), 0xb1);
			if (cols > 4) p[4] = _mm256_shuffle_epi32(_mm256_permute2x128_si256(x0, y0, 0x31), 0xb1);
			if (cols > 6) p[6] = _mm256_shuffle_epi32(_mm256_permute2x128_si256(x1, y1, 0x31), 0xb1);
		};
		for (int i = 0; i < n; i += 8, v += m)
			for (int j = 0; j < m; j += 8) {
				pack_pairs(get(i, j), get(i + 1, j), get(i + 4, j), get(i + 5, j), v + j, m - j);
				pack_pairs(get(i + 2, j), get(i + 3, j), get(i + 6, j), get(i + 7, j), v + j + 1, m - j);
			}
	} else if constexpr (transpose) {
		for (int j = 0; j < m; j += 8)
			for (int i = 0; i < n; i += 2) {
				X x = get(i, j), y = get(i + 1, j);
				X lo = _mm256_unpacklo_epi32(x, y), hi = _mm256_unpackhi_epi32(x, y);
				v[j / 8 * n + i / 2] = _mm256_permute2x128_si256(lo, hi, 0x20);
				if (j + 4 < m) v[j / 8 * n + (n + i) / 2] = _mm256_permute2x128_si256(lo, hi, 0x31);
			}
	} else if constexpr (left) {
		for (int i = 0; i < n; i += 4)
			for (int j = 0; j < m; j += 8) {
				X a0 = get(i, j), a1 = get(i + 1, j), a2 = get(i + 2, j), a3 = get(i + 3, j);
				X x0 = _mm256_unpacklo_epi64(a0, a1), x1 = _mm256_unpackhi_epi64(a0, a1);
				X y0 = _mm256_unpacklo_epi64(a2, a3), y1 = _mm256_unpackhi_epi64(a2, a3);
				*v++ = _mm256_permute2x128_si256(x0, y0, 0x20);
				if (j + 2 < m) *v++ = _mm256_permute2x128_si256(x1, y1, 0x20);
				if (j + 4 < m) *v++ = _mm256_permute2x128_si256(x0, y0, 0x31);
				if (j + 6 < m) *v++ = _mm256_permute2x128_si256(x1, y1, 0x31);
			}
	} else {
		for (int j = 0; j < m; j += 8)
			for (int i = 0; i < n; i += 2) {
				X x = get(i, j), y = get(i + 1, j);
				*v++ = _mm256_unpacklo_epi32(y, x);
				*v++ = _mm256_unpackhi_epi32(y, x);
			}
	}
}

template <class T>
class Product {
	static_assert(std::is_same_v<T, mint> || std::is_same_v<T, unsigned>);
	static_assert(sizeof(T) == 4 && std::is_trivially_copyable_v<T>);
	int h, inner, w, depth, d, n, k, m;
	bool transpose;
	size_t l, r, c;
	fps_detail::FpsWords memory;
	X *x = nullptr, *y = nullptr, *z;
	static int pad(int a, int unit) { return (a + unit - 1) / unit * unit; }
	bool square() const { return n == k && k == m; }

	X *input(bool left) {
		if (!x) {
			x = reinterpret_cast<X *>(memory.get());
			y = x + l / 8;
			if (!left && square()) std::swap(x, y);
		}
		return left ? x : y;
	}

public:
	Product(int rows, int width, int cols) : h(rows), inner(width), w(cols) {
		assert(fits(h, inner, w));
		depth = int(std::bit_width(unsigned(std::max({h, inner, w}) - 1) / 96));
		d = 1 << depth;
		n = pad(h, 4 * d), k = pad(inner, 2 * d), m = pad(w, 8 * d);
		const int tn = pad(w, 4 * d);
		transpose = !square() && n % (8 * d) == 0 && tn < m;
		if (transpose) m = std::exchange(n, tn);
		if (square() && k == 96 * d) ++depth, d *= 2;
		l = size_t(n) * k, r = size_t(k) * m, c = size_t(n) * m;
		size_t tail = c / 2;
		if (!square()) {
			tail = c + (l + r + c) / 12 + (c > l && c > r ? c / 4 : 0);
			if constexpr (std::is_same_v<T, unsigned>) tail = std::max({tail, l, r});
		}
		memory = fps_detail::allocate_fps_words(l + r + tail);
		z = reinterpret_cast<X *>(memory.get() + l + r);
	}
	std::span<unsigned> buffer(bool first) requires std::is_same_v<T, unsigned> {
		const size_t used = size_t(inner) * (first ? h : w);
		const auto offset = square() ? l + r + c / 2 - used : l + r;
		return {memory.get() + offset, used};
	}
	void left(const T *a) {
		if (transpose) pack<true, true>(input(false), m, k, depth, 0, 0, a, h, inner);
		else pack<true>(input(true), n, k, depth, 0, 0, a, h, inner);
	}
	void right(const T *b) {
		if (transpose) pack<false, true>(input(true), k, n, depth, 0, 0, b, inner, w);
		else pack<false>(input(false), k, m, depth, 0, 0, b, inner, w);
	}
	template <class Emit>
	void multiply(Emit emit) {
		assert(x && y);
		if (square()) compact_product(x, y, z, n, depth);
		else run<true>(x, y, z, n, k, m, depth, z + c / 8);
		std::vector<const unsigned *> tiles(size_t(d) * d);
		const int nr = n / d, nc = m / d;
		auto map = [&](auto &&self, const X *src, int side, int i, int j) -> void {
			if (side == 1) {
				tiles[size_t(i) * d + j] = reinterpret_cast<const unsigned *>(src);
				return;
			}
			for (int q = 0; q < 4; ++q)
				self(self, src + size_t(q) * nr * nc * side * side / 32, side / 2, i + q / 2 * (side / 2), j + q % 2 * (side / 2));
		};
		if (square()) {
			map(map, z + c / 32, d / 2, 0, 0);
			map(map, x + c / 16, d / 2, 0, d / 2);
			map(map, z, d / 2, d / 2, 0);
			map(map, y, d / 2, d / 2, d / 2);
		} else map(map, z, d, 0, 0);
		unsigned *row = reinterpret_cast<unsigned *>(x);
		if (transpose) {
			for (int i = 0; i < h; i += 8) {
				for (int j = 0; j < d; ++j) {
					const auto *from = tiles[size_t(j) * d + i / nc] + i % nc * 4;
					for (int r = 0; r < nr; r += 4) {
						X a[4];
						for (int k = 0; k < 4; ++k) {
							std::memcpy(a + k, from + r * nc + k * 8, 32);
							if constexpr (std::is_same_v<T, unsigned>) a[k] = _mm256_min_epu32(a[k], sub(a[k], splat(P)));
						}
						X lo = _mm256_unpacklo_epi32(a[0], a[1]), hi = _mm256_unpackhi_epi32(a[0], a[1]);
						X x = _mm256_unpacklo_epi32(a[2], a[3]), y = _mm256_unpackhi_epi32(a[2], a[3]);
						X b[4] = {
							_mm256_unpacklo_epi64(lo, x), _mm256_unpackhi_epi64(lo, x),
							_mm256_unpacklo_epi64(hi, y), _mm256_unpackhi_epi64(hi, y)
						};
						for (int k = 0; k < 4; ++k) {
							unsigned *p = row + size_t(k) * n + j * nr + r;
							std::memcpy(p, b + k, 16);
							std::memcpy(p + 4 * size_t(n), reinterpret_cast<const char *>(b + k) + 16, 16);
						}
					}
				}
				for (int k = 0; k < 8 && k + i < h; ++k) emit(i + k, std::span<const unsigned>(row + size_t(k) * n, w));
			}
			return;
		}
		for (int i = 0; i < h; ++i) {
			for (int j = 0; j < d; ++j) {
				const auto *from = tiles[size_t(i / nr) * d + j];
				for (int q = 0; q < nc; q += 8) {
					X x;
					std::memcpy(&x, from + ((i % nr) / 4) * nc * 4 + q * 4 + (i % 4) * 8, 32);
					if constexpr (std::is_same_v<T, unsigned>) x = _mm256_min_epu32(x, sub(x, splat(P)));
					std::memcpy(row + j * nc + q, &x, 32);
				}
			}
			emit(i, std::span<const unsigned>(row, w));
		}
	}
};
#pragma GCC pop_options
#endif
}


#line 8 "math/matrix_product.hpp"

[[nodiscard]] inline Matrix<mint> matrix_product(const Matrix<mint> &a, const Matrix<mint> &b) {
	assert(a.cols() == b.rows());
#if CP_GCC_LINUX64
	const int n = a.rows(), k = a.cols(), m = b.cols();
	if (matrix_detail::winograd::fits(n, k, m) &&
		(!matrix_detail::avx512_product() || (std::min({n, k, m}) >= 192 && std::max({n, k, m}) >= 384))) {
		matrix_detail::winograd::Product<mint> plan(n, k, m);
		plan.left(a.data());
		plan.right(b.data());
		Matrix<mint> c(n, m);
		plan.multiply([&](int i, std::span<const unsigned> row) {
			std::memcpy(static_cast<void *>(c.data() + std::size_t(i) * m), row.data(), row.size_bytes());
		});
		return c;
	}
#endif
	return a * b;
}


#line 5 "test/matrix_product.test.cpp"

#line 7 "test/matrix_product.test.cpp"

int main() {
#if CP_GCC_LINUX64
	std::optional<fast_io_detail::ResidueInput> input(std::in_place, stdin, 1u << 23);
	auto &in = *input;
#else
	FastInput in;
#endif
	FastOutput out;
	int n = 0, k = 0, m = 0;
	in.read(n); in.read(k); in.read(m);
#if CP_GCC_LINUX64
	if (matrix_detail::winograd::fits(n, k, m)) {
		matrix_detail::winograd::Product<unsigned> plan(n, k, m);
		auto read_blocks = [&](std::span<unsigned> values) {
			const auto block = std::max<std::size_t>(1u << 17, (values.size() + 3) / 4);
			while (values.size() > block) {
				read_unsigned(in, values.first(block));
				in.discard_read_pages();
				values = values.subspan(block);
			}
			read_unsigned(in, values);
		};
		auto a = plan.buffer(true);
		read_blocks(a);
		in.discard_read_pages();
		plan.left(a.data());
		auto b = plan.buffer(false);
		read_blocks(b);
		input.reset();
		plan.right(b.data());
		plan.multiply([&](int, std::span<const unsigned> row) { fast_io_detail::write_residues(out, row); });
		return 0;
	}
#endif
	auto read = [&](int h, int w) {
		Matrix<mint> a(h, w);
		std::vector<unsigned> values(std::size_t(h) * w);
		read_unsigned(in, values);
		for (std::size_t i = 0; i < values.size(); ++i) a.data()[i] = mint::raw(values[i]);
		return a;
	};
	auto a = read(n, k), b = read(k, m);
	auto c = matrix_product(a, b);
	for (int i = 0; i < n; ++i) fps_detail::write_coefficients(out, c.data() + std::size_t(i) * m, m);
}
