#ifndef CP_COMPONENTS_POLYNOMIAL_PRODUCT_998244353_HPP
#define CP_COMPONENTS_POLYNOMIAL_PRODUCT_998244353_HPP
#include "ntt_mod_998244353.hpp"
#include "../math/mint.hpp"
#include <algorithm>
#include <bit>
#include <vector>
#if CP_GCC_LINUX64
#pragma GCC push_options
_Pragma("GCC target(\"avx2\")")
#pragma GCC optimize("O3,no-unroll-loops,schedule-insns,sched-pressure,no-expensive-optimizations")
namespace polynomial_detail::small_product {
using namespace ntt_mod_detail::large998;

struct Product {
	using I = __m256i;
	inline V canonical(V x) { return V(_mm256_min_epu32(I(x), I(x + P))); }
	inline V montgomery(V x, V y) {
		auto e = reduce(mul32(x, y)), o = reduce(mul32(V(L(x) >> 32), V(L(y) >> 32)));
		return V(_mm256_blend_epi32(I(e >> 32), I(o), 170));
	}
	static constexpr U R = mult(radix, radix);
	static constexpr int leaf_bits = 5, leaf_size = 1 << leaf_bits;
	Factor *table = nullptr;
	Engine<> engine{};
	Factor extension_scale[24], final_scale[24];
	void init(U n) {
		engine.r = table;
		engine.init(n);
		for (int k = 0; k <= std::countr_zero(n); ++k) {
			U t = mult(power(1u << k, P - 2), power(P - radix, k));
			extension_scale[k] = Factor::make(mult(t, power(radix, k + 1)));
			final_scale[k] = Factor::make(mult(t, inverse_radix));
		}
	}
	template <bool inverse, int S = 0> [[gnu::noinline]] void stage(V *a, int n, int s, int base) {
		if constexpr (S) s = S;
		for (int i = 0; i < n; i += s * 4, ++base) {
			if constexpr (inverse) backward((U *)(a + i), s * 8, engine.g(base));
			else
				forward((U *)(a + i), s * 8, engine.f(base));
		}
	}
	void transform(V *a, int n, int base) {
		int s = n;
		while (s >= 4) {
			s /= 4;
			if (s == 1) stage<false, 1>(a, n, s, base);
			else if (s == 2)
				stage<false, 2>(a, n, s, base);
			else
				stage<false>(a, n, s, base);
			base *= 4;
		}
		if (s == 2)
			for (int i = 0; i < n; i += 2) {
				V x = shrink(a[i]), y = table[base++](a[i + 1]);
				a[i] = x + y + (midpoint - bias);
				a[i + 1] = x - y + (midpoint + bias);
			}
	}
	void inverse(V *a, int n) {
		int s = 1;
		if (std::countr_zero((U)n) % 2) {
			for (int i = 0; i < n; i += 2) {
				V x = a[i], y = a[i + 1];
				a[i] = shrink(~(x + y));
				a[i + 1] = engine.g(i / 2).v(x - y + midpoint);
			}
			s = 2;
		}
		for (; s < n; s *= 4)
			if (s == 1) stage<true, 1>(a, n, s, 0);
			else if (s == 2)
				stage<true, 2>(a, n, s, 0);
			else
				stage<true>(a, n, s, 0);
	}
	void extend(V *out, V *rhs, int n) {
		for (int i = 0; i < n; i++) {
			V u = montgomery(out[i], rhs[i]);
			out[i] = u;
			rhs[i] = fold(u + bias);
		}
		inverse(rhs, n);
		for (int i = 0; i < n; i++) rhs[i] += midpoint - bias;
		transform(rhs, n, 1);
		auto c = extension_scale[std::countr_zero(U(n))];
		for (int i = 0; i < n; i++) rhs[i] = c.unshifted(rhs[i]);
	}
	V balanced(V x) {
		x = canonical(x + bias);
		return V(_mm256_min_epu32(I(x), I(x - P))) - bias;
	}
	struct Pack {
		const U *ptr[8];
		int d, next;
	};
	struct Bin {
		int head = -1, deg = 0;
	};
	fps_detail::FpsWords arena;
	Pack *packs;
	unsigned cnt = 0;
	int heads[leaf_size], used[leaf_size]{};
	U degree = 0;
	static constexpr U one[leaf_size] = {1};
	explicit Product(U count) {
		const std::size_t capacity = count / 8 + leaf_size;
		arena = fps_detail::allocate_fps_words(capacity * sizeof(Pack) / sizeof(U));
		packs = ::new (static_cast<void *>(arena.get())) Pack[capacity];
		std::fill_n(heads, leaf_size, -1);
	}
	void append(const U *p, int d) {
		assert(d > 0 && d < leaf_size);
		if (!used[d]) {
			int prev = heads[d];
			heads[d] = cnt;
			packs[cnt].d = d;
			packs[cnt++].next = prev;
		}
		packs[heads[d]].ptr[used[d]] = p;
		used[d] = (used[d] + 1) % 8;
		degree += d;
	}

