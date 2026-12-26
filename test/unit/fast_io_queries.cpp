#include "components/fast_io_queries.hpp"
#include <array>
#include <cassert>
#include <cstdio>
#include <random>
#include <string>
#include <vector>

static void varied(std::size_t n) {
	std::mt19937 rng(294892);
	std::vector<std::array<unsigned, 5>> rows(n);
	std::string text;
	auto fields = [](unsigned type) { return 2 + type % 4; };
	for (auto &row : rows) {
		row[0] = rng();
		for (unsigned j = 1; j < fields(row[0]); ++j) row[j] = rng();
		for (unsigned j = 0; j < fields(row[0]); ++j) {
			text += std::to_string(row[j]);
			text += j + 1 == fields(row[0]) ? "\n" : " ";
		}
	}
	text += "123";
	for (int pass = 0; pass < 2; ++pass) {
		FastInput in(text);
		std::size_t index = 0;
		read_unsigned_queries<2, 5>(in, n, fields, [&](const unsigned *p) {
			for (unsigned i = 0; i < fields(*p); ++i) assert(p[i] == rows[index][i]);
			++index;
		});
		unsigned tail = 0;
		assert(index == n && in.read(tail) && tail == 123);
		if (!pass) for (auto &c : text) if (c == ' ') c = '\t';
	}
}

static void short_rows(std::size_t n) {
	auto fields = [](unsigned type) { return type % 3 + 1; };
	std::vector<std::array<unsigned, 3>> rows(n);
	std::string text;
	std::mt19937 rng(2045126);
	for (std::size_t i = 0; i < n; ++i) {
		auto &row = rows[i];
		row[0] = i < 81 ? 2 : rng() % 10;
		for (unsigned j = 1; j < fields(row[0]); ++j) {
			unsigned x = i < 81 ? 1 : rng() % 1000000000;
			if (i < 81) for (unsigned k = 0; k < (j == 1 ? i % 9 : i / 9); ++k) x = 10 * x + 2;
			row[j] = x;
		}
		for (unsigned j = 0; j < fields(row[0]); ++j) {
			text += std::to_string(row[j]);
			text += j + 1 == fields(row[0]) ? '\n' : ' ';
		}
	}
	text += "8765\n";
	FILE *f = std::tmpfile();
	assert(f);
	std::fwrite(text.data(), 1, text.size(), f);
	std::rewind(f);
	{
		fast_io_detail::ResidueInput input(f);
		std::size_t index = 0;
		auto check = [&](const unsigned *record) {
			for (unsigned j = 0; j < fields(record[0]); ++j) assert(record[j] == rows[index][j]);
			++index;
		};
		fast_io_detail::read_short_queries(input, n / 2, fields, check);
		fast_io_detail::read_short_queries(input, n - n / 2, fields, check);
		unsigned tail = 0;
		assert(index == n && input.read(tail) && tail == 8765);
	}
	std::fclose(f);
}

int main() {
	for (int n : {0, 1, 2, 63, 64, 255, 256, 257, 4096, 32001}) {
		varied(n);
		short_rows(n);
	}
}
