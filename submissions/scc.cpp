#line 1 "test/scc.test.cpp"
#define PROBLEM "https://judge.yosupo.jp/problem/scc"
#line 1 "graph/scc.hpp"



#line 1 "components/scc_packed.hpp"


#line 1 "components/scc_core.hpp"



#include <algorithm>
#line 1 "components/assert.hpp"



#include <cassert>
#ifndef assert
// oj-bundle may omit a repeated <cassert>.
#include <assert.h>
#endif


#line 6 "components/scc_core.hpp"
#include <cstddef>
#include <limits>
#include <span>
#include <utility>
#include <vector>

namespace scc_detail {
template<bool RejectPairs>
inline std::pair<int, std::vector<int>> functional_ids(int n, std::span<const std::pair<int, int>> edges,
	std::vector<int> &answer, std::vector<int> &next, std::vector<int> &degree) {
	std::fill(next.begin(), next.end(), -1);
	for (auto [from, to] : edges) next[from] = to;
	std::vector<int> work;
	work.reserve(n);
	for (int v = 0; v < n; ++v) if (!degree[v]) work.push_back(v);
	for (std::size_t head = 0; head < work.size(); ++head) {
		int v = work[head], to = next[v];
		answer[v] = static_cast<int>(head);
		if (to != -1 && --degree[to] == 0) work.push_back(to);
	}
	int count = static_cast<int>(work.size());
	for (int v = 0; v < n; ++v) if (degree[v]) {
		int u = v;
		do {
			answer[u] = count;
			if constexpr (RejectPairs) if (answer[u ^ 1] == count) return {-1, {}};
			degree[u] = 0;
			u = next[u];
		} while (u != v);
		++count;
	}
	return {count, std::move(answer)};
}
template<bool RejectPairs = false>
inline std::pair<int, std::vector<int>> ids(int n, std::span<const std::pair<int, int>> edges) {
	assert((!RejectPairs || n % 2 == 0) && n >= 0 && edges.size() <= std::size_t(std::numeric_limits<int>::max()));
	std::vector<int> answer(n, -1);
	unsigned monotone = 3;
	for (auto [from, to] : edges) {
		assert(0 <= from && from < n && 0 <= to && to < n);
		monotone &= (from <= to ? 1U : 0U) | (from >= to ? 2U : 0U);
		if (!monotone) break;
	}
	if (monotone) {
		for (int v = 0; v < n; ++v) answer[v] = monotone & 1 ? v : n - 1 - v;
		return {n, std::move(answer)};
	}
	std::vector<int> offset(std::size_t(n) + 1), degree(n);
	for (auto [from, to] : edges) {
		assert(0 <= from && from < n && 0 <= to && to < n);
		++offset[from + 1];
		++degree[to];
	}
	bool functional = true;
	for (int v = 0; v < n; ++v) {
		functional &= offset[v + 1] <= 1;
		offset[v + 1] += offset[v];
	}
	if (functional) return functional_ids<RejectPairs>(n, edges, answer, offset, degree);
	std::vector<int> adjacency(edges.size()), work(offset.begin(), offset.end() - 1);
	for (auto [from, to] : edges) adjacency[work[from]++] = to;
	int tail = 0;
	for (int v = 0; v < n; ++v) { work[tail] = v; tail += degree[v] == 0; }
	for (int head = 0; head < tail; ++head) {
		int v = work[head];
		answer[v] = static_cast<int>(head);
		for (int j = offset[v]; j < offset[v + 1]; ++j) {
			int to = adjacency[j];
			work[tail] = to;
			tail += --degree[to] == 0;
		}
	}
	work.resize(tail);
	int peeled = tail;
	if (peeled == n) return {n, std::move(answer)};
	for (int v : work) answer[v] = -answer[v] - 1;
	for (int &x : degree) x = x ? -1 : n;
	work.clear();
	struct Frame { int vertex, next, low; };
	std::vector<Frame> stack;
	stack.reserve(n - peeled);
	int clock = 0, count = 0;
	auto enter = [&](int v) {
		degree[v] = clock++;
		work.push_back(v);
		stack.push_back({v, offset[v], degree[v]});
	};
	for (int root = 0; root < n; ++root) if (degree[root] == -1) {
		enter(root);
		while (!stack.empty()) {
			auto &frame = stack.back();
			int v = frame.vertex;
			int next = frame.next, low = frame.low, end = offset[v + 1];
			for (; next < end; ++next) {
				int to = adjacency[next];
				if (degree[to] == -1) break;
				low = std::min(low, degree[to]);
			}
			frame.low = low;
			if (next < end) {
				frame.next = next + 1;
				enter(adjacency[next]);
			} else {
				stack.pop_back();
				if (low == degree[v]) {
					int u;
					do {
						u = work.back();
						work.pop_back();
						degree[u] = n;
						answer[u] = count;
						if constexpr (RejectPairs) if (answer[u ^ 1] == count) return {-1, {}};
					} while (u != v);
					++count;
				}
				if (!stack.empty()) stack.back().low = std::min(stack.back().low, low);
			}
		}
	}
	for (int &x : answer) x = x < 0 ? -x - 1 : peeled + count - 1 - x;
	return {peeled + count, std::move(answer)};
}
}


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


