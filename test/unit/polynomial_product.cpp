#include "fps/polynomial_product.hpp"
#include "fps/fps.hpp"
#include "fps/fps_light.hpp"
#include <cassert>
#include <random>

template<class F>
F naive(const F &a, const F &b) {
	if (a.empty() || b.empty()) return {};
	F c(a.size() + b.size() - 1);
	for (std::size_t i = 0; i < a.size(); ++i)
		for (std::size_t j = 0; j < b.size(); ++j) c[i + j] += a[i] * b[j];
	return c;
}

template<class F>
void check() {
	using V = std::vector<F>;
	assert(polynomial_product(V{}) == F{1});
	assert(polynomial_product(V{{1}, {}, {2, 3}}).empty());
	assert(polynomial_product(V{{0, 0}, {1, 2}}) == F(3));
	assert(polynomial_product(V{{2}, {1, 1}, {1, 0, 1}}) == F({2, 2, 2, 2}));
	assert(polynomial_product(V{{0, 2, 0}, {3, 0}, {0, 4}}) == F({0, 0, 24, 0, 0}));
	std::mt19937 gen(842);
	for (int t = 0; t < 200; ++t) {
		V factors(gen() % 20);
		F want{1};
		for (auto &f : factors) {
			f.resize(1 + gen() % (t < 180 ? 8 : 90));
			for (auto &x : f) x = gen() % 5;
			want = naive(want, f);
		}
		auto copy = factors;
		assert(polynomial_product(factors) == want);
		assert(copy == factors);
	}
	V many(4096, F{1, 1});
	auto result = polynomial_product(std::move(many));
	assert(result.size() == 4097 && result[0] == 1);
	for (int i = 1; i <= 4096; ++i) assert(result[i] * i == result[i - 1] * (4097 - i));
}

int main() {
	check<fps>();
	check<light_fps>();
	using F = std::vector<long long>;
	std::vector<F> a{{1, 2}, {3, 4}, {0, -1}};
	assert(polynomial_product(a, naive<F>) == F({0, -3, -10, -8}));
	int calls = 0;
	std::vector<F> b(1000, F{0, 1});
	b.push_back(F{1, 2});
	auto c = polynomial_product(std::move(b), [&](const F &x, const F &y) {
		++calls;
		return naive(x, y);
	});
	assert(!calls && c.size() == 1002 && c[1000] == 1 && c[1001] == 2);
}
