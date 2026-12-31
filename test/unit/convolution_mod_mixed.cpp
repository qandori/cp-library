#include "convolution/convolution_mod.hpp"
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <random>
#include <vector>

#if CP_GCC_LINUX64
using namespace convolution_mod_detail;

static void check(std::size_t n) {
	if (!mixed::Product::enabled(n)) return;
	std::mt19937 rng(42);
	std::vector<unsigned> a(n), b(n);
	for (auto &x : a) x = rng() % mixed::mod;
	for (auto &x : b) x = rng() % mixed::mod;
	auto data = fps_detail::allocate_fps_words(10 * n);
	auto *left = data.get(), *right = left + n, *out = right + n, *scratch = out + 4 * n;
	auto run = [&](bool expected) {
		std::copy(a.begin(), a.end(), left);
		std::copy(b.begin(), b.end(), right);
		const bool ok = mixed::Product::multiply(left, right, out, scratch, n);
		assert(ok == expected);
		if (!ok) {
			assert(std::equal(a.begin(), a.end(), left));
			assert(std::equal(b.begin(), b.end(), right));
		}
		const auto ref = CrtProduct::run(a, b);
		if (ok) assert(std::equal(ref.begin(), ref.end(), out) && out[2 * n - 1] == 0);
		else
			assert(convolution_mod(a, b, mixed::mod) == ref);
	};
	a[0] = 0;
	run(true);
	for (auto &x : a) x = mixed::mod / 2 + (x & 1);
	run(true);
	if (n == (1u << 19)) {
		std::fill(b.begin(), b.end(), mixed::mod / 2);
		a[0] = 1;
		run(false);
		MixedBackend::Dense plan(n, n);
		int reads = 0;
		const auto *ptr = plan.read_product([&](unsigned *l, unsigned *r) {
			++reads;
			std::copy(a.begin(), a.end(), l);
			std::copy(b.begin(), b.end(), r);
			return reads == 1;
		});
		assert(!ptr && reads == 2);
		std::fill(a.begin(), a.end(), mixed::mod / 4);
		std::fill_n(a.begin(), 4, mixed::mod / 2);
		run(false);
	}
}

static void check_ranges() {
	constexpr int n = 32768;
	using namespace mixed;
	if (!Product::enabled(n)) return;
	std::mt19937_64 rng(7743);
	std::vector<unsigned> a(n - 11), b(n - 23);
	MixedBackend::Dense plan(a.size(), b.size());
	for (unsigned scale : {0, 1, 2}) {
		for (unsigned width : {1, 1000, 16384, 27055, 27080, 4555000, 4556000, 43200000, 157220000, 157260000}) {
			auto assign = [&](auto &v, bool twice) {
				for (auto &x : v) {
					x = rng() & 1 ? mod - width : width;
					if (twice) x = (x + (x & 1) * mod) / 2;
				}
			};
			assign(a, scale >= 1);
			assign(b, scale >= 2);
			const auto reference = CrtProduct::run(a, b);
			assert(convolution_mod(a, b, mod) == reference);
			const auto *compact = plan.read_product([&](unsigned *l, unsigned *r) {
				std::copy(a.begin(), a.end(), l);
				std::copy(b.begin(), b.end(), r);
				return true;
			});
			assert(compact && std::equal(reference.begin(), reference.end(), compact));
			std::copy(a.begin(), a.end(), plan.large());
			std::copy(b.begin(), b.end(), plan.small());
			const auto *values = plan.multiply();
			assert(std::equal(reference.begin(), reference.end(), values));
		}
	}
}
template <int scale> [[gnu::target("avx2,fma")]] static void check_gaussian() {
	using namespace mixed;
	constexpr unsigned length = fft::lanes * 2;
	alignas(64) unsigned coeff[length], expected[length];
	std::mt19937_64 rng(7081);
	for (unsigned j = 0; j < 1024; j++) {
		Doubles x{}, y{};
		auto reference = [](std::int64_t t) {
			unsigned u = (t % mod + mod) % mod;
			for (int i = 0; i < scale; i++) u = (u + (u & 1) * mod) / 2;
			return u;
		};
		auto gen = [&]() { return std::int64_t(rng() % 1300000000000000000ULL) - 650000000000000000LL; };
		for (unsigned i = 0; i < fft::lanes; i++) {
			auto l = gen(), h = gen();
			auto r = (l % prime + (h % prime) * std::int64_t(ntt_mod_detail::large998::root4)) % prime;
			coeff[i] = r;
			expected[i] = reference(l);
			expected[i + fft::lanes] = reference(h);
			x[i] = double(l) + (j & 1 ? 12000. : -12000.);
			y[i] = double(h) + (j & 2 ? 12000. : -12000.);
		}
		gaussian_pair<scale>(coeff, coeff + fft::lanes, x, y);
		assert(std::equal(coeff, coeff + length, expected));
	}
}