#line 5 "components/scc_packed.hpp"
#if CP_GCC_LINUX64
#include <array>
#include <bit>
#include <cstdint>
#include <cstring>
#include <immintrin.h>
#include <new>
#include <type_traits>
#include <sys/mman.h>
namespace scc_detail::packed {
using U = unsigned;
using L = std::uint64_t;
using B = unsigned char;
constexpr U base = 1U << 19, flag = base * 2, mask = base - 1;
inline bool supported(std::size_t n, std::size_t m) {
	return n > 0 && n <= base && m > 0 && m <= 4 * base && __builtin_cpu_supports("avx2") &&
	       __builtin_cpu_supports("popcnt");
}
inline bool suitable(std::size_t n, std::span<const std::pair<int, int>> edges) {
	if (n < (1 << 14) || edges.size() < n / 16 || !supported(n, edges.size())) return false;
	if (edges.size() > n + n / 2 && edges.size() < 4 * n) return false;
	unsigned directions = 0;
	unsigned different = 0;
	for (unsigned i = 0; i < 64; ++i) {
		auto [u, v] = edges[(edges.size() - 1) * i / 63];
		directions |= (u < v) | ((u > v) << 1);
		different += v != edges.front().second;
		if (directions == 3 && different >= 4) return true;
	}
	return false;
}
struct Storage {
	static constexpr std::size_t page = 1U << 21;
	std::size_t bytes;
	void *region = MAP_FAILED;
	std::byte *begin, *next;
	explicit Storage(std::size_t required) : bytes(required) {
		if (bytes >= page) {
			bytes = (bytes + page - 1) / page * page;
			region = mmap(nullptr, bytes + page, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
		}
		if (region == MAP_FAILED) {
			begin = new (std::align_val_t(64)) std::byte[bytes];
			std::memset(begin, 0, bytes);
		} else {
			auto p = (reinterpret_cast<std::uintptr_t>(region) + page - 1) & ~(page - 1);
			begin = ::new (reinterpret_cast<void *>(p)) std::byte[bytes];
#ifdef MADV_HUGEPAGE
			madvise(begin, bytes, MADV_HUGEPAGE);
#endif
		}
		next = begin;
	}
	Storage(const Storage &) = delete;
	Storage &operator=(const Storage &) = delete;
	~Storage() {
		if (region == MAP_FAILED) ::operator delete[](begin, std::align_val_t(64));
		else munmap(region, bytes + page);
	}
	template <class T> T *take(std::size_t n) {
		auto *p = next;
		next += (sizeof(T) * n + 63) & ~std::size_t(63);
		assert(next - begin <= std::ptrdiff_t(bytes));
		return ::new (p) T[n];
	}
};
struct Blocks {
	U *prefix = nullptr, *suffix = nullptr;
	U before = 0, after = 0;
	std::vector<U> middle, offset;
	bool single = false, pairs = false;
	U rows = 0;
	U size() const { return single ? 1 : before + after + (offset.empty() ? 0 : U(offset.size() - 1)); }
	void assign(U r, const std::vector<std::pair<int, int>> &edges) {
		auto [count, id] = scc_detail::ids(r, edges);
		offset.resize(count + 1);
		middle.resize(r);
		for (int v : id) offset[v]++;
		for (int i = 1; i <= count; i++) offset[i] += offset[i - 1];
		for (U i = r; i--;) middle[--offset[id[i]]] = i;
	}
	std::pair<int, std::vector<int>> ids(std::size_t n) const {
		std::vector<int> id(n);
		if (size() == 1) return {1, std::move(id)};
		U count = 0;
		for (U i = 0; i < before; i++) id[prefix[i]] = count++;
		if (pairs) {
			for (U i = 0; i < middle.size(); i += 2) id[middle[i]] = id[middle[i + 1]] = count++;
		} else {
			for (U i = 1; i < offset.size(); i++, count++) {
				for (U j = offset[i - 1]; j < offset[i]; j++) id[middle[j]] = count;
			}
		}
		for (U i = 0; i < after; i++) id[suffix[i]] = count++;
		return {count, std::move(id)};
	}
	template <class Parts> Parts decompose(U n) const {
		Parts result;
		auto [count, id] = ids(n);
		result.id = std::move(id);
		if (!prefix) {
			result.offset.assign(offset.begin(), offset.end());
			result.vertices.assign(middle.begin(), middle.end());
			return result;
		}
		result.offset.resize(count + 1);
		result.vertices.resize(n);
		result.offset[count] = n;
		if (count == 1) {
			for (U v = 0; v < n; ++v) result.vertices[v] = v;
			return result;
		}
		if (before) std::copy_n(prefix, before, result.vertices.begin());
		if (after) std::copy_n(suffix, after, result.vertices.end() - after);
		if (U(count) == n) {
			std::copy(middle.begin(), middle.end(), result.vertices.begin() + before);
			for (U i = 0; i < n; ++i) result.offset[i] = i;
			return result;
		}
		U k = count - before - after;
		for (U i = 0; i < before; ++i) result.offset[i] = i;
		for (U i = 0; i < after; ++i) result.offset[count - after + i] = n - after + i;
		if (pairs) {
			std::copy(middle.begin(), middle.end(), result.vertices.begin() + before);
			for (U i = 0; i < k; ++i) result.offset[before + i] = before + 2 * i;
			return result;
		}
		for (U i = 0; i < k; ++i) result.offset[before + i] = before + offset[i + 1];
		if (rows && rows * 2 < n) {
			for (U i = before + rows; i-- > before;) {
				U v = prefix[i], group = result.id[v];
				if (group < before + k) result.vertices[--result.offset[group]] = v;
			}
			return result;
		}
		for (U v = n; v--;) {
			U group = result.id[v];
			if (group - before < k) result.vertices[--result.offset[group]] = v;
		}
		return result;
	}
};
#pragma GCC push_options
_Pragma("GCC target(\"avx2,popcnt\")")
#pragma GCC optimize("O3")
inline void residual(Blocks &out, U r, U live, U *order, U *active, const U *label, const U *off, U *adj) {
	auto *saved = active + r;
	auto *path = out.suffix - live;
	for (U i = 0; i < r; i++) order[i] = order[i] ? ~0u : r;
	out.middle.resize(live);
	out.offset.reserve(live + 1);
	out.offset.push_back(0);
	U count = 0, depth = 0, pos = 0;
	auto enter = [&](U v) {
		order[v] = count;
		active[count++] = v;
	};
	for (U i = 0; i < r; i++) {
		if (order[i] != ~0u) continue;
		U v = i, j = off[v], low = count;
		enter(v);
		for (;;) {
			U end = off[v + 1];
			for (; j < end; ++j) {
				U w = adj[j];
				if (order[w] == ~0u) break;
				low = std::min(low, order[w]);
			}
			if (j < end) {
				saved[depth] = low;
				path[depth++] = j;
				std::swap(v, adj[j]);
				j = off[v];
				low = count;
				enter(v);
				continue;
			}
			if (low == order[v]) {
				do {
					U w = active[--count];
					order[w] = r;
					out.middle[pos++] = label[w];
				} while (count > low);
				out.offset.push_back(pos);
			}
			if (!depth) break;
			low = std::min(low, saved[--depth]);
			j = path[depth];
			v = adj[j++];
		}
	}
	assert(pos == live);
}
template <bool compact>
struct PackedGraph {
	using Record = std::conditional_t<compact, U, L>;
	U n, m;
	Storage storage;
	Record *record;
	B *degree;
	std::byte *extra;
	U spill = 0;
	PackedGraph(U n, U m)
	    : n(n), m(m), storage(std::size_t(n) * 32 + std::size_t(m) * 12 + 4096),
	      record(storage.take<Record>(n + 64)), degree(storage.take<B>(n + 64)), extra(storage.next) {}
	bool dense() const { return m >= 4 * n; }
	U *dense_edges() { return storage.take<U>(2 * m); }
	static L load_edge(const std::byte *extra, U index) {
		L x;
		std::memcpy(&x, extra + 8 * index, 8);
		return x;
	}
	static void append(Record *record, B *degree, std::byte *extra, U &spill, U u, U v) {
		if constexpr (compact) {
			degree[u] |= 128;
			++degree[v];
			U x = record[u];
			L rest = x | (L(v) << 32);
			std::memcpy(extra + 8 * (spill + 1), &rest, 8);
			spill += x != 0;
			record[u] = x ? base + spill : v + 1;
		} else {
			++degree[v];
			L x = record[u], y = (x << 20) | ((u ^ v) | base);
			if (x >> 40) [[unlikely]] {
				L rest = x >> 20;
				std::memcpy(extra + 8 * ++spill, &rest, 8);
				y = (y & ((L(1) << 40) - 1)) | (L(flag + spill) << 40);
			}
			record[u] = y;
		}
	}
	void add_edge(U u, U v) { append(record, degree, extra, spill, u, v); }
	template <class F> inline void each(U u, L x, F f) {
		auto *ext = extra;
		if constexpr (compact) {
			while (x > base) {
				L p = load_edge(ext, x - base);
				f(U(p >> 32));
				x = U(p);
			}
			f(U(x) - 1);
		} else {
			f((x & mask) ^ u);
			if (x & (L(flag - 1) << 20)) f((x >> 20 & mask) ^ u);
			auto h = x >> 40;
			while (h >= flag) {
				auto k = load_edge(ext, h - flag);
				f((k & mask) ^ u);
				h = k >> 20;
			}
			if (h) f((h & mask) ^ u);
		}
	}
	[[gnu::noinline]] U peel(U *q, U t) {
		if constexpr (compact) {
			auto *a = record;
			auto *d = degree;
			for (U i = 0; i < t; ++i) {
				if (i + 24 < t) __builtin_prefetch(a + q[i + 24]);
				U u = q[i];
				each(u, a[u], [&](U v) {
					q[t] = v;
					t += d[v]-- == 0;
				});
			}
			return t;
		} else {
			auto *__restrict a = record;
			auto *__restrict d = degree;
			auto *__restrict ext = extra;
			L tail = t;
			constexpr U ahead = 16;
			L more[512];
			auto visit = [&](U v) {
				q[tail] = v;
				asm("subb $1,%1\n\tadcq $0,%0" : "+r"(tail), "+m"(d[v])::"cc");
			};
			for (U j = 0; j < tail;) {
				if (tail - j < ahead) {
					U u = q[j++];
					each(u, a[u], visit);
					continue;
				}
				U end = std::min<L>(j + 512, tail);
				U cnt = 0;
				if (end + ahead > tail) std::fill(q + tail, q + end + ahead, 0u);
#pragma GCC unroll 4
				for (; j < end; j++) {
					__builtin_prefetch(a + q[j + ahead]);
					U u = q[j];
					L x = a[u];
					visit((x & mask) ^ u);
					visit(((x >> 20) & mask) ^ u);
					more[cnt] = (x & ~L(mask)) | u;
					cnt += (x >> 40) != 0;
				}
				for (U i = 0; i < cnt; i++) {
					U u = more[i] & mask;
					L h = more[i] >> 40;
					while (h >= flag) [[unlikely]] {
						auto k = load_edge(ext, h - flag);
						visit((k & mask) ^ u);
						h = k >> 20;
					}
					visit((h & mask) ^ u);
				}
			}
			return tail;
		}
	}
	static constexpr auto indices = [] {
		std::array<L, 256> v{};
		for (U i = 0; i < 256; i++)
			for (U j = i, k = 0; j; j &= j - 1, k += 8) v[i] |= L(std::countr_zero(j)) << k;
		return v;
	}();
	static inline U *emit(U *ptr, U code, U x) {
		for (int j = 0; j < 32; j += 8) {
			auto w = (code >> j) & 255;
			auto ids = _mm256_cvtepu8_epi32(_mm_cvtsi64_si128(indices[w]));
			_mm256_storeu_si256((__m256i *)ptr, _mm256_add_epi32(ids, _mm256_set1_epi32(x + j)));
			ptr += std::popcount(w);
		}
		return ptr;
	}
	[[gnu::noinline]] bool scan(Blocks &out, U *sinks) {
		auto *d = degree;
		__m256i total = _mm256_setzero_si256();
		U *que = out.prefix;
		U ns = 0;
		for (U j = 0; j < n; j += 32) {
			auto z = _mm256_load_si256((__m256i *)(d + j));
			auto t = _mm256_and_si256(z, _mm256_set1_epi8(127));
			if constexpr (!compact) {
				auto *a = record;
				auto empty = [&](int i) {
					return _mm256_cmpeq_epi64(_mm256_load_si256((__m256i *)(a + j + i)), _mm256_setzero_si256());
				};
				auto two = [&](int i) { return _mm256_packs_epi32(empty(i), empty(i + 4)); };
				auto four = [&](int i) { return _mm256_packs_epi32(two(i), two(i + 8)); };
				auto z1 = _mm256_packs_epi16(four(0), four(16));
				auto other = _mm256_permute2x128_si256(z1, z1, 1);
				auto x1 = _mm256_unpacklo_epi16(z1, other);
				auto x2 = _mm256_unpackhi_epi16(z1, other);
				auto is_empty = _mm256_permute2x128_si256(x1, x2, 0x20);
				z = _mm256_or_si256(z, _mm256_andnot_si256(is_empty, _mm256_set1_epi8(-128)));
			}
			total = _mm256_add_epi64(total, _mm256_sad_epu8(t, _mm256_setzero_si256()));
			U alive = _mm256_movemask_epi8(z);
			auto u = _mm256_add_epi8(z, _mm256_set1_epi8(127));
			_mm256_store_si256((__m256i *)(d + j), u);
			U src = alive & _mm256_movemask_epi8(_mm256_cmpeq_epi8(t, _mm256_setzero_si256()));
			U neg = ~alive;
			if (j + 32 > n) neg &= (1u << (n - j)) - 1;
			que = emit(que, src, j);
			*sinks++ = neg;
			ns += std::popcount(neg);
		}
		out.before = que - out.prefix;
		out.after = ns;
		return total[0] + total[1] + total[2] + total[3] == m;
	}

