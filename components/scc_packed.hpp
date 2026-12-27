#ifndef CP_COMPONENTS_SCC_PACKED_HPP
#define CP_COMPONENTS_SCC_PACKED_HPP
#include "scc_core.hpp"
#include "compiler_features.hpp"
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
#endif
