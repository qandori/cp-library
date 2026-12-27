#include "test/fixtures/scc_io.hpp"
#include <cstdlib>
#include <sstream>
#include <string>

#if CP_GCC_LINUX64
static void require(bool ok) {
	if (!ok) std::abort();
}

static void check(const std::string &text, bool fast) {
	int in[2], out[2];
	require(pipe(in) == 0 && pipe(out) == 0);
	require(write(in[1], text.data(), text.size()) == ssize_t(text.size()));
	close(in[1]);
	int input = dup(0), output = dup(1);
	require(input >= 0 && output >= 0 && dup2(in[0], 0) == 0 && dup2(out[1], 1) == 1);
	close(in[0]);
	close(out[1]);
	std::string data;
	bool used_fallback = false;
	require(scc_io::run([&](const std::string &input) {
		used_fallback = true;
		data = input;
	}));
	require(used_fallback == !fast);
	require(dup2(input, 0) == 0 && dup2(output, 1) == 1);
	close(input);
	close(output);
	char buf[4096];
	auto size = read(out[0], buf, sizeof buf);
	close(out[0]);
	if (!fast) {
		require(!size && data == text);
		return;
	}
	require(size > 0);
	std::istringstream result(std::string(buf, size));
	int count;
	require(result >> count && count == 128);
	for (int i = 0; i < count; ++i) {
		int n, v;
		require(result >> n >> v && n == 1 && v == i);
	}
	require((result >> std::ws).eof());
}
#endif

int main() {
#if CP_GCC_LINUX64
	if (!scc_io::supported(1, 1) || !__builtin_cpu_supports("bmi") || !__builtin_cpu_supports("bmi2") ||
	    !__builtin_cpu_supports("lzcnt"))
		return 0;
	std::string text = "128 127\n";
	for (int i = 1; i < 128; ++i) text += std::to_string(i - 1) + " " + std::to_string(i) + "\n";
	for (std::size_t cut = 0; cut <= text.size(); ++cut) {
		const char *p = text.data();
		unsigned count = 0;
		require(scc_io::separators(p, p + cut, count));
		require(scc_io::separators(p + cut, p + text.size(), count));
		require(count == 256);
	}
	check(text, true);
	check(text.substr(0, text.size() - 1), false);
	check("2 1\r\n0 1\r\n", false);
	check("2 0\n", false);
#endif
}
