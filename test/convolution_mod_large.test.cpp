#define PROBLEM "https://judge.yosupo.jp/problem/convolution_mod_large"
#include "../convolution/convolution_large.hpp"
#include "../components/fast_io_residue_input.hpp"
#include "../components/fast_io_residues.hpp"
#include "fixtures/convolution_large_io.hpp"

int main() {
#if CP_GCC_LINUX64
	if (convolution_large_io::run()) return 0;
#endif
	std::vector<std::uint32_t> a, b;
	{
		fast_io_detail::ResidueInput input;
		int n = 0, m = 0;
		input.read(n);
		input.read(m);
		a.resize(n);
		b.resize(m);
		read_unsigned(input, a);
		read_unsigned(input, b);
	}
	FastOutput output;
	fast_io_detail::write_residues(output, convolution_large(a, b));
}
