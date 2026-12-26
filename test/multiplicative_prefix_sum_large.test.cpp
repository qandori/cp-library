#define PROBLEM "https://judge.yosupo.jp/problem/sum_of_multiplicative_function_large"
#define TIME_LIMIT 30
#include "math/multiplicative_prefix_sum.hpp"
#include "components/fast_io.hpp"
#include "test/fixtures/multiplicative_prefix_sum_types.hpp"

int main() {
	using M = MultiplicativeSumModint<469762049>;
	FastInput input;
	FastOutput output;
	int t = 0;
	input.read(t);
	while (t--) {
		std::uint64_t n = 0;
		unsigned a = 0, b = 0;
		input.read(n), input.read(a), input.read(b);
		auto answer = MultiplicativePrefixSum<M>::sum_linear(n, M(a), M(b),
			[a, b](std::uint64_t p, unsigned e, std::uint64_t) { return M(a) * M(e) + M(b) * M(p); });
		output.println(answer.val());
	}
}
