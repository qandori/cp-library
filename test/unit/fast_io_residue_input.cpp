#include "components/fast_io_small.hpp"
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <span>
#include <string>
#include <vector>

static void require(bool value) { if (!value) std::abort(); }

static void check(const std::vector<unsigned> &values, std::size_t split, bool irregular = false) {
	std::string text = "#21\n";
	for (std::size_t i = 0; i < values.size(); ++i) {
		if (irregular && i == 20000) text += "\r\n\t 000000000000";
		text += std::to_string(values[i]) + " ";
	}
	text += "42";
	auto run = [&](FILE *file, bool small) {
		require(std::fseek(file, 1, SEEK_SET) == 0);
		fast_io_detail::ResidueInput input(file);
		unsigned x;
		require(input.read(x) && x == 21);
		std::vector<unsigned> actual(values.size(), 37);
		auto read = [&](std::span<unsigned> out) {
			if (small) fast_io_detail::SmallInput::read(input, out);
			else read_unsigned(input, out);
		};
		read(std::span(actual).first(split));
#if CP_GCC_LINUX64
		input.discard_read_pages();
		input.discard_read_pages();
#endif
		require(std::equal(actual.begin(), actual.begin() + split, values.begin()));
		if (split < actual.size()) require(actual[split] == 37);
		read(std::span(actual).subspan(split));
		require(actual == values);
		require(input.read(x) && x == 42 && !input.read(x));
	};
	FILE *file = std::tmpfile();
	require(file && std::fwrite(text.data(), 1, text.size(), file) == text.size());
	run(file, false);
	run(file, true);
	std::fclose(file);
#if defined(__linux__)
	file = fmemopen(text.data(), text.size(), "r");
	require(file);
	run(file, false);
	run(file, true);
	std::fclose(file);
#endif
}

int main() {
	std::vector<unsigned> values;
	for (unsigned i = 0; i < 17; ++i) values.push_back(i % 10);
	for (unsigned i = 0; i < 17; ++i) values.push_back(100000000 + i);
	for (unsigned i = 1000000000; i <= 1000000006; ++i) values.push_back(i);
	values.push_back(UINT32_MAX);
	for (int split : {0, 15, 16, 17, 42}) check(values, split);

	values.clear();
	const unsigned base[] = {1000000, 10000000, 100000000};
	for (int i = 0; i < 17000; ++i)
		for (int j = 0, code = i % 81; j < 4; ++j, code /= 3)
			values.push_back(base[code % 3] + 4 * i + j);
	values[777] = 0;
	values[12345] = 1000000006;
	values[32768] = UINT32_MAX;
	for (int split : {1023, 1024, 1025, 65537}) check(values, split);
	check(values, 65537, true);

	values.clear();
	for (unsigned i = 0; i < 729; ++i) {
		for (unsigned j = 0, code = i; j < 6; ++j, code /= 3)
			values.push_back(base[code % 3] + 6 * i + j);
		for (unsigned j = 0; j < 120; ++j) values.push_back(998244352 - 120 * i - j);
	}
	check(values, 6 * 729);
	for (unsigned length : base) {
		values.resize(10007);
		for (unsigned i = 0; i < values.size(); ++i) values[i] = i % 47 ? length + i : UINT32_MAX;
		check(values, 5197);
	}

	values.resize(70000);
	for (unsigned i = 0; i < values.size(); ++i) {
		unsigned scale = 1;
		for (unsigned j = 0; j < (i * 7 + i / 9) % 9; ++j) scale *= 10;
		values[i] = scale + i * 28791u % (9 * scale);
	}
	for (int split : {255, 256, 257, 32767, 65537}) check(values, split);
	values[937] = UINT32_MAX;
	values[32007] = 1000000006;
	check(values, 65537, true);
	for (unsigned i = 0; i < values.size(); ++i) values[i] = i < 2800 ? 998244352 - i : i % 10;
	values[25] = 12345678;
	check(values, 3072);

	for (unsigned i = 0; i < values.size(); ++i) {
		unsigned scale = 1, length = (i % 2 ? i / 14 : i / 2) % 7;
		while (length--) scale *= 10;
		values[i] = scale + (i * 83191) % (9 * scale);
	}
	for (int split : {0, 511, 512, 513, 32768, 65991}) check(values, split);
	check(values, 65537, true);
	values[34473] = UINT32_MAX;
	check(values, 65537);
}