	[[gnu::noinline]] Blocks restore() {
		std::vector<std::pair<int, int>> edges;
		edges.reserve(m);
		for (U i = 0; i < n; i++)
			if (record[i]) each(i, record[i], [&](U v) { edges.emplace_back(i, v); });
		Blocks out;
		out.assign(n, edges);
		return out;
	}
	[[gnu::noinline]] void trim(Blocks &out) {
		auto r = n - out.after - out.before;
		U rows = 0;
		auto *a = record;
		auto *d = degree;
		U *label = out.prefix + out.before;
		for (U j = 0; j < n; j += 32) {
			auto z = _mm256_load_si256((__m256i *)(d + j));
			U u = ~U(_mm256_movemask_epi8(_mm256_add_epi8(z, _mm256_set1_epi8(1))));
			u &= ~U(_mm256_movemask_epi8(z));
			while (u) {
				U v = j + std::countr_zero(u);
				u &= u - 1;
				label[rows++] = v;
			}
		}
		assert(r == rows);
		out.rows = rows;
		auto rec = label + r + 12;
		U *deg = rec + 2 * r, *off = deg + r, *adj = off + r + 1;
		U total = 0;
		for (U i = r; i < r + 12; i++) label[i] = 0;
		for (U i = 0; i < r; i++) {
			__builtin_prefetch(a + label[i + 12], 1);
			U v = label[i];
			L x = a[v];
			std::memcpy(rec + 2 * i, &x, sizeof x);
			off[i] = total + 1;
			a[v] = total += d[v] + 1;
		}
		off[r] = total + 1;
		auto *list = rec;
		U len = 0;
		for (U i = 0; i < r; i++) {
			U u = label[i];
			L x;
			std::memcpy(&x, rec + 2 * i, sizeof x);
			U count = 0;
			auto push = [&](U v, bool real) {
				U pos = U(a[v]);
				bool use = pos && real;
				adj[real ? pos : 0] = i;
				count += use;
				a[v] = pos - use;
			};
			if constexpr (compact) {
				each(u, x, [&](U v) { push(v, true); });
			} else {
				push((x & mask) ^ u, true);
				push(((x >> 20) & mask) ^ u, ((x >> 20) & base) != 0);
				auto *ext = extra;
				auto h = x >> 40;
				while (h >= flag) {
					auto k = load_edge(ext, h - flag);
					push((k & mask) ^ u, true);
					h = k >> 20;
				}
				if (h) push((h & mask) ^ u, true);
			}
			deg[i] = count;
			list[len] = i;
			len += count == 0;
		}
		for (U i = 0; i < len; i++) {
			U v = list[i];
			for (U j = off[v]; j < off[v + 1]; j++) {
				U u = adj[j];
				list[len] = u;
				len += --deg[u] == 0;
			}
		}
		if constexpr (compact) out.suffix = a + n - out.after - len;
		else out.suffix = (::new (static_cast<void *>(a)) U[2 * n + 128]) + n - len;
		out.after += len;
		for (U i = 0; i < len; i++) out.suffix[len - 1 - i] = label[list[i]];
		if (len < r) residual(out, r, r - len, deg, list, label, off, adj);
	}
	[[gnu::noinline]] void split_cycles(Blocks &out) {
		out.middle.reserve(n);
		out.offset.push_back(0);
		for (U i = 0; i < n; i++)
			if (record[i]) {
				if (!(record[i] & mask)) {
					out.prefix[out.before++] = i;
					continue;
				}
				U v = i;
				do {
					out.middle.push_back(v);
					v ^= std::exchange(record[v], 0) & mask;
				} while (v != i);
				out.offset.push_back(out.middle.size());
			}
		out.pairs = out.middle.size() == 2 * (out.offset.size() - 1);
	}
	[[gnu::noinline]] bool single_cycle() {
		auto *a = record;
		constexpr U cut = 256;
		if (n < cut) return false;
		U cursor[cut], edge[cut], seen = 0;
		for (U j = 0; j < cut; j++) cursor[j] = j | (j << 20);
		U left = cut;
		while (left) {
			seen += left;
			for (U j = 0; j < left;) {
				U r = cursor[j], u = r & mask;
				U v = (a[u] & mask) ^ u;
				if (v < cut) [[unlikely]] {
					edge[r >> 20] = v;
					cursor[j] = cursor[--left];
				} else cursor[j++] = r ^ U(a[u] & mask);
			}
		}
		if (seen != n) return false;
		U r = 0, i = 0;
		do {
			i = edge[i];
			r++;
		} while (i != 0);
		return r == cut;
	}