	std::vector<Bin> bins;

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
	void naive(V *a, V *b, V *c, int x, int y) {
		if (x == y) {
			if (x == 1) return schoolbook<1>(a, b, c, x, y);
			if (x == 2) return schoolbook<2>(a, b, c, x, y);
			if (x == 4) return schoolbook<4>(a, b, c, x, y);
			if (x == 8) return schoolbook<8>(a, b, c, x, y);
		}
		schoolbook(a, b, c, x, y);
	}
	void leaf(V *o, Bin bin) {
		V a[2][2 * leaf_size];
		int d[2 * leaf_size], r = 0, t = 0;
		for (int p = bin.head; p != -1; p = packs[p].next) {
			auto &g = packs[p];
			d[r++] = g.d;
			for (int j = 0; j <= g.d; j++) {
				V v;
				for (int k = 0; k < 8; k++) v[k] = g.ptr[k][j];
				a[0][t++] = balanced(Factor::make(mult(R, radix)).unshifted(v + midpoint));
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
				if (y) naive(u, u + x + 1, v, x, y);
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
	void tree(V *a, int n, int idx, bool root) {
		if (n == leaf_size) {
			std::fill_n(a, root ? n : 2 * n, V{});
			leaf(a, bins[idx]);
			if (root) return;
			for (int j = 0; j < n * 2; j++) a[j] += midpoint;
			transform(a, n * 2, 0);
			auto c = Factor::make(power(radix, leaf_bits + 2));
			for (int j = 0; j < n * 2; j++) a[j] = c.unshifted(a[j]);
			return;
		}
		tree(a, n / 2, idx, false);
		tree(a + n, n / 2, idx + n / (2 * leaf_size), false);
		if (!root) extend(a, a + n, n);
		else {
			for (int i = 0; i < n; i++) a[i] = fold(montgomery(a[i], a[n + i]) + bias);
			inverse(a, n);
			auto c = final_scale[std::countr_zero(U(n))];
			for (int i = 0; i < n; i++) a[i] = canonical(fold(c.unshifted(a[i] + (midpoint - bias))));
		}
	}

	std::vector<mint> finish(U scale = 1) {
		assert(degree < (1u << 23));
		std::vector<int> ids[leaf_size];
		U mask = 0, width = 0;
		for (int d = leaf_size - 1; d; --d) {
			if (used[d]) std::fill(packs[heads[d]].ptr + used[d], packs[heads[d]].ptr + 8, one);
			for (int p = heads[d]; p != -1;) {
				int id = int(bins.size());
				if (mask >> d) {
					int f = std::countr_zero(mask >> d) + d;
					id = ids[f].back();
					ids[f].pop_back();
					if (ids[f].empty()) mask ^= 1u << f;
				} else
					bins.emplace_back();
				auto &b = bins[id];
				int next = packs[p].next;
				packs[p].next = b.head;
				b.head = p;
				p = next;
				width += d;
				b.deg += d;
				int f = leaf_size - 1 - b.deg;
				if (f) {
					ids[f].push_back(id);
					mask |= 1u << f;
				}
			}
		}
		const U len = leaf_size * std::bit_ceil(U(bins.size()));
		bins.resize(len / leaf_size);
		auto storage = fps_detail::allocate_fps_words(18 * len);
		table = ::new (static_cast<void *>(storage.get() + 16 * len)) Factor[len];
		init(len);
		V *a = ::new (static_cast<void *>(storage.get())) V[2 * len];
		tree(a, len, 0, true);
		if (len == leaf_size)
			for (U i = 0; i < len; ++i) a[i] = canonical(montgomery(a[i], broadcast(1)));
		U stride = std::max(8192u, len * 2);
		auto words = fps_detail::allocate_fps_words(8 * stride);
		U *x[8];
		for (U k = 0; k < 8; k++) x[k] = words.get() + k * stride;
		for (U j = 0; j <= width; j++)
			for (int k = 0; k < 8; k++) x[k][j] = a[j][k];
		for (int h = 1; h < 8; h *= 2) {
			for (int j = 0; j < 8; j += 2 * h)
				multiply(x[j], x[j + h], width + 1, width + 1, std::max(8192u, std::bit_ceil(2 * width + 1)));
			width *= 2;
		}
		std::vector<mint> result(degree + 1);
		auto sc = Factor::make(mult(mult(scale, R), radix));
		U j = 0;
		for (; j + 8 <= degree + 1; j += 8) {
			V value = canonical(fold(sc.unshifted(load(x[0] + j) + midpoint)));
			std::memcpy(static_cast<void *>(result.data() + j), &value, sizeof(value));
		}
		for (; j <= degree; j++) result[j] = mint::raw(mult(scale, x[0][j]));
		return result;
	}
};
}
#pragma GCC pop_options
#endif
#endif
