#ifndef CP_BINOMIAL_PRIME_POWER_HPP
#define CP_BINOMIAL_PRIME_POWER_HPP

#include "barrett32.hpp"
#include "../math/linear_congruence.hpp"
#include <algorithm>
#include <array>
#include <bit>
#include <cstdint>
#include <vector>

namespace binomial_mod_detail {
using U = std::uint32_t;
using W = std::uint64_t;
struct Divisor {
	U base, shift;
	W ratio;
	void init(U p) {
		base = p;
		shift = std::bit_width(p) - 1;
		ratio = W(((__uint128_t(1) << (64 + shift)) + p - 1) / p);
	}
	W div(W x) const { return W(((__uint128_t(x) * ratio) >> 64)) >> shift; }
};
struct BinaryTable {
	U bits, shift;
	std::vector<U> words;
	static U inverse20(U x) {
		U y = (3 * x) ^ 2;
		y *= 2 - y * x;
		y *= 2 - y * x;
		return y;
	}
	void init(U e, U mod) {
		U h = std::max(3u, (e + 1) / 2);
		bits = e <= 6 ? 10 : 14;
		shift = bits - h + 1;
		U n = 1u << bits;
		std::vector<U> f(2 * n, 1);
		for (U i = 1; i < 2 * n; ++i) f[i] = (i & 1) ? f[i - 1] * i : f[i - 1];
		words.resize(n);
		for (U i = 0; i < n; ++i) {
			U a = 1, b = 1;
			for (U k = 0; k < shift; k++) {
				a *= f[i >> k];
				b *= f[(i + n) >> k];
			}
			words[i] = (a & (mod - 1)) | ((((b * inverse20(a)) & (mod - 1)) >> h) << e);
		}
	}
	[[gnu::noinline]] U eval(W n, W k, U e, U mask) const {
		W r = n - k;
		U v = std::popcount(k) + std::popcount(r) - std::popcount(n);
		if (v >= e) return 0;
		U a = 1, b = 1, c = 1, dx = 0, low = (1u << bits) - 1;
		const U *t = words.data();
		for (; n; n >>= shift, k >>= shift, r >>= shift) {
			U x = t[n & low], y = t[k & low], z = t[r & low];
			a *= x;
			b *= y;
			c *= z;
			dx += U(n >> bits) * (x >> e) - U(k >> bits) * (y >> e) - U(r >> bits) * (z >> e);
		}
		return (a * inverse20(b * c) * (1 + (dx << (bits - shift + 1))) << v) & mask;
	}
};

class PrimePower {
	U prime, exponent;
	Barrett32 modulus;
	std::vector<U> factorial, inverse, powers;
	BinaryTable two{};
	Divisor base_div{};
	std::vector<std::uint8_t> lucas;
	struct Unit {
		std::uint8_t fact, inv, sum, next;
	};
	std::vector<Unit> units;
	Divisor window_div{};
	U overlap = 0;
	void build_units() {
		U m = modulus.mod;
		U d = prime * prime, len = d * (m / prime), w = 2;
		while (W(len) * prime * prime <= 16384) {
			w += 2;
			d *= prime * prime;
			len *= prime * prime;
		}
		base_div.init(d);
		window_div.init(len);
		overlap = len / d;
		units.reserve(len);
		for (U i = 0; i < len; ++i) {
			U a = 1, b = 1, s = 0, x = i;
			for (U j = 0; j < w; ++j) {
				U r = x % m;
				a = modulus.mul(a, factorial[r]);
				b = modulus.mul(b, inverse[r]);
				if ((x / m) & 1) {
					a = m - a;
					b = m - b;
				}
				s += x % prime;
				x /= prime;
			}
			units.push_back(Unit{std::uint8_t(a), std::uint8_t(b), std::uint8_t(s), std::uint8_t(x)});
		}
	}
	U odd_power(W n, W k) const {
		W r = n - k;
		const U d = base_div.base, m = window_div.base, sz = overlap, limit = (prime - 1) * exponent;
		U v = 0;
		W q = window_div.div(n), u = window_div.div(k), h = window_div.div(r);
		U x = U(n - q * m), y = U(k - u * m), z = U(r - h * m);
		W a = 1, b = 1, c = 1;
		U cnt = 0;
		while (true) {
			Unit f = units[x], g = units[y], l = units[z];
			v += g.sum + l.sum - f.sum;
			if (v > limit) return 0;
			a *= f.fact;
			b *= g.inv;
			c *= l.inv;
			if (!q && !f.next) break;
			if (++cnt == 8) {
				a = modulus.reduce(a);
				b = modulus.reduce(b);
				c = modulus.reduce(c);
				cnt = 0;
			}
			W nq = base_div.div(q), nu = base_div.div(u), nh = base_div.div(h);
			x = f.next + U(q - nq * d) * sz;
			y = g.next + U(u - nu * d) * sz;
			z = l.next + U(h - nh * d) * sz;
			q = nq;
			u = nu;
			h = nh;
		}
		if (v >= limit) return 0;
		return modulus.mul(modulus.mul(modulus.reduce(a), modulus.reduce(b)),
		                   modulus.mul(modulus.reduce(c), powers[v / (prime - 1)]));
	}

