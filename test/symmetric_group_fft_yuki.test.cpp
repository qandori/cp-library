#define PROBLEM "https://yukicoder.me/problems/no/3869"
#include "components/fast_io.hpp"
#include "components/symmetric_group_fft.hpp"
#include "math/matrix.hpp"
#include "math/mint.hpp"
#include <algorithm>
#include <vector>

int main() {
	FastInput in;
	FastOutput out;
	int n = 0;
	in.read(n);
	SymmetricGroupFFT<> fft(n);
	std::vector<mint> laplacian(fft.size());
	mint degree = 0;
	for (auto &x : laplacian) {
		int weight = 0;
		in.read(weight);
		degree += weight;
		x = -mint(weight);
	}
	laplacian[0] = degree;
	auto transformed = fft.forward(laplacian);
	mint answer = 1;
	for (const auto &block : fft.blocks()) {
		if (block.partition.size() == 1) continue;
		int d = block.dimension;
		Matrix<mint> matrix(d);
		std::copy_n(transformed.data() + block.offset, d * d, matrix.data());
		answer *= matrix.det().pow(d);
	}
	out.println((answer / fft.size()).val());
}
