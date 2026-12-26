---
title: 引数の個数が異なるクエリの一括入力
documentation_of: //components/fast_io_queries.hpp
library_category: components/util
---

先頭の整数で種類が決まり、種類によって引数の個数が変わるクエリを入力順に処理します。各整数は `std::uint32_t` の範囲とします。

```cpp
#include "lib/components/fast_io_queries.hpp"

int main() {
	FastInput input("0 12 34\n1 7\n");
	unsigned sum = 0;
	read_unsigned_queries<2, 3>(input, 2, [](unsigned type) {
		return type == 0 ? 3u : 2u;
	}, [&](const unsigned *p) {
		sum += p[1];
		if (p[0] == 0) sum += p[2];
	});
	return sum == 53 ? 0 : 1;
}
```

`read_unsigned_queries<Min, Max>(FastInput& input, size_t count, arity, emit)` は空白で区切ったクエリを `count` 件読みます。先頭の整数 `type` に対し、`arity(type)` は種類を表す整数自身を含めた個数を毎回同じ値で返してください。`Min` と `Max` はそれぞれ個数の下限・上限を表すコンパイル時定数で、$$1\le Min\le Max$$ を満たす必要があります。

`fast_io_detail::read_short_queries(ResidueInput& input, size_t count, arity, emit)` は [剰余列の入力部品](fast_io_residue_input.md) を使って、1 行に 1 件ずつ並んだ短いクエリを読みます。各行は種類を表す 1 桁の整数と、0 個から 2 個の 9 桁以下の非負整数からなり、区切りは半角スペース 1 個、行末は LF とします。符号や行末の空白は含めません。`arity` は種類自身を含む個数を返します。

どちらも返り値は `void` です。指定件数の有効な入力が必要で、0 件の場合はコールバックを呼びません。`emit(const std::uint32_t* p)` には先頭を `p[0]` として 1 件分を渡します。配列は呼び出し中だけ有効です。`emit` や `arity` の中で同じ入力を読み進めないでください。

読み取るバイト数を $$B$$ とします。通常版・軽量版ともに、整数の個数判定を定数時間として、時間は $$O(B)$$ と `emit` の処理時間の合計です。入力元を除く作業空間は一般のクエリでは $$O(Max)$$、短いクエリでは $$O(1)$$ です。