	[[gnu::noinline]] Blocks contract(const U *list) {
		U len = m * 2;
		B *d = degree;
		Blocks out;
		d[list[0]] = 3;
		for (U k = 0; k < 3; k++) {
			for (U i = 0; i < len; i += 2) {
				U u = list[i], v = list[i + 1];
				B f = d[u], b = d[v];
				d[u] = f | (b & 2);
				d[v] = b | (f & 1);
			}
		}

		U other = 1;
		auto *id = storage.take<U>(n);
		for (U j = 0; j < n; j++) {
			id[j] = d[j] == 3 ? 0 : other;
			other += d[j] != 3;
		}
		std::vector<std::pair<int, int>> edges;
		edges.reserve(other * 8);
		for (U i = 0; i < len; i += 2) {
			U u = id[list[i]], v = id[list[i + 1]];
			if (u != v) [[unlikely]] edges.emplace_back(u, v);
		}
		auto [count, group] = scc_detail::ids(other, edges);
		out.offset.resize(count + 1);
		out.middle.resize(n);
		for (U i = 0; i < other; i++) out.offset[group[i]] += i ? 1 : n + 1 - other;
		for (int i = 1; i <= count; i++) out.offset[i] += out.offset[i - 1];
		for (U i = n; i--;) out.middle[--out.offset[group[id[i]]]] = i;

		return out;
	}
	Blocks finish() {
		storage.next += (8 * (spill + 1) + 63) & ~std::size_t(63);
		auto *mask_bits = storage.take<U>((n + 31) / 32);
		Blocks result;
		result.prefix = storage.take<U>(5 * n + m + 64);
		if (!scan(result, mask_bits)) return restore();
		if constexpr (!compact) {
			if (!result.before && !result.after && n == m) {
				if (single_cycle()) result.single = true;
				else split_cycles(result);
				return result;
			}
		}
		result.before = peel(result.prefix, result.before);
		U pinned = result.after;
		if (result.before + pinned < n) trim(result);
		if (!result.suffix) {
			if constexpr (compact) result.suffix = record + n - result.after;
			else result.suffix = (::new (static_cast<void *>(record)) U[2 * n + 128]) + n;
		}
		U *end = result.suffix + result.after;
		U *last = end - pinned;
		if (pinned)
			for (U j = 0; j < n; j += 32) last = emit(last, mask_bits[j / 32], j);
		assert(last == end);
		return result;
	}
};
using Graph = PackedGraph<false>;
template <bool compact, class F>
inline auto build(int n, std::span<const std::pair<int, int>> edges, F consume) {
	PackedGraph<compact> graph(n, edges.size());
	if (graph.dense()) {
		U *list = graph.dense_edges(), *p = list;
		for (auto [u, v] : edges) {
			*p++ = u;
			*p++ = v;
		}
		return consume(graph.contract(list));
	}
	U i = 0;
	for (; i + 32 < edges.size(); i++) {
		__builtin_prefetch(graph.record + edges[i + 32].first, 1);
		graph.add_edge(edges[i].first, edges[i].second);
	}
	for (; i < edges.size(); i++) graph.add_edge(edges[i].first, edges[i].second);
	return consume(graph.finish());
}
template <class F> inline auto with_blocks(int n, std::span<const std::pair<int, int>> edges, F consume) {
	if (edges.size() <= std::size_t(n) / 5) return build<true>(n, edges, consume);
	return build<false>(n, edges, consume);
}
inline std::pair<int, std::vector<int>> solve(int n, std::span<const std::pair<int, int>> edges) {
	return with_blocks(n, edges, [n](const Blocks &b) { return b.ids(n); });
}
#pragma GCC pop_options
}
#endif

#line 5 "graph/scc.hpp"

class SCCGraph {
	int n_;
	std::vector<std::pair<int, int>> edges_;