	void build_lucas() {
		U d = prime;
		while (d * prime <= 121) d *= prime;
		base_div.init(d);
		lucas.resize(d * d);
		for (U n = 0; n < d; ++n)
			for (U k = 0; k <= n; ++k) {
				U a = n % prime, b = k % prime;
				if (a < b) continue;
				U x = modulus.mul(factorial[a], modulus.mul(inverse[b], inverse[a - b]));
				lucas[n * d + k] = n < prime ? x : modulus.mul(x, lucas[(n / prime) * d + k / prime]);
			}
	}
	[[gnu::always_inline]] U small_prime(W n, W k) const {
		W product = 1;
		const U d = base_div.base;
		do {
			for (int j = 0; j < 4 && k; ++j) {
				W u = base_div.div(n), v = base_div.div(k);
				U a = U(n - u * d), b = U(k - v * d);
				U t = lucas[a * d + b];
				W u2 = base_div.div(u), v2 = base_div.div(v);
				t *= lucas[U(u - u2 * d) * d + U(v - v2 * d)];
				if (!t) return 0;
				product *= t;
				n = u2;
				k = v2;
			}
			product = modulus.reduce(product);
		} while (k);
		return product;
	}
	[[gnu::noinline]] U big_prime(W n, W k) const {
		U product = 1;
		U sign = 0;
		while (k) {
			W u = base_div.div(n), v = base_div.div(k);
			U a = U(n - u * prime), b = U(k - v * prime);
			if (a < b) return 0;
			sign ^= a;
			product = modulus.mul(modulus.mul(product, factorial[a]),
			                      modulus.mul(factorial[prime - 1 - b], factorial[prime - 1 - a + b]));
			n = u;
			k = v;
		}
		return (sign & 1) ? prime - product : product;
	}

  public:
	U coefficient;
	PrimePower(U p, U e, U q, U limit, U weight)
	    : prime(p), exponent(e), modulus(q), powers(e, 1), coefficient(weight) {
		if (p == 2 && e >= 2 && e <= 20 && limit >= 65536) {
			two.init(e, q);
			return;
		}
		if (p != 2) base_div.init(p);
		factorial.resize(std::size_t(std::min(limit, q - 1)) + 1);
		if (e != 1 || p <= 128 || p - 1 > limit) inverse.resize(factorial.size());
		factorial[0] = 1;
		for (std::size_t i = 1; i < factorial.size(); ++i)
			factorial[i] = (e == 1 || i % p) ? modulus.mul(factorial[i - 1], U(i)) : factorial[i - 1];
		if (inverse.empty()) return;
		inverse.back() = U(linear_congruence(factorial.back(), 1, q)->residue);
		for (std::size_t i = factorial.size() - 1; i; --i)
			inverse[i - 1] = (e == 1 || i % p) ? modulus.mul(inverse[i], U(i)) : inverse[i];
		for (U i = 1; i < e; ++i) powers[i] = U(W(powers[i - 1]) * p);
		if (p != 2 && e == 1 && p <= 128 && limit >= 16384) build_lucas();
		if (p != 2 && e >= 2 && q <= 127 && limit >= 16384) build_units();
	}

  private:
	template <bool Binary> U choose_power(W n, W k) const {
		struct Level {
			W n, k, r;
		};
		std::array<Level, 64> levels;
		W r = n - k;
		U valuation = 0;
		bool negative = false;
		if constexpr (Binary) {
			valuation = U(std::popcount(k) + std::popcount(r) - std::popcount(n));
			if (valuation >= exponent) return 0;
			negative = exponent == 2 && ((valuation - ((n >> 1) - (k >> 1) - (r >> 1))) & 1);
		}
		U length = 0;
		while (n) {
			levels[length++] = {n, k, r};
			if constexpr (Binary) n >>= 1, k >>= 1, r >>= 1;
			else {
				n /= prime, k /= prime, r /= prime;
				U carry = U(n - k - r);
				valuation += carry;
				if (valuation >= exponent) return 0;
				if (length >= exponent) negative ^= carry != 0;
			}
		}
		U a = 1, b = 1, c = 1;
		for (U i = 0; i < length; ++i) {
			auto value = levels[i];
			if constexpr (Binary)
				value.n &= modulus.mod - 1, value.k &= modulus.mod - 1, value.r &= modulus.mod - 1;
			else if (i + exponent < length) {
				auto q = levels[i + exponent];
				value.n -= q.n * modulus.mod;
				value.k -= q.k * modulus.mod;
				value.r -= q.r * modulus.mod;
			}
			a = modulus.mul(a, factorial[std::size_t(value.n)]);
			b = modulus.mul(b, inverse[std::size_t(value.k)]);
			c = modulus.mul(c, inverse[std::size_t(value.r)]);
		}
		U result = modulus.mul(modulus.mul(a, b), c);
		if (negative) result = modulus.mod - result;
		return modulus.mul(result, powers[valuation]);
	}

  public:
	[[gnu::always_inline]] U choose(W n, W k) const {
		if (!lucas.empty()) return small_prime(n, k);
		if (prime == 2) {
			if (exponent == 1) return (n & k) == k;
			if (!two.words.empty()) return two.eval(n, k, exponent, modulus.mod - 1);
		}
		if (n < prime && !inverse.empty())
			return modulus.mul(factorial[n], modulus.mul(inverse[k], inverse[n - k]));
		if (exponent == 1) return big_prime(n, k);
		if (!units.empty()) return odd_power(n, k);
		return prime == 2 ? choose_power<true>(n, k) : choose_power<false>(n, k);
	}
};
}

#endif
