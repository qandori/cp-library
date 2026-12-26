#include <charconv>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <string_view>

int main(int argc, char **argv) {
	constexpr unsigned p = 998244353;
	unsigned stride = 8704;
	if (argc > 3) throw std::invalid_argument("usage: generate_factorial_mod_batch [stride [bundle.cpp]]");
	if (argc > 1) {
		std::string_view arg = argv[1];
		auto [end, ec] = std::from_chars(arg.data(), arg.data() + arg.size(), stride);
		if (ec != std::errc{} || end != arg.data() + arg.size() || stride < 1792 || stride > 16384 || stride % 16 ||
		    (p - 1) % (8 * stride))
			throw std::invalid_argument("invalid stride");
	}

	constexpr std::string_view start =
	    "namespace factorial_mod_batch_detail {\ninline constexpr unsigned stride = ";
	std::string suffix = "#endif\n";
	if (argc > 2) {
		std::ifstream in(argv[2]);
		if (!in) throw std::runtime_error("cannot read bundle");
		std::string text(std::istreambuf_iterator<char>{in}, {});
		auto pos = text.find(start);
		auto end = text.find(";\n}\n", pos);
		if (end == std::string::npos) throw std::runtime_error("table missing");
		std::cout << std::string_view(text).substr(0, pos);
		suffix = text.substr(end + 4);
	} else {
		std::cout << "#ifndef CP_FACTORIAL_MOD_BATCH_TABLE_HPP\n#define CP_FACTORIAL_MOD_BATCH_TABLE_HPP\n\n";
	}
	std::cout << start << stride << ";\nalignas(64) inline constexpr char packed[] =\n";
	std::uint64_t value = (std::uint64_t(1) << 32) % p;
	std::string line;
	const unsigned width = argc > 2 ? 60000 : 1600;
	for (unsigned k = 0, n = 0; k <= (p / 2) / stride; ++k) {
		while (n < k * stride) value = value * ++n % p;
		if (k & -k & (2u | 8u | 32u)) continue;
		for (unsigned j = 0; j < 30; j += 6) line += char(48 + ((value >> j) & 63));
		if (line.size() == width) {
			std::cout << "R\"(" << line << ")\"\n";
			line.clear();
		}
	}
	std::cout << "R\"(" << line << "000)\";\n}\n" << suffix;
}
