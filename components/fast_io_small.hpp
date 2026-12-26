#ifndef CP_COMPONENTS_FAST_IO_SMALL_HPP
#define CP_COMPONENTS_FAST_IO_SMALL_HPP

#include "fast_io_residue_input.hpp"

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

#endif
