#ifndef FAST_IO_QUERIES_HPP
#define FAST_IO_QUERIES_HPP

#include "fast_io_residue_input.hpp"

template<unsigned Min, unsigned Max, class Arity, class Emit>
void read_unsigned_queries(FastInput &in, std::size_t count, Arity arity, Emit emit) {
	static_assert(Min > 0 && Min <= Max);
	if (count > std::numeric_limits<std::size_t>::max() / Min) throw std::length_error("input size");
	std::uint32_t pending[Max]{};
	unsigned used = 0;
	while (count >= 256 && count * Min > used) {
		read_unsigned_blocks(in, Min * count - used, [&](const std::uint32_t *p, std::size_t n) {
			if (used) {
				unsigned fields = arity(pending[0]);
				while (n && used < fields) {
					pending[used++] = *p++;
					--n;
				}
				if (used < fields) return;
				emit(pending);
				used = 0;
				--count;
			}
			while (n >= Max) {
				unsigned fields = arity(*p);
				emit(p);
				p += fields;
				n -= fields;
				--count;
			}
			while (n && n >= arity(*p)) {
				unsigned fields = arity(*p);
				emit(p);
				p += fields;
				n -= fields;
				--count;
			}
			while (n) { pending[used++] = *p++; --n; }
		});
	}
	while (count--) {
		if (!used) in.read(pending[used++]);
		unsigned fields = arity(pending[0]);
		while (used < fields) in.read(pending[used++]);
		emit(pending);
		used = 0;
	}
}

#if CP_GCC_LINUX64 && defined(__AVX2__)
namespace fast_io_detail {
struct QueryParser {
	struct alignas(32) Row { unsigned char index[32]; };
	static inline constexpr auto rows = [] {
		std::array<Row, 22 * 16> table{};
		for (int n = 1; n <= 21; ++n) for (int m = 1; m <= 11; ++m) {
			auto &row = table[16 * n + m].index;
			for (auto &x : row) x = 128;
			for (int j = 2; j < m; ++j) row[16 - m + j] = j;
			int offset = m == 3 ? 4 : 5;
			for (int j = m + 1; j < n; ++j) row[32 - n + j] = j - offset;
		}
		return table;
	}();
	template<class Arity, class Emit>
	static void read(ResidueInput &in, std::size_t count, Arity arity, Emit emit) {
		if (in.fallback) return read_unsigned_queries<1, 3>(*in.fallback, count, arity, emit);
		unsigned record[3]{};
		const char *p = in.p;
		while (p != in.end && static_cast<unsigned char>(*p) <= ' ') ++p;
		auto raw = in.end - p >= 32 ? _mm256_loadu_si256(reinterpret_cast<const __m256i *>(p)) : _mm256_setzero_si256();
		bool filled = false;
		std::array<unsigned, 3> last{};
		while (count && in.end - p >= 64) {
			unsigned lines = _mm256_movemask_epi8(_mm256_cmpeq_epi8(raw, _mm256_set1_epi8('\n')));
			unsigned spaces = _mm256_movemask_epi8(_mm256_cmpeq_epi8(raw, _mm256_set1_epi8(' ')));
			unsigned n = std::countr_zero(lines), m = std::countr_zero(lines | (spaces & ~3u));
			if (n > 21 || m > 11) [[unlikely]] break;
			record[0] = p[0] - '0';
			auto second = _mm_loadu_si128(reinterpret_cast<const __m128i *>(p + 5));
			if (m == 3) [[unlikely]] second = _mm_loadu_si128(reinterpret_cast<const __m128i *>(p + 4));
			auto row = _mm256_load_si256(reinterpret_cast<const __m256i *>(rows[n * 16 + m].index));
			auto bytes = _mm256_inserti128_si256(raw, second, 1);
			auto digits = _mm256_shuffle_epi8(_mm256_sub_epi8(bytes, _mm256_set1_epi8('0')), row);
			auto groups = _mm256_madd_epi16(_mm256_maddubs_epi16(digits, _mm256_set1_epi16(0x010a)), _mm256_set1_epi32(0x00010064));
			auto packed = _mm_packus_epi32(_mm256_castsi256_si128(groups), _mm256_extracti128_si256(groups, 1));
			auto halves = _mm_madd_epi16(packed, _mm_set1_epi32(0x00012710));
			auto pair = _mm_add_epi32(_mm_mullo_epi32(halves, _mm_set1_epi32(100000000)), _mm_srli_epi64(halves, 32));
			_mm_storel_epi64(reinterpret_cast<__m128i *>(record + 1), _mm_shuffle_epi32(pair, 0x88));
			p += n + 1;
			raw = _mm256_loadu_si256(reinterpret_cast<const __m256i *>(p));
			if (filled) emit(last.data());
			last = {record[0], record[1], record[2]};
			filled = true;
			--count;
		}
		if (filled) emit(last.data());
		in.p = p;
		while (count--) {
			in.read(record[0]);
			unsigned fields = arity(record[0]);
			for (unsigned i = 1; i < fields; ++i) in.read(record[i]);
			emit(record);
		}
	}
};

template<class Arity, class Emit>
void read_short_queries(ResidueInput &in, std::size_t count, Arity arity, Emit emit) {
	QueryParser::read(in, count, arity, emit);
}
}
#else
namespace fast_io_detail {
template<class Arity, class Emit>
void read_short_queries(ResidueInput &in, std::size_t count, Arity arity, Emit emit) {
	for (std::uint32_t record[3]{}; count; --count) {
		in.read(record[0]);
		unsigned fields = arity(record[0]);
		for (unsigned i = 1; i < fields; ++i) in.read(record[i]);
		emit(record);
	}
}
}
#endif
#endif
