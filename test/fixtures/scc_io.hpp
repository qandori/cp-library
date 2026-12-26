#ifndef TEST_SCC_IO_HPP
#define TEST_SCC_IO_HPP
#include "graph/scc.hpp"
#if CP_GCC_LINUX64
#include <cerrno>
#include <charconv>
#include <cstdlib>
#include <sys/stat.h>
#include <unistd.h>
namespace scc_io {
using namespace scc_detail::packed;
#pragma GCC push_options
_Pragma("GCC target(\"avx2,bmi,bmi2,popcnt,lzcnt\")")
#pragma GCC optimize("O3")
struct alignas(32) Control {
	U perm[8];
	B order[32];
};
constexpr auto idx = [](U w) { return w * 1579289701u >> 23; };
inline constexpr auto table = [] {
	struct {
		Control c[512];
		U key[512];
	} t{};
	for (int i = 0; i < 256; i++) {
		int m = 0, z = i, total = 0;
		Control v{};
		for (int j = 0; j < 4; j++) v.perm[j] = j;
		for (auto &x : v.order) x = 128;
		int off = 0;
		for (int j = 0; j < 4; j++, z /= 4) {
			int len = 6 - z % 4;
			if (j == 2) {
				off = total / 4 * 4;
				for (int k = 0; k < 4; k++) v.perm[k + 4] = off / 4 + k;
			}
			for (int k = 0; k < len; k++) v.order[j * 8 + 8 - len + k] = total + k - off;
			total += len;
			m |= 1u << total;
			total++;
		}
		if (t.key[idx(m)] && (i & (i >> 1) & 85)) continue;
		t.key[idx(m)] = m;
		t.c[idx(m)] = v;
	}
	return t;
}();
[[gnu::noinline]] inline U read(const char *&s, const char *end) {
	U val = 0;
	auto r = std::from_chars(s, end, val);
	s = r.ptr + (r.ptr != end);
	return val;
}
template <bool exact> inline __m256i parse2(const char *&p, U &bad) {
	auto x = _mm256_sub_epi8(_mm256_loadu_si256((const __m256i *)p), _mm256_set1_epi8('0'));
	U m = _mm256_movemask_epi8(x);
	U v = exact ? m & _blsmsk_u32(_pdep_u32(8, m)) : m & ((1u << 28) - 1);
	U k = idx(v);
	bad |= table.key[k] ^ v;
	p += 32 - std::countl_zero(v);
	auto y = _mm256_permutevar8x32_epi32(x, _mm256_load_si256((const __m256i *)table.c[k].perm));
	auto dig = _mm256_shuffle_epi8(y, _mm256_load_si256((const __m256i *)table.c[k].order));
	return _mm256_madd_epi16(_mm256_maddubs_epi16(dig, _mm256_set1_epi16(0x010a)), _mm256_set1_epi32(0x10064));
}
[[gnu::noinline]] inline void slow(const char *&p, const char *&q, U *dst) {
	for (int k = 0; k < 4; k++) dst[k] = read(p, p + 8);
	for (int k = 4; k < 8; k++) dst[k] = read(q, q + 8);
}
template <bool exact = false> inline void block(const char *&p, const char *&q, U *dst) {
	const char *s = p, *t = q;
	U bad = 0;
	auto a = parse2<exact>(s, bad), b = parse2<exact>(t, bad);
	auto v = _mm256_madd_epi16(_mm256_packus_epi32(a, b), _mm256_set1_epi32(0x12710));
	if (bad) [[unlikely]] {
		slow(p, q, dst);
		return;
	}
	p = s;
	q = t;
	_mm256_store_si256((__m256i *)dst, v);
}
inline const char *split(const char *p, const char *end) {
	auto mid = p + (end - p) / 2;
	return static_cast<const char *>(std::memchr(mid, '\n', end - mid)) + 1;
}
template <class G>
[[gnu::noinline]] inline void parse(G &g, const char *s, const char *end) {
	auto middle = split(s, end);
	auto p = s, q = middle;
	constexpr int count = 40;
	alignas(64) U buf[2 * count];
	auto ready = [&] { return middle - p >= 8 * count + 32 && end - q >= 8 * count + 32; };
	if (ready()) {
		for (int j = 0; j < 2 * count; j += 8) block(p, q, buf + j);
		auto *__restrict a = g.record;
		auto *__restrict d = g.degree;
		auto *__restrict ext = g.extra;
		U used = g.spill;
		while (ready()) {
#pragma GCC unroll 1
			for (int j = 0; j < 2 * count; j += 16) {
				__builtin_prefetch(p + 128);
				__builtin_prefetch(q + 128);
#pragma GCC unroll 2
				for (int i = j; i < j + 16; i += 8) {
					alignas(32) U next[8];
					block(p, q, next);
#pragma GCC unroll 4
					for (int h = 0; h < 8; h += 2) G::append(a, d, ext, used, buf[i + h], buf[i + h + 1]);
					for (int h = 0; h < 8; h += 2) __builtin_prefetch(a + next[h], 1);
					std::memcpy(buf + i, next, sizeof next);
				}
			}
		}
		for (int i = 0; i < 2 * count; i += 2) G::append(a, d, ext, used, buf[i], buf[i + 1]);
		g.spill = used;
	}
	while (p < middle) {
		U u = read(p, middle), v = read(p, middle);
		g.add_edge(u, v);
	}
	while (q < end) {
		U u = read(q, end), v = read(q, end);
		g.add_edge(u, v);
	}
}

template <class G>
inline Blocks solve(const char *p, const char *end, G &g) {
	if (!g.dense()) {
		parse(g, p, end);
		return g.finish();
	}
	U *list = g.dense_edges();
	U len = 0;
	const char *split = scc_io::split(p, end);
	auto q = split;
	while (split - p >= 32 && end - q >= 32) {
		block<true>(p, q, list + len);
		len += 8;
	}
	while (p < split) {
		list[len++] = read(p, split);
		list[len++] = read(p, split);
	}
	while (q < end) {
		list[len++] = read(q, end);
		list[len++] = read(q, end);
	}
	assert(len == 2 * g.m);
	return g.contract(list);
}
struct Out {
	char buf[256 * 1024 + 64];
	U cnt = 0;
	void flush() {
		U cur = 0;
		while (cur < cnt) {
			auto w = write(1, buf + cur, cnt - cur);
			if (w < 0 && errno == EINTR) continue;
			if (w <= 0) std::exit(1);
			cur += w;
		}
		cnt = 0;
	}
	void num(U x, char sep) {
		if (cnt >= 256 * 1024) flush();
		cnt = std::to_chars(buf + cnt, buf + cnt + 16, x).ptr - buf;
		buf[cnt++] = sep;
	}
	template <bool single> void values(const U *data, U n) {
		constexpr int width = single ? 9 : 8;
		while (n >= 8) {
			if (cnt + 4096 >= 256 * 1024) flush();
			U k = std::min(n, (256 * 1024 - cnt) / width) & ~7u;
			for (U i = 0; i < k; i += 8) {
				auto x = _mm256_loadu_si256((const __m256i *)(data + i));
				auto hi = _mm256_srli_epi16(_mm256_mulhi_epu16(_mm256_srli_epi32(x, 4), _mm256_set1_epi16(26844)), 8);
				auto w = _mm256_add_epi32(_mm256_slli_epi32(x, 16),
				                          _mm256_mullo_epi32(hi, _mm256_set1_epi32(1 - 10000 * 65536)));
				auto a = _mm256_srli_epi16(_mm256_mulhi_epu16(w, _mm256_set1_epi16(5243)), 3);
				auto b = _mm256_sub_epi16(w, _mm256_mullo_epi16(a, _mm256_set1_epi16(100)));
				auto put = [&](__m256i v, int id) {
					auto p = _mm256_mulhi_epu16(v, _mm256_set1_epi16(6554));
					auto z =
					    _mm256_sub_epi16(_mm256_slli_epi16(v, 8), _mm256_mullo_epi16(p, _mm256_set1_epi16(2559)));
					auto zero = _mm256_xor_si256(z, _mm256_add_epi64(z, _mm256_set1_epi64x(-1)));
					auto text =
					    _mm256_blendv_epi8(_mm256_or_si256(z, _mm256_set1_epi8(48)), _mm256_set1_epi8(32), zero);
					text = _mm256_or_si256(text, _mm256_set1_epi64x((0x10ull << 56) | (single ? 17 : 0)));
					char *dst = buf + width * (i + id) + cnt;
					auto one = [](char *dst, L q) {
						std::memcpy(dst, &q, 8);
						if constexpr (single) dst[8] = '\n';
					};
					if constexpr (single) {
						one(dst, _mm256_extract_epi64(text, 0));
						one(dst + width, _mm256_extract_epi64(text, 1));
						one(dst + 4 * width, _mm256_extract_epi64(text, 2));
						one(dst + 5 * width, _mm256_extract_epi64(text, 3));
					} else {
						_mm_storeu_si128((__m128i *)dst, _mm256_castsi256_si128(text));
						_mm_storeu_si128((__m128i *)(dst + 4 * width), _mm256_extracti128_si256(text, 1));
					}
				};
				put(_mm256_unpacklo_epi16(a, b), 0);
				put(_mm256_unpackhi_epi16(a, b), 2);
			}
			cnt += width * k;
			n -= k;
			data += k;
		}
		if constexpr (!single) {
			if (cnt >= 256 * 1024) flush();
			if (n) buf[cnt++] = ' ';
			if (!n) {
				buf[cnt++] = '\n';
				return;
			}
		}
		while (n) {
			if constexpr (single) num(1, ' ');
			num(*data++, single || n == 1 ? '\n' : ' ');
			n--;
		}
	}
	void print(const Blocks &v, U n) {
		if (v.single) {
			for (U i = 0; i < n; i++) v.prefix[i] = i;
			num(1, '\n');
			num(n, ' ');
			values<false>(v.prefix, n);
			flush();
			return;
		}
		num(v.size(), '\n');
		values<true>(v.prefix, v.before);
		for (U i = 1; i < v.offset.size(); i++) {
			U j = v.offset[i - 1], k = v.offset[i];
			num(k - j, ' ');
			values<false>(v.middle.data() + j, k - j);
		}
		values<true>(v.suffix, v.after);
		flush();
	}
};
inline bool run(const char *p, const char *end) {
	U n = read(p, end), m = read(p, end);
	if (!supported(n, m) || p >= end) return false;
	auto process = [&](auto &graph) {
		auto groups = solve(p, end, graph);
		Out out;
		out.print(groups, n);
	};
	if (8 * m <= 3 * n) {
		PackedGraph<true> graph(n, m);
		process(graph);
	} else {
		Graph graph(n, m);
		process(graph);
	}
	return true;
}
#pragma GCC pop_options
inline bool run() {
	if (!supported(1, 1) || !__builtin_cpu_supports("bmi") || !__builtin_cpu_supports("bmi2") ||
	    !__builtin_cpu_supports("lzcnt"))
		return false;
	struct stat st;
	if (fstat(STDIN_FILENO, &st) || !S_ISREG(st.st_mode) || st.st_size <= 0) return false;
	void *p = mmap(nullptr, st.st_size, PROT_READ, MAP_PRIVATE | MAP_POPULATE, STDIN_FILENO, 0);
	if (p == MAP_FAILED) return false;
	auto s = static_cast<const char *>(p);
	bool ok = s[st.st_size - 1] == '\n' && run(s, s + st.st_size);
	munmap(p, st.st_size);
	return ok;
}
}
#endif
#endif