static void check_blocks() {
	if (!mixed::Product::available()) return;
	using Dense = MixedBackend::Dense;
	std::mt19937 rng(12345);
	for (auto [n, m] : {std::pair{32768, 65}, std::pair{6 * (8192 - 2048 + 1) + 1, 2048}, std::pair{65536, 2049},
						std::pair{65536, 8192}, std::pair{262144, 8193}, std::pair{262144, 65536}}) {
		assert(mixed::Product::blocked(n, m));
		assert(Dense::fits(m, n));
		Dense plan(m, n);
		assert(reinterpret_cast<std::uintptr_t>(plan.small()) % 64 == 0);
		std::vector<unsigned> a(n), b(m);
		for (auto &x : a) x = rng() % mixed::mod;
		for (auto &x : b) x = rng() % mixed::mod;
		if (m == 65536) {
			for (auto &x : a) x = mixed::mod / 2 + (x & 1);
			for (auto &x : b) x = mixed::mod / 2 + (x & 1);
		}
		auto ref = convolution_mod<unsigned, FullBackend>(a, b, mixed::mod);
		assert(convolution_mod(b, a, mixed::mod) == ref);
		if (m == 65) {
			std::fill(a.begin(), a.end(), mixed::mod - 1);
			std::fill(b.begin(), b.end(), mixed::mod - 1);
			auto product = convolution_mod(a, b, mixed::mod);
			for (int i = 0; i < n + m - 1; ++i)
				assert(product[i] == unsigned(std::min({i + 1, m, n + m - 1 - i})));
		}
	}
	assert(!mixed::Product::blocked(32768, 64));
	assert(!mixed::Product::blocked(262144, 65537));
}

template <int twice, unsigned p = 998244353> [[gnu::target("avx2,fma")]] static void check_recovery() {
	using namespace mixed;
	constexpr unsigned width = 2 * fft::lanes;
	alignas(64) unsigned r[width], expected[width];
	std::mt19937_64 rng(523);
	auto error = real(0.);
	for (int rep = 0; rep < 4096; rep++) {
		Doubles x{}, y{};
		for (unsigned i = 0; i < width; i++) {
			constexpr long long bound = 46000000000000;
			long long q = static_cast<long long>(rng() % (2 * bound + 1)) - bound;
			if (rep < 4) q = (i & 1 ? 1 : -1) * (rep == 0 ? bound : rep == 1 ? 1LL << 32 : rep == 2 ? 1LL : 0LL);
			r[i] = rep < 4 ? (i & 2 ? p - 1 : 0) : rng() % (4 * p) - 2 * p;
			auto v = __int128_t(q) * p + std::int32_t(r[i]);
			if (i < fft::lanes) x[i] = static_cast<double>(v);
			else
				y[i - fft::lanes] = static_cast<double>(v);
			expected[i] = (v % mod + mod) % mod;
			for (int j = 0; j < twice; j++) expected[i] = (expected[i] + (expected[i] & 1) * mod) / 2;
		}
		recover<twice, p, p == prime>(r, r + fft::lanes, x, y, error);
		assert(std::equal(r, r + width, expected));
	}
	for (unsigned i = 0; i < fft::lanes; i++) assert(error[i] < residual_limit);
}

[[gnu::target("avx2,fma")]] static void residual() {
	constexpr auto n = 1u << 15;
	auto storage = fps_detail::allocate_fps_words(6 * n);
	auto *out = storage.get(), *scratch = out + 2 * n;
	std::fill_n(out, 6 * n, 0u);
	mixed::fft::Buffer approx{scratch};
	assert(mixed::combine<false>(out, approx, approx + n, n));
	approx.store(mixed::real(n * 1e8 / 4));
	assert(!mixed::combine<false>(out, approx, approx + n, n));
}
#endif

int main() {
#if CP_GCC_LINUX64
	if (!__builtin_cpu_supports("avx2") || !__builtin_cpu_supports("fma")) return 0;
	assert(!mixed::Product::enabled(1u << 18));
	assert(!mixed::Product::enabled(1u << 21));
	for (int k : {15, 17, 19}) check(1u << k);
	residual();
	check_recovery<false>();
	check_recovery<true>();
	check_recovery<2, mixed::medium_prime>();
	check_ranges();
	check_gaussian<0>();
	check_gaussian<1>();
	check_gaussian<2>();
	check_blocks();
	std::vector<long long> a(31051), b(23177);
	std::mt19937 rng(2026);
	for (auto &v : a) v = -static_cast<long long>(rng()) * 1234567;
	for (auto &v : b) v = rng();
	const auto expected = CrtProduct::run(a, b);
	assert(convolution_mod(b, a, mixed::mod) == expected);
	const auto rounding = _MM_GET_ROUNDING_MODE();
	_MM_SET_ROUNDING_MODE(_MM_ROUND_UP);
	assert(!mixed::Product::blocked(32768, 65));
	assert(convolution_mod(a, b, mixed::mod) == expected);
	_MM_SET_ROUNDING_MODE(rounding);
#endif
}
