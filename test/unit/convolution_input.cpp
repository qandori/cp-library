#include "test/fixtures/convolution_input.hpp"
#include "components/fps_workspace.hpp"
#include <algorithm>
#include <cassert>
#include <string>
#include <vector>

#if CP_GCC_LINUX64
template <bool Wide> static void check(unsigned n, unsigned m, bool wide, bool fixed) {
	std::vector<unsigned> x(n), y(m);
	std::string line;
	for (auto *v : {&x, &y}) {
		for (unsigned i = 0; i < v->size(); i++) {
			unsigned value = fixed ? 123456789 : (123456789u * i) % 998244353;
			if (wide && i == 17) value = 1000000006;
			if (wide && fixed && i == 18) value = 12345678;
			(*v)[i] = value;
			line += std::to_string(value);
			line += ' ';
		}
		line.back() = '\n';
	}
	auto a = fps_detail::allocate_fps_words(n), b = fps_detail::allocate_fps_words(m);
	const char *p = line.data(), *end = p + line.size();
	bool ok = convolution_io::Lines::decode_lines<Wide>(p, end, a.get(), b.get(), n, m);
	if (wide && fixed) {
		assert(!ok);
		return;
	}
	assert(ok);
	assert(std::equal(x.begin(), x.end(), a.get()));
	assert(std::equal(y.begin(), y.end(), b.get()));
}
#endif
int main() {
#if CP_GCC_LINUX64
	if (!__builtin_cpu_supports("avx2")) return 0;
	for (bool wide : {false, true})
		for (bool fixed : {false, true}) {
			check<true>(1031, 1024, wide, fixed);
			check<true>(4093, 97, wide, fixed);
			if (!wide) check<false>(1031, 1024, wide, fixed);
		}
#endif
}
