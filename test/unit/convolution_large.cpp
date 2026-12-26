#include "convolution/convolution_large.hpp"
#include "math/modint.hpp"
#include <cassert>
#include <limits>
#include <random>

template<std::uint32_t Mod, class T>
void check(int n, int m) {
	std::mt19937_64 random(Mod + n + m);
	std::vector<T> a(n), b(m);
	for (auto &x : a) x = T(random());
	for (auto &x : b) x = T(random());
	a.front() = std::numeric_limits<T>::min();
	b.back() = std::numeric_limits<T>::max();
	auto naive = [](const auto &x, const auto &y) {
		std::vector<std::uint32_t> result(x.size() + y.size() - 1);
		for (std::size_t i = 0; i < x.size(); ++i)
			for (std::size_t j = 0; j < y.size(); ++j) {
				__int128_t u = __int128_t(x[i]) % Mod, v = __int128_t(y[j]) % Mod;
				result[i + j] = ((result[i + j] + u * v) % Mod + Mod) % Mod;
			}
		return result;
	};
	auto expected = naive(a, b);
	assert(convolution_large<Mod>(a, b) == expected);
	assert(convolution_large<Mod>(b, a) == expected);
	auto square = naive(a, a);
	assert(convolution_large<Mod>(a, a) == square);
	using M = StaticModint<Mod>;
	std::vector<M> x(a.begin(), a.end()), y(b.begin(), b.end());
	assert(convolution_large(x, y) == std::vector<M>(expected.begin(), expected.end()));
	assert(convolution_large(x, x) == std::vector<M>(square.begin(), square.end()));
}

void check_large() {
	using U = std::uint32_t;
	constexpr U mod = 998244353;
	std::mt19937 rng(289);
	for (int bits : {18, 19, 20}) {
		int half = 1 << (bits - 1);
		for (int delta : {-1, 0, 1, half / 2}) {
			int n = half + delta, m = half - std::max(0, delta);
			std::vector<std::int64_t> a(n), b(m);
			for (auto &x : a) x = std::int64_t(rng()) - 2147483648LL;
			for (auto &x : b) x = std::int64_t(rng()) - 2147483648LL;
			a[0] = std::numeric_limits<std::int64_t>::min();
			b.back() = std::numeric_limits<std::int64_t>::max();
			auto expected = convolution_ntt<mod>(a, b);
			assert(convolution_large(a, b) == expected);
			if (bits == 19 && !delta) {
				assert(convolution_large(b, a) == expected);
				assert(convolution_large(a, a) == convolution_ntt<mod>(a, a));
			}
		}
	}
#if CP_GCC_LINUX64
	if (__builtin_cpu_supports("avx2")) {
		for (int m : {100, 1024, 1025}) {
			int block = ntt_mod_detail::ConvolutionShape(m, 1 << 20).block;
			for (int delta : {-1, 0, 1}) {
				int n = block * 40 + delta;
				ntt_mod_detail::ConvolutionShape shape(m, n);
				std::vector<U> a(n), b(m);
				for (auto &x : a) x = rng() % mod;
				for (auto &x : b) x = rng() % mod;
				auto expected = convolution_ntt<mod>(a, b);
				a.resize(shape.length);
				auto w = fps_detail::allocate_fps_words(shape.n);
				std::copy(b.begin(), b.end(), w.get());
				ntt_mod_detail::large998::multiply_blocks(a.data(), w.get(), n, m, shape);
				assert(a == expected);
			}
		}
	}
#endif
	std::vector<U> x(185653, mod - 1), y(150227, mod - 3);
	auto c = convolution_large(x, y);
	assert(c.size() == x.size() + y.size() - 1);
	for (std::size_t i = 0; i < c.size(); ++i)
		assert(c[i] == 3 * std::min({i + 1, x.size(), y.size(), c.size() - i}));
	assert(convolution_large(y, x) == c);
	std::fill(x.begin(), x.end(), 0);
	assert(convolution_large(x, y) == std::vector<U>(c.size()));
}

int main() {
	check_large();
	assert(convolution_large(std::vector<int>{}, std::vector<int>{1}).empty());
	assert((convolution_large(std::vector<int>{-1}, std::vector<int>{2}) == std::vector<std::uint32_t>{998244351}));
	check<3, int>(43, 39);
	check<17, std::int64_t>(49, 128);
	check<257, int>(32, 400);
	check<257, int>(128, 129);
	check<257, std::uint64_t>(129, 129);
	check<257, std::int64_t>(257, 513);
	check<257, int>(1025, 1025);
	check<257, int>(65, 1501);
	check<998244353, std::uint64_t>(513, 512);
	check<1000000007, int>(47, 73);
}
