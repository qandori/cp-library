#ifndef CP_NTT_MOD_998244353_HPP
#define CP_NTT_MOD_998244353_HPP

#include "compiler_features.hpp"
#include "ntt_mod_blocked.hpp"
#include "fps_workspace.hpp"

#if CP_GCC_LINUX64
#include <array>
#include <cstdlib>
#include <cstring>

namespace ntt_mod_detail::large998 {

inline bool enabled(const ConvolutionShape &shape) {
	return !shape.blocked && shape.n >= (1u << 19) && shape.n <= (1u << 25) && __builtin_cpu_supports("avx2");
}

#pragma GCC push_options
#pragma GCC optimize("O3,no-unroll-loops,schedule-insns,sched-pressure,no-expensive-optimizations")
_Pragma("GCC target(\"avx2\")")

using U = unsigned;
using V = U __attribute__((vector_size(32)));
using L = unsigned long long __attribute__((vector_size(32)));
constexpr U P = 998244353, radix = 65536, midpoint = 32768, quotient = (P - 1) / radix, neg_inverse = P - 2;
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
inline V shrink(V x) { return dot(x ^ midpoint, broadcast(radix * 2 - quotient)); }
inline V fold(V x) { return x - V(_mm256_sign_epi32(_mm256_set1_epi32(P), __m256i(x))); }
constexpr U bias = P / 2;
constexpr U root4 = power(3, (P - 1) / 4), root8 = power(3, (P - 1) / 8), root8_cubed = mult(root8, root4);
constexpr U center(U a) { return a > bias ? a - P : a; }
struct Factor {
	U lo, hi;
	static constexpr Factor make(U r) {
		U a = center(r), b = center(mult(r, radix));
		return {U(std::uint16_t(a)) + (b << 16), ((a + midpoint) >> 16) | ((b + midpoint) & 0xffff0000)};
	}
	V operator()(V x) const {
		x ^= midpoint;
		return dot(x, broadcast(hi)) + shrink(dot(x, broadcast(lo)));
	}
	V unshifted(V x) const {
		x ^= midpoint;
		return dot(x, broadcast(hi)) + shrink(dot(x, broadcast(lo)) + midpoint);
	}
};
struct Node {
	Factor v, w, t;
};
inline V shift(V x, U r) {
	return dot(V(_mm256_add_epi16(__m256i(x), _mm256_set1_epi32(r + midpoint))), broadcast(radix * 2 - quotient));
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
[[gnu::always_inline]] inline void forward(U *a, std::size_t s, Node n) {
	for (std::size_t j = 0; j < s; j += 8) {
		V x = shrink(load(a + j)), y = shrink(load(a + j + s)), z = n.v(load(a + j + 2 * s)),
		  t = n.v(load(a + j + 3 * s));
		V p = shift(x + z, 0u - bias), q = shift(x - z, bias), e = n.w(y + t + (midpoint - bias)),
		  f = n.t(y - t + (midpoint + bias));
		store(a + j, p + e + (midpoint + 1));
		store(a + j + s, p - e + midpoint);
		store(a + j + 2 * s, q + f + (midpoint + 1));
		store(a + j + 3 * s, q - f + midpoint);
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
inline L reduce(L a) { return a + mul32(V(mul32(V(a), broadcast(neg_inverse))), broadcast(P)); }
[[gnu::always_inline]] inline V product(const U *a, const U *b) {
	L x{}, y{};
#pragma GCC unroll 8
	for (int i = 0; i < 8; i++) {
		V u = broadcast(a[i]);
		x += mul32(u, V(_mm256_loadu_si256((const __m256i *)(b + 8 - i))));
		y += mul32(u, V(_mm256_loadu_si256((const __m256i *)(b + 9 - i))));
	}
	return fold(V(_mm256_blend_epi32(__m256i(reduce(x) >> 32), __m256i(reduce(y)), 0xaa)));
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
		V x = product(l, b), y = product(l + 8, b + 16), z = product(l + 16, b + 32), t = product(l + 24, b + 48);
		V p = n.w(x - y + midpoint), q = shrink(x + y), u = n.t(z - t + midpoint), v = shrink(z + t);
		store(a, shrink(~(p + u)));
		store(a + 8, shrink(~(q + v)));
		store(a + 16, r.v(p - u + midpoint));
		store(a + 24, r.v(q - v + midpoint));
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
constexpr U value(Factor k) {
	int x = std::int16_t(k.lo) + std::int16_t(k.hi) * int(radix);
	return x < 0 ? x + P : x;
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
	for (std::size_t j = 0; j < s; j += 8) {
		V x = shrink(load(a + j)), y = shrink(load(a + s + j)), z = n.v(load(a + 2 * s + j)),
		  t = n.v(load(a + 3 * s + j));
		V u = x + z, v = x - z, w = n.w(y + t), h = n.t(y - t);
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
	for (std::size_t j = 0; j < s; j += 8) {
		V a0 = load(a + j), a1 = load(a + s + j), a2 = load(a + 2 * s + j), a3 = load(a + 3 * s + j);
		V x = shrink(a0 + a1), y = n.w(a1 - a0), z = shrink(a2 + a3), t = n.t(a3 - a2);
		V u = x + z, v = y + t, w = n.v(z - x), h = n.v(t - y);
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
	V lo, hi;
	BroadcastFactor(Factor k) : lo(broadcast(k.lo)), hi(broadcast(k.hi)) {}
	V operator()(V x) const {
		x ^= midpoint;
		return dot(x, hi) + shrink(dot(x, lo));
	}
};
struct BroadcastNode {
	BroadcastFactor v, w, t;
	BroadcastNode(Node n) : v(n.v), w(n.w), t(n.t) {}
};
struct RadixEight {
	BroadcastFactor v;
	BroadcastNode n[2];
	template <bool raw, bool guard> [[gnu::noinline]] void forward(U *__restrict__ a, std::size_t stride) const {
		for (std::size_t i = 0; i < stride; i += 8) {
			auto t = [&](int j) {
				V x = load(a + i + stride * j);
				V p = raw ? x : shrink(x), q = v(load(a + i + stride * (4 + j)));
				return std::array<V, 2>{p + q, p - q};
			};
			auto r0 = t(0), r2 = t(2), r1 = t(1), r3 = t(3);
			auto step = [&](int k) {
				V x = shrink(r0[k]), y = shrink(r1[k]), z = n[k].v(r2[k]), t = n[k].v(r3[k]);
				V u = guard ? fold(x + z) : x + z, h = guard ? fold(x - z) : x - z, p = n[k].w(y + t),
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
		for (std::size_t i = 0; i < stride; i += 8) {
			auto q = [&](int j) {
				U *p = a + i + j * stride * 2;
				V x = load(p), y = load(p + stride);
				const BroadcastFactor &z = j & 1 ? n[j / 2].t : n[j / 2].w;
				return std::array<V, 2>{shrink(x + y), z(y - x)};
			};
			auto r = q(0), s = q(1), t = q(2), u = q(3);
			auto step = [&](int k) {
				auto fix = [&](V x) { return k ? fold(x) : x; };
				auto put = [&](int j, V x, V y) {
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

struct Engine {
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
			for (int j = 0; j < m; ++j) t.pack(j, a + h + 32 * j, b + h + 32 * j, f(k + j), rev(j));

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
				forward(b + i, s, node);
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
			forward4<true>(b, s, p.f, p.before);
			tile(a, b, n, k);
			backward4<true>(a, s, p.g, p.after);
			return;
		}
		p.prepare<false>(f(k), g(k), sh);
		if (large(p.f)) {
			forward4<false>(a, s, p.f);
			forward4<false>(b, s, p.f);
		} else {
			forward4<false, false>(a, s, p.f);
			forward4<false, false>(b, s, p.f);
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
			forward.forward<step == 0, true>(b, s);
		} else {
			forward.forward<step == 0, false>(a, s);
			forward.forward<step == 0, false>(b, s);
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
	void init(U len) {
		r[0] = Factor::make(1);
		for (U k = 1; k < len; k *= 2) {
			U w = power(3, (P - 1) / (4 * k));
			auto step = Factor::make(mult(w, radix));
			if (k < 4) {
				for (U i = 0; i < k; i++) {
					r[i + k] = Factor::make(mult(value(r[i]), w));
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
				V v = dot(x, broadcast(step.hi)) + shrink(dot(x, broadcast(step.lo)));
				v = V(_mm256_min_epu32(__m256i(v), __m256i(v + P)));
				V result = transpose((v + (midpoint - bias)) ^ midpoint);
				std::memcpy(r + k + i, &result, sizeof(result));
			}
		}
	}
};
template <bool full = false> [[gnu::noinline]] void enter8(U *a, std::size_t s) {
	constexpr Factor i = Factor::make(mult(root4, radix)), w1 = Factor::make(root4), w2 = Factor::make(root8),
	                 w3 = Factor::make(root8_cubed);
	for (std::size_t j = 0; j < s; j += 8) {
		V x = load(a + j), y = load(a + j + s), z = load(a + j + 2 * s), t = load(a + j + 3 * s);
		V dx = x, dy = y, dz = z, dt = t;
		if constexpr (full) {
			auto extend = [&](U k, V &sum, V &diff) {
				V high = load(a + j + k * s);
				diff -= high;
				sum += high;
				sum = V(_mm256_min_epu32(__m256i(sum), __m256i(sum - P)));
			};
			extend(4, x, dx);
			extend(5, y, dy);
			extend(6, z, dz);
			extend(7, t, dt);
		}
		V u = i(dz), v = i(dt);
		auto join = [&](U k, V p, V q) {
			store(a + j + 2 * k * s, p + q);
			store(a + j + (2 * k + 1) * s, p - q);
		};
		join(0, shrink(x + z), shrink(y + t));
		join(1, shrink(x - z), w1(y - t));
		join(2, shrink(dx + u), w2(dy + v));
		join(3, shrink(dx - u), w3(dy - v));
	}
}
[[gnu::noinline]] inline void enter4(U *a, std::size_t s) {
	constexpr Factor c = Factor::make(root4);
	for (std::size_t j = 0; j < s; j += 8) {
		V x = load(a + j), y = load(a + j + s), z = load(a + j + 2 * s), t = load(a + j + 3 * s);
		V u = shrink(x + z), v = shrink(y + t), p = shrink(x - z), q = c(y - t);
		store(a + j, u + v);
		store(a + j + s, u - v);
		store(a + j + 2 * s, p + q);
		store(a + j + 3 * s, p - q);
	}
}
struct Head {
	Shift before[8];
	Factor sc, si;
	explicit Head(U q) : sc(Factor::make(mult(q, radix))), si(Factor::make(mult(mult(q, root4), radix))) {
		U iq0 = power(q, P - 2);
		U sum = add(midpoint, mult(iq0, sub(midpoint, bias)));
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
[[gnu::noinline]] inline void leave8(U *a, std::size_t s, Factor q, Factor qi) {
	constexpr Factor v0 = Factor::make(P - 1), v1 = Factor::make(root4), v2 = Factor::make(root8_cubed),
	                 v3 = Factor::make(root8);
	for (std::size_t j = 0; j < s; j += 8) {
		auto get = [&](U i, Factor v) {
			V x = load(a + j + 2 * i * s), y = load(a + j + (2 * i + 1) * s);
			return std::array<V, 2>{shrink(x + y), v(y - x)};
		};
		auto save = [&](U i, V x, V y, V z, V t) {
			V p = q(x + y), r = q(x - y), u = q(z + t), v = qi(t - z);
			auto canon = [&](V x) {
				x = shrink(x);
				return V(_mm256_min_epu32(__m256i(x), __m256i(x + P)));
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
	for (std::size_t j = 0; j < s; j += 8) {
		V x = load(a + j), y = load(a + j + s), z = load(a + j + 2 * s), t = load(a + j + 3 * s);
		V u = shrink(x + y), v = v0(y - x), p = shrink(z + t), r = v1(t - z);
		auto put = [&](U i, V x) {
			x = shrink(q(x));
			store(a + j + i * s, V(_mm256_min_epu32(__m256i(x), __m256i(x + P))));
		};
		put(0, u + p);
		put(1, v + r);
		put(2, u - p);
		put(3, v - r);
	}
}
inline void multiply(U *a, U *b, U n, U m, U len) {
	assert(n && m && len >= (1 << 19) && len <= (1 << 25) && std::has_single_bit(len) && n + m - 1 <= len);
	if (std::all_of(a + 1, a + n, [&](U x) { return x == *a; }) &&
	    std::all_of(b + 1, b + m, [&](U x) { return x == *b; })) {
		U value = mult(*a, *b), shorter = std::min(n, m), large = std::max(n, m);
		for (U i = 0; i < shorter; i++) a[i] = mult(value, i + 1);
		std::fill(a + shorter, a + large, a[shorter - 1]);
		std::reverse_copy(a, a + shorter - 1, a + large);
		return;
	}
	auto w = fps_detail::allocate_fps_words(len / 8);
	static_assert(sizeof(Factor) == 2 * sizeof(U));
	Engine eng{::new (static_cast<void *>(w.get())) Factor[len / 16]};
	eng.init(len / 16);
	bool wide = std::countr_zero(len) % 2;
	U parts = wide ? 8 : 4, s = len / parts;
	auto prepare = [&](U *z, U count) {
		auto middle = wide && count <= len / 2 ? len / 2 : len;
		std::fill(z + count, z + middle, 0);
		if (!wide) enter4(z, s);
		else if (count <= len / 2) enter8(z, s);
		else enter8<true>(z, s);
	};
	prepare(a, n);
	prepare(b, m);
	U steps = std::countr_zero(s);
	U factor = mult(power(len / 8, P - 2), power(radix, 3 * (steps / 2) + 14 + (s >= (1 << 20) ? 3 : 0)));
	Head head(P - factor);

	for (U i = 0; i < parts; i++) eng.eight<0>(a + i * s, b + i * s, s, i, head.before[i]);

	if (wide) leave8(a, s, head.sc, head.si);
	else leave4(a, s, head.sc);
}

inline void multiply_blocks(U *a, U *b, std::size_t n, std::size_t m, const ConvolutionShape &shape) {
	assert(shape.blocked && shape.n >= 1024 && shape.n <= (1 << 25) && n >= m);
	Blocked<P, 3> plan(shape.n);
	std::fill(b + m, b + shape.n, 0);
	plan.forward(b);
	auto buffer = fps_detail::allocate_fps_words(shape.n + m);
	auto row = buffer.get(), carry = row + shape.n;
	std::fill_n(carry, m - 1, 0);
	for (std::size_t i = 0; i < n; i += shape.block) {
		auto count = std::min(shape.block, n - i);
		std::copy_n(a + i, count, row);
		std::fill(row + count, row + shape.n, 0);
		plan.multiply(row, b);
		for (std::size_t j = 0; j < m - 1; ++j) {
			auto z = row[j] + carry[j];
			row[j] = z < P ? z : z - P;
		}
		std::copy_n(row, count, a + i);
		std::copy_n(row + count, m - 1, carry);
	}
	std::copy_n(carry, m - 1, a + n);
}

#pragma GCC pop_options

template <class T>
std::vector<U> multiply(const std::vector<T> &a, const std::vector<T> &b, const ConvolutionShape &shape) {
	auto convert = [&](const std::vector<T> &input) {
		auto w = fps_detail::allocate_fps_words(shape.n);
		for (std::size_t i = 0; i < input.size(); ++i) w[i] = residue(input[i], P);
		return w;
	};
	auto x = convert(a), y = convert(b);
	multiply(x.get(), y.get(), a.size(), b.size(), shape.n);
	return {x.get(), x.get() + shape.length};
}
}
#endif
#endif
