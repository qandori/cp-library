#ifndef TEST_SCC_IO_HPP
#define TEST_SCC_IO_HPP
#include "graph/scc.hpp"
#if CP_GCC_LINUX64
#include <cerrno>
#include <charconv>
#include <cstdlib>
#include <string>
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
	p += 32u - std::countl_zero(v);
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
	if (bad) [[unlikely]] {
		slow(p, q, dst);
		return;
	}
	auto v = _mm256_madd_epi16(_mm256_packus_epi32(a, b), _mm256_set1_epi32(0x12710));
	p = s;
	q = t;
	_mm256_store_si256((__m256i *)dst, v);
}
inline const char *split(const char *p, const char *end) {
	if (p == end) return p;
	auto mid = p + (end - p) / 2;
	return static_cast<const char *>(std::memchr(mid, '\n', end - mid)) + 1;
}
template <class G>
[[gnu::noinline]] inline void parse(G &g, const char *s, const char *end) {
	auto middle = split(s, end);
	auto left = split(s, middle), right = split(middle, end);
	auto p = s, q = left, r = middle, t = right;
	constexpr int count = 56;
	alignas(64) U buf[2 * count];
	auto ready = [&] {
		constexpr int need = 4 * count + 128;
		return left - p >= need && middle - q >= need && right - r >= need && end - t >= need;
	};
	if (ready()) {
		for (int j = 0; j < 2 * count; j += 16) {
			block(p, q, buf + j);
			block(r, t, buf + j + 8);
		}
		auto *__restrict a = g.record;
		auto *__restrict d = g.degree;
		auto *__restrict ext = g.extra;
		U used = g.spill;
		while (ready()) {
#pragma GCC unroll 1
			for (int j = 0; j < 2 * count; j += 16) {
				__builtin_prefetch(p + 128);
				__builtin_prefetch(q + 128);
				__builtin_prefetch(r + 128);
				__builtin_prefetch(t + 128);
				auto step = [&](const char *&x, const char *&y, U *slot) __attribute__((always_inline)) {
					alignas(32) U next[8];
					block(x, y, next);
#pragma GCC unroll 4
					for (int i = 0; i < 8; i += 2) G::append(a, d, ext, used, slot[i], slot[i + 1]);
					for (int i = 0; i < 8; i += 2) __builtin_prefetch(a + next[i], 1);
					std::memcpy(slot, next, sizeof next);
				};
				step(p, q, buf + j);
				step(r, t, buf + j + 8);
			}
		}
		for (int i = 0; i < 2 * count; i += 2) G::append(a, d, ext, used, buf[i], buf[i + 1]);
		g.spill = used;
	}
	auto rest = [&](const char *it, const char *last) {
		while (it < last) {
			U v = read(it, last), w = read(it, last);
			g.add_edge(v, w);
		}
	};
	rest(p, left);
	rest(q, middle);
	rest(r, right);
	rest(t, end);
}

