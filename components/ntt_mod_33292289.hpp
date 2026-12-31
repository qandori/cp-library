#ifndef CP_NTT_MOD_33292289_HPP
#define CP_NTT_MOD_33292289_HPP

#include "ntt_mod_998244353.hpp"

#if CP_GCC_LINUX64
#pragma GCC push_options
#pragma GCC optimize("O3,no-unroll-loops,schedule-insns,sched-pressure,no-expensive-optimizations")
_Pragma("GCC target(\"avx2\")")
namespace ntt_mod_detail::medium_ntt {
using large998::broadcast;
using large998::dot;
using large998::Factor;
using large998::load;
using large998::midpoint;
using large998::radix;
using large998::store;
using large998::U;
using large998::V;
constexpr U P = 33292289, bias = P / 2;
constexpr U mult(U a, U b) { return std::uint64_t(a) * b % P; }
constexpr U root4 = power<P>(3, (P - 1) / 4), root8 = power<P>(3, (P - 1) / 8), root8_cubed = mult(root8, root4);
constexpr Factor factor(U x) { return Factor::make<P>(x); }
inline V shrink(V x) { return large998::shrink<P>(x); }
inline V shift(V x, U k) { return large998::shift<P>(x, k); }
struct Node {
	Factor v, w, t;
};
inline V adjust(V x, U k) { return V(_mm256_add_epi16(__m256i(x), _mm256_set1_epi32(midpoint - k))); }
inline V times(V x, Factor r, U k) {
	x = adjust(x, k);
	return dot(x, broadcast(r.hi)) + shrink(dot(x, broadcast(r.lo)));
}
struct Four {
	V a, b, c, d;
};
inline Four forward(Four z, Node f, U k) {
	const V x = z.a, y = z.b, u = times(z.c, f.v, k), v = times(z.d, f.v, k);
	const V s = x + u, d = x - u, b = times(y + v, f.w, k + bias), c = times(y - v, f.t, k - bias);
	return {s + b, s - b, d + c, d - c};
}
template <bool leaf = false> inline Four backward(Four r, Node g) {
	const V x = r.a + r.b, y = times(r.b - r.a + midpoint, g.w, 0);
	const V z = r.c + r.d, t = times(r.d - r.c + midpoint, g.t, 0);
	const V u = shift(x + z, leaf ? 0 : 0u - 4 * bias), v = shift(y + t, 0u - 2 * bias);
	return {u, v, times(z - x + midpoint, g.v, 0), times(t - y + midpoint, g.v, 0)};
}
inline Four read4(U *a, U s) { return {load(a), load(a + s), load(a + 2 * s), load(a + 3 * s)}; }
inline void write4(U *a, U s, Four q) {
	store(a, q.a);
	store(a + s, q.b);
	store(a + 2 * s, q.c);
	store(a + 3 * s, q.d);
}
struct Shift {
	U off;
	Shift child(U i) const { return {U(off + (i == 0 ? 2 * bias : i == 3 ? 0u - 2 * bias : 0u))}; }
};
struct Transform {
	Factor *fw, *iv;
	void init(U n) {
		large998::Engine<>{iv}.init<P>(n / 2);
		large998::Engine<>{fw}.init<P, radix>(n);
	}
	Node f(U k) { return {fw[k], fw[2 * k], fw[2 * k + 1]}; }
	Node g(U k) {
		if (!k) return {factor(P - 1), factor(P - radix), factor(mult(root4, radix))};
		auto j = k ^ (std::bit_floor(k) - 1);
		return {iv[j], fw[2 * j + 1], fw[2 * j]};
	}
	template <bool back> [[gnu::always_inline]] static void layer(U *a, U s, Node r, Shift d) {
		for (U j = 0; j < s; j += 8) {
			Four x = read4(a + j, s);
			if constexpr (back) write4(a + j, s, backward(x, r));
			else
				write4(a + j, s, forward(x, r, d.off));
		}
	}
	[[gnu::always_inline]] void leaf(U *a, U *b, U k, Shift d) {
		constexpr int M = 4;
		alignas(64) U tmp[96 * M];
		for (int j = 0; j < M; j++) {
			U u = d.child(j).off;
			auto n = f(k + j);
			auto l = forward(read4(a + j * 32, 8), n, u);
			auto r = forward(read4(b + j * 32, 8), n, u);
			auto prep = [&](int i, V x, V y, Factor w) {
				U s = Shift{u}.child(i).off;
				U *p = tmp + 16 * (4 * j + i);
				V z = times(y, w, s) - bias;
				store(p, (i & 1) ? V{} - z : z);
				store(p + 8, y - (s + midpoint));
				store(tmp + 64 * M + (4 * j + i) * 8, shift(x, 0u - s));
			};
			prep(0, l.a, r.a, n.w);
			prep(1, l.b, r.b, n.w);
			prep(2, l.c, r.c, n.t);
			prep(3, l.d, r.d, n.t);
		}
		asm volatile("" : "+m"(tmp));
		for (int j = 0; j < M; j++) {
			auto h = [&](int i) {
				return large998::raw_product<P>(tmp + 64 * M + (4 * j + i) * 8, tmp + 16 * (4 * j + i));
			};
			write4(a + j * 32, 8, backward<true>({h(0), h(1), h(2), h(3)}, g(k + j)));
		}
	}
	template <U n> void visit(U *a, U *b, U k, Shift d) {
		constexpr U s = n / 4;
		auto r = f(k);
		layer<false>(a, s, r, d);
		layer<false>(b, s, r, d);
		if constexpr (n == 2048) {
			for (U i = 0; i < 4; i++) {
				auto h = d.child(i);
				auto m = f(k * 4 + i);
				layer<false>(a + 512 * i, 128, m, h);
				layer<false>(b + 512 * i, 128, m, h);
			}
			for (U j = 0; j < 16; j++) {
				auto h = d.child(j / 4).child(j % 4);
				auto m = f(16 * k + j);
				layer<false>(a + 128 * j, 32, m, h);
				layer<false>(b + 128 * j, 32, m, h);
			}
			for (U j = 0; j < 16; j++) leaf(a + 128 * j, b + 128 * j, 64 * k + j * 4, d.child(j / 4).child(j % 4));
			for (U j = 0; j < 16; j++) layer<true>(a + 128 * j, 32, g(16 * k + j), d);
			for (U i = 0; i < 4; i++) layer<true>(a + 512 * i, 128, g(4 * k + i), d);
		} else
			for (int i = 0; i < 4; i++) visit<s>(a + i * s, b + i * s, k * 4 + i, d.child(i));
		layer<true>(a, s, g(k), d);
	}
	void run(U *a, U *b, U n, U k, Shift d) {
		if (n == 131072) visit<131072>(a, b, k, d);
		else if (n == 32768)
			visit<32768>(a, b, k, d);
		else
			visit<8192>(a, b, k, d);
	}
};
inline void first_layer(const U *src, U *dst, U s, bool odd) {
	constexpr Factor v0 = factor(mult(root4, radix)), v1 = factor(root4), v2 = factor(root8),
					 v3 = factor(root8_cubed);
	for (U j = 0; j < s; j += 8) {
		V x = load(src + j), y = load(src + j + s), z = load(src + j + 2 * s), t = load(src + j + 3 * s);
		if (odd) {
			z = times(z + midpoint, v0, 0) - bias;
			t = times(t + midpoint, v0, 0) - bias;
		}
		V u = shrink(x + z) + midpoint, v = shrink(x - z) + midpoint,
		  p = odd ? times(y + t + midpoint, v2, 0) : shrink(y + t),
		  r = odd ? times(y - t + midpoint, v3, 0) : times(y - t + midpoint, v1, 0);
		write4(dst + j, s, {u + p, u - p, v + r, v - r});
	}
}
inline void last_layer(U *a, U s, U q) {
	constexpr Factor v0 = factor(P - radix), v1 = factor(mult(root4, radix)),
					 v2 = factor(mult(root8_cubed, radix)), v3 = factor(mult(root8, radix));
	Factor r = factor(mult(q, radix)), ri = factor(mult(mult(q, radix), root4));
	for (U j = 0; j < s; j += 8) {
		auto get = [&](U i, Factor v) {
			V x = load(a + j + 2 * i * s), y = load(a + j + (2 * i + 1) * s);
			return std::array<V, 2>{x + y - 2 * bias, times(y - x + midpoint, v, 0) - bias};
		};
		auto save = [&](U i, V x, V y, V z, V t) {
			V p = times(x + y + midpoint, r, 0) - bias, v = times(x - y + midpoint, r, 0) - bias,
			  h = times(z + t + midpoint, r, 0) - bias, u = times(t - z + midpoint, ri, 0) - bias;
			write4(a + j + i * s, 2 * s, {p + h, v + u, p - h, v - u});
		};
		auto v = get(0, v0), b = get(1, v1), c = get(2, v2), d = get(3, v3);
		save(0, v[0], b[0], c[0], d[0]);
		save(1, v[1], b[1], c[1], d[1]);
	}
}
[[gnu::noinline]] inline void multiply(const U *a, const U *b, U *out, U n) {
	U s = n / 4, *work = out + 2 * n + 16;
	auto tab = ::new (static_cast<void *>(work + n + 16)) Factor[n / 8 + n / 16];
	Transform z{tab, tab + n / 8};
	z.init(n / 8);
	for (U i = 0; i < 2; i++) {
		first_layer(a, out + n * i, s, i);
		first_layer(b, work, s, i);
		for (U j = 0; j < 4; j++)
			z.run(out + n * i + s * j, work + s * j, s, 4 * i + j, {(j & 1) ? 0u : 2 * bias});
	}
	U q = mult(power<P>(n / 4, P - 2), power<P>(radix, 5 + (std::countr_zero(s) - 3) / 2));
	last_layer(out, s, q);
}
}
#pragma GCC pop_options
#endif
#endif