  public:
	struct Components {
		std::vector<int> id, vertices, offset;
		Components() = default;
		Components(const Components &) = default;
		Components(Components &&other) noexcept { swap(other); }
		Components &operator=(Components other) noexcept { swap(other); return *this; }
		void swap(Components &other) noexcept { id.swap(other.id), vertices.swap(other.vertices), offset.swap(other.offset); }
		int size() const { return offset.empty() ? 0 : static_cast<int>(offset.size() - 1); }
		std::span<const int> operator[](int component) const {
			assert(0 <= component && component < size());
			return {vertices.data() + offset[component], std::size_t(offset[component + 1] - offset[component])};
		}
	};
	struct Condensation {
		std::vector<std::vector<int>> dag;
		std::vector<int> id;
	};
	explicit SCCGraph(int n = 0) : n_(n) { assert(n >= 0); }
	int size() const { return n_; }
	std::size_t edge_count() const { return edges_.size(); }
	void reserve(std::size_t m) {
		assert(m <= std::size_t(std::numeric_limits<int>::max()));
		edges_.reserve(m);
	}
	void add_edge(int from, int to) {
		assert(0 <= from && from < n_ && 0 <= to && to < n_);
		assert(edges_.size() < std::size_t(std::numeric_limits<int>::max()));
		edges_.emplace_back(from, to);
	}
	std::pair<int, std::vector<int>> scc_ids() const {
#if CP_GCC_LINUX64
		if (scc_detail::packed::suitable(n_, edges_))
			return scc_detail::packed::solve(n_, edges_);
#endif
		return scc_detail::ids(n_, edges_);
	}
	Condensation scc_dag() const {
		auto [count, id] = scc_ids();
		Condensation result{std::vector<std::vector<int>>(count), std::move(id)};
		if (count <= 1 || edges_.empty()) return result;
		const auto &component = result.id;
		std::vector<int> offset(std::size_t(count) + 1);
		for (auto [u, v] : edges_) if (component[u] != component[v]) ++offset[component[u]];
		for (int c = 0; c < count; ++c) offset[c + 1] += offset[c];
		std::vector<int> targets(offset.back()), seen(count, -1);
		for (auto [u, v] : edges_) {
			int from = component[u], to = component[v];
			if (from != to) targets[--offset[from]] = to;
		}
		for (int from = 0; from < count; ++from) {
			for (int i = offset[from]; i < offset[from + 1]; ++i) {
				int to = targets[i];
				if (seen[to] == from) continue;
				seen[to] = from;
				result.dag[from].push_back(to);
			}
		}
		return result;
	}
	Components decomposition() const {
#if CP_GCC_LINUX64
		if (scc_detail::packed::suitable(n_, edges_))
			return scc_detail::packed::with_blocks(n_, edges_, [this](const scc_detail::packed::Blocks &b) {
				return b.decompose<Components>(n_);
			});
#endif
		auto [count, id] = scc_detail::ids(n_, edges_);
		Components result;
		result.id = std::move(id);
		result.offset.resize(std::size_t(count) + 1);
		result.vertices.resize(n_);
		result.offset[count] = n_;
		if (count == n_) {
			for (int i = 0; i < count; ++i) result.offset[i] = i;
			for (int v = 0; v < n_; ++v) result.vertices[result.id[v]] = v;
		} else if (count == 1) {
			for (int v = 0; v < n_; ++v) result.vertices[v] = v;
		} else {
			for (int x : result.id) ++result.offset[x];
			for (int i = 1; i < count; ++i) result.offset[i] += result.offset[i - 1];
			for (int v = n_; v--;) result.vertices[--result.offset[result.id[v]]] = v;
		}
		return result;
	}
	std::vector<std::vector<int>> scc() const {
		auto [count, id] = scc_ids();
		std::vector<int> sizes(count);
		for (int x : id) ++sizes[x];
		std::vector<std::vector<int>> groups(count);
		for (int i = 0; i < count; ++i) groups[i].reserve(sizes[i]);
		for (int v = 0; v < n_; ++v) groups[id[v]].push_back(v);
		return groups;
	}
};


#line 1 "test/fixtures/scc_io.hpp"


#line 4 "test/fixtures/scc_io.hpp"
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

#line 1 "components/fast_io.hpp"



#line 5 "components/fast_io.hpp"
#include <array>
#include <bit>
#line 8 "components/fast_io.hpp"
#include <charconv>
#line 10 "components/fast_io.hpp"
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


#line 5 "test/scc.test.cpp"

static void solve(FastInput &in) {
	FastOutput out;
	int n = 0, m = 0;
	in.read(n), in.read(m);
	SCCGraph graph(n);
	graph.reserve(m);
	for (int i = 0; i < m; ++i) {
		int from = 0, to = 0;
		in.read(from), in.read(to);
		graph.add_edge(from, to);
	}
	auto groups = graph.decomposition();
	out.println(groups.size());
	for (int i = 0; i < groups.size(); ++i) {
		auto group = groups[i];
		out.write(group.size());
		for (int v : group) out.write(' '), out.write(v);
		out.write('\n');
	}
}

int main() {
#if CP_GCC_LINUX64
	if (scc_io::run([](std::string_view data) {
		FastInput in(data);
		solve(in);
	})) return 0;
#endif
	FastInput in;
	solve(in);
}