template <class G>
inline Blocks solve(const char *p, const char *end, G &g) {
	if (!g.dense()) {
		parse(g, p, end);
		return g.finish();
	}
	U *list = g.dense_edges();
	U len = 0;
	auto mid = split(p, end);
	auto left = split(p, mid), right = split(mid, end);
	auto q = left, r = mid, t = right;
	while (left - p >= 32 && mid - q >= 32 && right - r >= 32 && end - t >= 32) {
		block<true>(p, q, list + len);
		block<true>(r, t, list + len + 8);
		len += 16;
	}
	auto drain = [&](const char *it, const char *last) {
		while (it < last) {
			list[len++] = read(it, last);
			list[len++] = read(it, last);
		}
	};
	drain(p, left);
	drain(q, mid);
	drain(r, right);
	drain(t, end);
	assert(len == 2 * g.m);
	return g.contract(list);
}
struct Out {
	static constexpr U capacity = 128 * 1024;
	alignas(64) char buf[capacity + 64];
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
		if (cnt >= capacity) flush();
		cnt = std::to_chars(buf + cnt, buf + cnt + 16, x).ptr - buf;
		buf[cnt++] = sep;
	}
	template <bool single> void values(const U *data, U n) {
		constexpr int width = single ? 9 : 8;
		while (n >= 8) {
			if (cnt + 4096 >= capacity) flush();
			U k = std::min(n, (capacity - cnt) / width) & ~7u;
			char *cursor = buf + cnt;
			for (U i = 0; i < k; i += 8, cursor += 8 * width) {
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
					auto zero = _mm256_add_epi64(z, _mm256_set1_epi64x(-1));
					auto spaces = _mm256_or_si256(z, _mm256_set1_epi8(32));
					auto text = _mm256_or_si256(spaces, _mm256_andnot_si256(zero, _mm256_set1_epi8(16)));
					if constexpr (single) {
						const auto order = _mm256_setr_epi8(2, 3, 4, 5, 6, 7, -1, 8, 9, 10, 11, 12, 13, 14, 15, -1,
						    2, 3, 4, 5, 6, 7, -1, 8, 9, 10, 11, 12, 13, 14, 15, -1);
						const auto pattern = _mm256_setr_epi8(0, 0, 0, 0, 0, 16, 10, 17, 0, 0, 0, 0, 0, 0, 16, 10,
						    0, 0, 0, 0, 0, 16, 10, 17, 0, 0, 0, 0, 0, 0, 16, 10);
						text = _mm256_or_si256(_mm256_shuffle_epi8(text, order), pattern);
					} else text = _mm256_or_si256(text, _mm256_set1_epi64x(0x10ull << 56));
					char *dst = cursor + width * id;
					if constexpr (single) {
						std::memcpy(dst, "1 ", 2);
						std::memcpy(dst + 4 * width, "1 ", 2);
						dst += 2;
					}
					_mm_storeu_si128((__m128i *)dst, _mm256_castsi256_si128(text));
					_mm_storeu_si128((__m128i *)(dst + 4 * width), _mm256_extracti128_si256(text, 1));
				};
				put(_mm256_unpacklo_epi16(a, b), 0);
				put(_mm256_unpackhi_epi16(a, b), 2);
			}
			cnt += width * k;
			n -= k;
			data += k;
		}
		if constexpr (!single) {
			if (cnt >= capacity) flush();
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
		for (U i = 1; i < v.offset.size();) {
			U j = v.offset[i - 1], k = v.offset[i++];
			if (k - j == 1) {
				while (i < v.offset.size() && v.offset[i] == k + 1) ++i, ++k;
				values<true>(v.middle.data() + j, k - j);
			} else {
				num(k - j, ' ');
				values<false>(v.middle.data() + j, k - j);
			}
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
inline bool separators(const char *p, const char *end, U &seps) {
	U bad = 0;
	while (end - p >= 32) {
		auto x = _mm256_loadu_si256((const __m256i *)p);
		U space = _mm256_movemask_epi8(_mm256_cmpgt_epi8(_mm256_set1_epi8('0'), x));
		U line = _mm256_movemask_epi8(_mm256_cmpeq_epi8(x, _mm256_set1_epi8('\n')));
		bad |= line ^ _pdep_u32(0xaaaaaaaau >> (seps & 1), space);
		seps += std::popcount(space);
		p += 32;
	}
	for (; p != end; ++p) {
		if (*p < '0') {
			bad |= (*p == '\n') ^ (seps & 1);
			++seps;
		}
	}
	return !bad;
}
inline std::size_t receive(char *p, std::size_t size) {
	for (;;) {
		auto n = ::read(STDIN_FILENO, p, size);
		if (n >= 0) return n;
		if (errno != EINTR) return 0;
	}
}
[[gnu::noinline]] inline bool read_stream(std::string &data) {
	char buf[4096];
	U seps = 0;
	std::size_t used = 0;
	bool valid = true;
	while (used < 16 && seps < 2 && valid) {
		auto size = receive(buf + used, 16 - used);
		if (!size) break;
		valid = separators(buf + used, buf + used + size, seps);
		used += size;
	}
	const char *p = buf, *end = p + used;
	U n = read(p, end), m = read(p, end);
	if (valid && supported(n, m)) {
		std::size_t limit = 14 * m + 16;
		Storage storage(limit + 64);
		auto *s = storage.take<char>(limit);
		std::memcpy(s, buf, used);
		U need = 2 * (m + 1);
		while (valid && used < limit && seps < need) {
			auto size = receive(s + used, limit - used);
			if (!size) break;
			valid = separators(s + used, s + used + size, seps);
			used += size;
		}
		if (valid && seps == need && s[used - 1] == '\n' && run(s, s + used)) return true;
		data.assign(s, used);
	} else data.assign(buf, used);
	while (auto size = receive(buf, sizeof buf)) data.append(buf, size);
	return false;
}
#pragma GCC pop_options
template <class F> inline bool pipe_input(F fallback) {
	std::string data;
	if (!read_stream(data)) fallback(data);
	return true;
}
template <class F> inline bool run(F fallback) {
	if (!supported(1, 1) || !__builtin_cpu_supports("bmi") || !__builtin_cpu_supports("bmi2") ||
	    !__builtin_cpu_supports("lzcnt"))
		return false;
	struct stat st;
	if (fstat(STDIN_FILENO, &st)) return false;
	if (!S_ISREG(st.st_mode)) return S_ISFIFO(st.st_mode) && pipe_input(fallback);
	if (st.st_size <= 0) return false;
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
