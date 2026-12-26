#ifndef MULTIPLICATIVE_LINEAR_SUM_HPP
#define MULTIPLICATIVE_LINEAR_SUM_HPP
#include "../math/prime_sieve.hpp"
#include "floor_quotients.hpp"
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <memory>
#include <numeric>
#include <utility>
#include <vector>
#if defined(__AVX2__) && defined(__x86_64__)
#include <immintrin.h>
#if defined(__linux__)
#include <sys/mman.h>
#endif
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC push_options
#pragma GCC optimize("O3")
#endif
namespace multiplicative_linear_detail {
using I = std::uint32_t;
using L = std::uint64_t;
using floor_quotient_detail::square_root;
template <class T> auto buffer(std::size_t size) {
	auto a = std::make_unique_for_overwrite<T[]>(size);
#if defined(__linux__) && defined(MADV_HUGEPAGE)
	auto start = (std::uintptr_t(a.get()) + 4095) & ~std::uintptr_t(4095),
	     end = std::uintptr_t(a.get() + size) & ~std::uintptr_t(4095);
	if (end > start + 2097152) madvise((void *)start, end - start, MADV_HUGEPAGE);
#endif
	return a;
}
constexpr int wheel = 30;
constexpr int residues[] = {1, 7, 11, 13, 17, 19, 23, 29};
constexpr auto pos = []() {
	std::array<int, 30> Z{};
	for (int i = 0; i < 30; i++)
		for (int t : residues) Z[i] += t <= i;
	return Z;
}();
inline I rank(I v) { return v / wheel * 8 + pos[v % wheel]; }
constexpr int parts = 32, width = 1024, groups = 64, segment_size = width * groups / 8 * wheel;
struct Stat {
	L c, s, z;
};
template <I M> struct alignas(64) State {
	I flags[width * groups + width], values[width * groups + width], sums[parts * groups + parts],
	    sw[parts * groups + parts], high[groups + 1];
	L wide[groups + 1];
	Stat prefix[groups + 1];
	void add(I x, I val) {
		I i = x * 4 / 15, g = i / width;
		I d = (1u << 21) + x - g * (width / 8 * wheel);
		flags[i] = d;
		values[i] = val;
		sums[i / parts] += d;
		I v = sw[i / parts] + val;
		sw[i / parts] = std::min(v, v - M);
		high[g] += d;
		wide[g] += val;
	}
	void clear() { std::memset(this, 0, sizeof(*this)); }
	Stat scan(Stat prev, I base) {
		for (I g = 0; g < groups; g++) {
			prefix[g] = prev;
			I c = high[g] >> 21;
			prev.c += c;
			prev.s += L(base + g * (width / 8 * wheel)) * c + (high[g] & ((1 << 21) - 1));
			prev.z += wide[g];
		}
		return prefix[groups] = prev;
	}
	static inline __m256i acc(const I *a, I i) {
		__m256i s = _mm256_setzero_si256();
		auto l = _mm256_set1_epi32(i % 32);
		a += i / 32 * 32;
		for (int j = 0; j < 32; j += 8) {
			auto m = _mm256_cmpgt_epi32(l, _mm256_setr_epi32(j, j + 1, j + 2, j + 3, j + 4, j + 5, j + 6, j + 7));
			s = _mm256_add_epi32(s, _mm256_and_si256(m, _mm256_load_si256((const __m256i *)(a + j))));
		}
		return s;
	}
	static inline I add32(__m256i t) {
		auto a = _mm_add_epi32(_mm256_castsi256_si128(t), _mm256_extracti128_si256(t, 1));
		a = _mm_add_epi32(a, _mm_shuffle_epi32(a, 78));
		return _mm_cvtsi128_si32(_mm_add_epi32(a, _mm_shuffle_epi32(a, 177)));
	}
	inline std::pair<I, L> get(I x, I base) {
		I i = rank(x), g = i / width;
		I e = add32(_mm256_add_epi32(acc(sums, i / 32), acc(flags, i)));
		auto t = prefix[g];
		I c = e >> 21;
		return {I(t.c + c), t.s + L(base + g * (width / 8 * wheel)) * c + (e & ((1 << 21) - 1))};
	}
	inline L weight(I x) {
		I i = rank(x), g = i / width;
		auto t = _mm256_add_epi32(acc(sw, i / 32), acc(values, i));
		auto z = _mm256_add_epi64(_mm256_srli_epi64(t, 32), _mm256_and_si256(_mm256_set1_epi64x(0xffffffff), t));
		auto a = _mm_add_epi64(_mm256_castsi256_si128(z), _mm256_extracti128_si256(z, 1));
		return (prefix[g].z + L(_mm_extract_epi64(a, 0)) + L(_mm_extract_epi64(a, 1)));
	}
};
inline L horizontal(__m256i z) {
	auto a = _mm_add_epi64(_mm256_castsi256_si128(z), _mm256_extracti128_si256(z, 1));
	return L(_mm_extract_epi64(a, 0)) + L(_mm_extract_epi64(a, 1));
}
struct Pair {
	I c, s;
};
struct Tally {
	L c, m, s;
};
template <I M, class PrimePower> struct Solver {
	static constexpr I skip = 6, cutoff_p = 13, next_p = 17;
	PrimePower &prime_power;
	Solver(L n, I a, I b, PrimePower &func) : prime_power(func), n(n), a(a), b(b) {}
	L n, a, b;
	I d, y, root;
	std::vector<I> primes, largest, f;
	std::unique_ptr<L[]> upper;
	static constexpr I cutoff = 4194304;
	static constexpr auto low = []() {
		std::array<L, 256> a{};
		for (I i = 0; i < 256; i++)
			for (I j = 0; j < 8; j++)
				if (i >> j & 1) a[i] += 1 + (L(residues[j]) << 32);
		return a;
	}();
	L high_word(I x) const {
		I k = x / 30;
		L a = upper[k];
		I m = (I(a) >> 24) & ((1u << pos[x % 30]) - 1);
		L z = low[m];
		return (a & ~L(0xff000000)) + z + (L(I(z) * (k * 30)) << 32);
	}
	std::unique_ptr<L[]> table;
	std::vector<L> small_primes;
	std::vector<L> prime_reciprocal;
	struct Prefix {
		L sum, diag, prod;
	};
	std::vector<Prefix> prefix;
	L answer = 0;
	struct Coefficient {
		I p, next, u, w;
	};
	std::vector<Coefficient> changes;
	I prime_value(L p, I e = 1) {
		if (e == 1) return (a + b * p) % M;
		L q = p * p;
		for (I j = 2; j < e; j++) q *= p;
		return prime_power(p, e, q).val();
	}
	L tri(L x) { return ((x + 1) / 2 % M) * ((x | 1) % M) % M; }
	I pi(I t) const { return t < 2 ? 0 : t == 2 ? 1 : I(table[(t - 1) / 2]); }
	I prime_sum(I t) {
		L z = t < 2 ? 0 : t == 2 ? (2UL << 32 | 1) : table[(t - 1) / 2];
		return (a * I(z) + b * (z >> 32)) % M;
	}
	void prepare() {
		root = square_root(n);
		d = I(std::cbrt(double(n)) * 5);
		while (__uint128_t(d) * d * d * d * d > __uint128_t(n) * n) --d;
		y = n / (d + 1);
		primes.reserve(y / 12);
		for_each_prime(y + 1, [&](I p) { primes.push_back(p); });
		I bound = std::min(y, cutoff);
		table = buffer<L>(bound / 2 + 1);
		I m = 0;
		L c = 0, s = 0;
		for (I p : primes) {
			if (p > bound) break;
			while (m < p / 2) table[m++] = c + (s << 32);
			++c;
			s = (s + p) % M;
		}
		while (m <= bound / 2) table[m++] = c + (s << 32);
		if (y > bound) {
			upper = buffer<L>(y / 30 + 1);
			I l = 3;
			s = 10;
			for (I i = 0; i <= y / 30; i++) {
				L res = l + (1ULL << 32) * s;
				while (l < primes.size() && primes[l] < (i + 1) * 30) {
					I p = primes[l++];
					res += 1ULL << (24 + (p * 4 / 15) % 8);
					s += p;
				}
				upper[i] = res;
				s %= M;
			}
		}
		largest.resize(d + 1);
		f.resize(d + 1);
		f[1] = 1;
		for (I p : primes) {
			if (p > d) break;
			for (I j = p; j <= d; j += p) largest[j] = p;
		}
		for (I i = 2; i <= d; i++) {
			I p = largest[i], j = i / p, e = 1;
			while (largest[j] == p) {
				j /= p;
				e++;
			}
			f[i] = L(f[j]) * prime_value(p, e) % M;
		}
		small_primes.reserve(pi(root));
		prime_reciprocal.reserve(pi(root));
		prefix.reserve(pi(root) + 1);
		pair_prefix.reserve(pi(root) + 1);
		prefix.push_back({0, 0, 0});
		L fs = 0;
		for (I p : primes) {
			if (p > root) break;
			auto [sum, diag, prod] = prefix.back();
			L w = prime_value(p);
			prefix.push_back({(sum + p) % M, (diag + prime_value(p, 2)) % M, (prod + w * ((fs + w) % M)) % M});
			fs = (fs + w) % M;
			small_primes.push_back(p);
			prime_reciprocal.push_back(~L(0) / p + 1);
		}
	}
	template <bool both> __attribute__((noinline)) Tally moments(L v, I l, I r) {
		L cnt = 0, mix = 0, prod = 0;
		if (r - l > 4096) {
			while (l < r) {
				I m = std::min(l + 4096, r);
				auto z = moments<both>(v, l, m);
				cnt += z.c;
				mix += z.m;
				prod += z.s % M;
				l = m;
			}
			return {cnt, mix, prod};
		}
		for (; l < r && v >= L(cutoff + 1) * small_primes[l]; ++l) {
			L p = small_primes[l], z = high_word(v / p);
			cnt += I(z);
			mix += p * I(z) + (z >> 32);
			prod += p * (z >> 32);
		}
		auto z = _mm256_setzero_si256();
		auto xcnt = z, xmix = z, xprod = z;
		if (v >= (1ULL << 42)) {
			for (; l < r; l++) {
				L p = small_primes[l], z = table[(v / p - 1) / 2];
				cnt += I(z);
				mix += p * I(z) + (z >> 32);
				prod += p * (z >> 32);
			}
			return {cnt, mix, prod};
		}
		auto *tt = table.get();
		for (I last = l + ((r - l) & ~15u); l < last; l += 16) {
			for (int j = 0; j < 16; j += 4) {
				I b = l + j;
				auto at = [&](I n) { return I((L(__uint128_t(prime_reciprocal[n]) * v >> 64) - 1) / 2); };
				auto W = _mm256_setr_epi64x(tt[at(b)], tt[at(b + 1)], tt[at(b + 2)], tt[at(b + 3)]);
				auto P = _mm256_loadu_si256((__m256i *)(small_primes.data() + b));
				auto S = _mm256_srli_epi64(W, 32);
				xcnt = _mm256_add_epi64(xcnt, _mm256_and_si256(W, _mm256_set1_epi64x(0xffffffff)));
				if (both) xmix = _mm256_add_epi64(xmix, _mm256_add_epi64(S, _mm256_mul_epu32(P, W)));
				xprod = _mm256_add_epi64(xprod, _mm256_mul_epu32(P, S));
			}
		}
		cnt += horizontal(xcnt);
		mix += horizontal(xmix);
		prod += horizontal(xprod);
		for (; l < r; ++l) {
			L p = primes[l], z = table[(L(__uint128_t(prime_reciprocal[l]) * v >> 64) - 1) / 2];
			cnt += I(z);
			mix += p * I(z) + (z >> 32);
			prod += p * (z >> 32);
		}
		return {cnt, mix, prod};
	}
	void prime_pairs() {
		L aa = a * a % M, bb = b * b % M, ab = a * b % M;
		I lo = small_primes.size(), hi = lo;
		for (I i = 1; i <= d; i++) {
			L v = n / i;
			while (hi && small_primes[hi - 1] * small_primes[hi - 1] > v) --hi;
			while (lo && small_primes[lo - 1] > d / i &&
			       small_primes[lo - 1] * small_primes[lo - 1] > v / small_primes[lo - 1])
				--lo;
			L w = f[i];
			answer += w *
			          (L(1) + 2 * M - prime_sum(std::max({largest[i], d / i, cutoff_p})) + prefix[hi].diag -
			           prefix[std::min(hi, pi(std::max({largest[i], I(square_root(d / i)), cutoff_p})))].diag) %
			          M;
			auto block = [&](I l, I r, bool before, bool both) {
				if (l >= r) return;
				auto [c, mix, s] = (both ? moments<true>(v, l, r) : moments<false>(v, l, r));
				L count = (c + L(l) * (l - 1) / 2 - L(r) * (r - 1) / 2) % M;
				L tmp = (s % M + M - pair_prefix[r] + pair_prefix[l]) % M;
				L u = w, z = w;
				if (before) {
					L j = f[i / largest[i]];
					u += M - j;
					z += M - j * largest[i] % M;
				}
				answer += (4 * L(M) * M - a * count % M * u - b * tmp % M * z) % M;
				if (both)
					answer +=
					    w *
					    ((aa * (c % M) + ab * (mix % M) + bb * (s % M) + M - prefix[r].prod + prefix[l].prod) % M) %
					    M;
			};
			I t = pi(largest[i]);
			block(lo, std::min(t ? t - 1 : 0, hi), true, false);
			if (lo < t && t <= hi) block(t - 1, t, false, false);
			block(std::max(lo, t), hi, false, true);
		}
	}
	std::vector<L> pair_prefix;
	void prepare_pairs() {
		pair_prefix.push_back(0);
		for (I j = 0; j < small_primes.size(); j++)
			pair_prefix.push_back((pair_prefix.back() + small_primes[j] * prefix[j].sum) % M);
	}
	struct Event {
		I x, w;
	};
	std::vector<Event> events;
	void powers() {
		auto gen = [&](auto &&self, I k, L u, L w) -> void {
			if (k == skip) {
				if (u > d) {
					answer += w;
					if (n / u >= next_p) events.push_back({I(n / u), I(w)});
				}
				return;
			}
			self(self, k + 1, u, w);
			for (I e = 1; u <= n / primes[k]; ++e) {
				u *= primes[k];
				self(self, k + 1, u, w * prime_value(primes[k], e) % M);
			}
		};
		gen(gen, 0, 1, 1);
		std::sort(events.begin(), events.end(), [](auto x, auto y) { return x.x < y.x; });
		std::vector<L> powers = small_primes;
		std::vector<I> prime_sums;
		prime_sums.reserve(root / 2 + 1);
		for (I i = 0; i <= root / 2; i++) prime_sums.push_back((a * I(table[i]) + b * (table[i] >> 32)) % M);
		struct Value {
			L divisor;
			I w, pref3;
			L bias;
		};
		for (I e = 2; powers.size() > skip; e++) {
			I stop = skip;
			std::vector<Value> u(skip + 1);
			L sum = 0, sub = 0;
			while (stop < powers.size() && powers[stop] <= n / small_primes[stop] / small_primes[stop]) {
				L p = small_primes[stop];
				L q = (powers[stop] *= p);
				sum = (sum + prime_value(p, e + 1)) % M;
				L w = prime_value(p, e);
				sub = (sub + w * prime_sum(p)) % M;
				u[stop].divisor = q;
				u[stop].w = w;
				u[stop].bias = sub;
				u[stop].pref3 = sum;
				stop++;
				u.emplace_back();
			}
			if (stop == skip) break;
			I l = stop, r = l, t = l;
			I len = std::min<L>(d, n / powers[skip] / next_p);
			for (I i = 1; i <= len; i++) {
				L v = n / i;
				while (r > skip && powers[r - 1] * small_primes[r - 1] > v) --r;
				while (l > skip && powers[l - 1] * small_primes[l - 1] * small_primes[l - 1] > v) --l;
				while (t > skip && powers[t - 1] * small_primes[t - 1] > d / i) --t;
				I h0 = std::max<I>(skip, pi(largest[i]));
				if (h0 >= r) continue;
				I z = std::max(l, h0);
				L w = u[r - 1].pref3 + M - u[std::max(t, h0) - 1].pref3;
				if (z < r) {
					w += M - u[r - 1].bias + u[z - 1].bias;
					L tot = 0;
					for (I j = z; j < r; j++) {
						tot += L(u[j].w) * prime_sums[(v / u[j].divisor - 1) / 2];
						if (!(j & 63)) {
							w += tot % M;
							tot = 0;
						}
					}
					w += tot % M;
				}
				answer += w % M * f[i] % M;
			}
			powers.resize(stop);
		}
	}
	void segments() {
		I len = pi(square_root(y));
		std::vector<Stat> history(len);
		struct Row {
			I mul, coef, pos, start, extra;
		};
		std::vector<std::vector<Row>> lists(len);
		for (I k = skip; k < len; k++) {
			auto dfs = [&](auto &&self, I j, L u, L w) -> void {
				L v = primes[j];
				for (I e = 1; u * v * v <= y; e++) {
					u *= v;
					L c = w * prime_value(v, e) % M;
					lists[k].push_back({I(u), I(c), j + 1, I(u * v), I(w * prime_value(v, e + 1) % M)});
					for (I t = j + 1; u * L(primes[t]) * primes[t] <= y; t++) self(self, t, u, c);
				}
			};
			dfs(dfs, k, 1, 1);
			std::sort(lists[k].begin(), lists[k].end(), [](Row a, Row b) { return a.start < b.start; });
		}
		std::vector<I> prime_weights;
		for (I j = 0; j < primes.size() && primes[j] <= y / next_p; j++)
			prime_weights.push_back(prime_value(primes[j]));
		primes.push_back(y + 1);
		std::vector<L> reciprocal(d + 1);
		for (I i = 1; i <= d; i++) reciprocal[i] = ~L(0) / i + I(i > 1);
		auto ptr = std::make_unique<State<M>>();
		auto &s = *ptr;
		I pos = len, pos2 = 0;
		Stat zero{};
		L carried = 0;
		for (I base = 0; base < y; base += segment_size) {
			I last = std::min<I>(y, base + segment_size);
			s.clear();
			auto add = [&](I x, I w) { s.add(x - base, w); };
			while (pos < primes.size() && primes[pos] <= last) {
				I p = primes[pos++];
				add(p, prime_value(p));
			}
			s.scan(zero, base);
			for (I k = len; k-- > skip;) {
				L p = primes[k], v = n / p;
				if (p > last) continue;
				I begin = std::max<L>(d / p, v / (last + 1)), end = std::min({L(d), v / (base + 1), v / (p * p)});
				auto accumulate = [&](I l, I r, L v, L w) {
					if (l >= r) return;
					L add = 0;
					auto calc = [&](I i) {
						I x = (L(__uint128_t(reciprocal[i]) * v >> 64) + (i == 1)) - base;
						L val = (s.weight(x) + history[k].z) % M;
						add += L(f[i]) * val;
					};
					I i = l + 1;
					for (; i + 15 <= r; i += 16) {
						auto one = _mm256_set1_epi32(p);
						auto mask0 = _mm256_cmpgt_epi32(one, _mm256_loadu_si256((__m256i *)(largest.data() + i)));
						auto mask1 =
						    _mm256_cmpgt_epi32(one, _mm256_loadu_si256((__m256i *)(largest.data() + i + 8)));
						I mask = _mm256_movemask_ps(_mm256_castsi256_ps(mask0)) |
						         (_mm256_movemask_ps(_mm256_castsi256_ps(mask1)) << 8);
						while (mask) {
							calc(i + __builtin_ctz(mask));
							mask &= mask - 1;
						}
						if (i % 32 < 16) add %= M;
					}
					for (; i <= r; i++)
						if (largest[i] < p) calc(i);
					answer += add % M * w % M;
				};
				accumulate(begin, end, v, prime_value(p));
				for (L q = p * p, e = 2; q <= n / p / p; q *= p, ++e) {
					L r = n / q;
					I lo = std::max<L>(d / q, r / (last + 1)), hi = std::min({L(d), r / (base + 1), r / (p * p)});
					if (lo < hi) accumulate(lo, hi, r, prime_value(p, e));
				}
				history[k].z += s.prefix[groups].z;
				if (p * p <= last || p > base) {
					if (p > base) add(p, prime_value(p));
					for (auto &r : lists[k]) {
						if (r.start > last) break;
						if (r.start > base) add(r.start, r.extra);
						L w = r.coef, u = r.mul;
						I j = r.pos;
						for (; u * primes[j] <= last; j++) add(u * primes[j], w * prime_weights[j] % M);
						r.pos = j;
					}
					s.scan(zero, base);
				}
				L hc = history[k].c, hs = history[k].s % M;
				history[k].c += s.prefix[groups].c;
				history[k].s += s.prefix[groups].s;
				L sum = 0, weighted = 0;
				for (I i = begin + 1; i <= end; i++) {
					I x = L(__uint128_t(reciprocal[i]) * v >> 64) + (i == 1);
					auto [c, t] = s.get(x - base, base);
					auto &rec = changes[i];
					while (rec.p > p) rec = changes[rec.next];
					sum += L(c + hc) * rec.u;
					weighted += (t + hs) % M * rec.w;
					if (!(i & 63)) {
						weighted %= M;
						sum %= M;
					}
				}
				answer += 2 * L(M) - sum % M * a % M - weighted % M * (b * p % M) % M;
			}
			while (pos2 < events.size() && events[pos2].x <= last) {
				auto [x, w] = events[pos2++];
				answer += w * ((s.weight(x - base) + carried) % M) % M;
			}
			carried += s.prefix[groups].z;
		}
	}
	void coefficients() {
		changes.reserve(d * 3);
		changes.resize(d + 1);
		std::vector<I> tails(d + 1);
		for (I i = 1; i <= d; i++) {
			tails[i] = i;
			changes[i] = {0, 0, f[i], f[i]};
		}
		std::vector<Pair> weights(d + 1);
		for (I i = 1; i <= d; i++) weights[i] = {f[i], f[i]};
		for (I k = pi(std::max<I>(d, square_root(y))); k--;) {
			L p = primes[k];
			I start = d / p;
			I end = std::min<L>(d, n / p / p / p);
			std::vector<I> cnt, sm;
			L period = 1;
			if (k >= 3 && k < skip) {
				for (I j = 0; j < k; j++) period *= primes[j];
				cnt.resize(period + 1);
				sm.resize(period + 1);
				for (I i = 1; i <= period; i++) {
					I v = std::gcd(period, i) == 1;
					cnt[i] = cnt[i - 1] + v;
					sm[i] = (sm[i - 1] + i * v) % M;
				}
			}
			L tot = 0, totw = 0;
			if (k < skip)
				for (I i = start + 1; i <= end; ++i) {
					auto [u, w] = weights[i];
					L c = 0, s = 0;
					if (k >= 3) {
						L m = n / p / i, k0 = m / period, r = m % period;
						c = k0 * cnt[period] + cnt[r] - 1;
						s = (k0 * sm[period] + sm[r] + k0 * period * cnt[r] +
						     period * k0 * (k0 - 1) / 2 * cnt[period] + M - 1) %
						    M;
					} else {
						L x = n / p / i;
						c = x - 1;
						s = tri(x) + M - 1;
						if (k >= 1) {
							c -= x / 2;
							s += 2 * M - 2 * tri(x / 2);
						}
						if (k >= 2) {
							c -= x / 3 - x / 6;
							s += 3 * M - 3 * tri(x / 3) + 6 * tri(x / 6);
						}
						s %= M;
					}
					tot += c * u;
					totw += s * w;
					if ((i & 63) == 0) {
						tot %= M;
						totw %= M;
					}
				}
			answer += 2 * L(M) - tot % M * a % M - totw % M * (b * p % M) % M;
			L x = 0, z = 0;
			for (I i = start; i; i--) {
				auto [u, w] = weights[i];
				x += u;
				z += w;
				auto &v = weights[i * p];
				v.c = (v.c + M - u) % M;
				v.s = (v.s + M - p * w % M) % M;
				if (k > skip) {
					I &r = tails[i * p];
					changes[r].p = p;
					changes[r].next = changes.size();
					r = changes.size();
					changes.push_back({0, 0, v.c, v.s});
				}
			}
			answer += (x % M * k % M * a + z % M * p % M * prefix[k].sum % M * b) % M;
		}
		for (I i = 1; i <= d; i++) {
			auto [u, w] = weights[i];
			L v = n / i;
			answer += ((v - 1) % M * u % M * a + (tri(v) + M - 1) * w % M * b) % M;
		}
	}
	I solve() {
		prepare();
		prepare_pairs();
		prime_pairs();
		powers();
		coefficients();
		segments();
		return answer % M;
	}
};
}
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC pop_options
#endif
#endif
#endif
