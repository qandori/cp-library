---
title: Gray Code
documentation_of: //construction/gray_code.hpp
redirect_from:
- /sequence/gray_code.hpp.html
library_category: construction
---

反射 Gray Code では、$$0$$ 以上 $$2^b$$ 未満の整数を 1 回ずつ並べます。$$b \ge 1$$ なら、隣接要素と巡回時の末尾・先頭は 1 ビットだけ異なります。添字は 0 始まりです。

```cpp
#include "lib/construction/gray_code.hpp"
#include <cassert>

int main() {
	const std::vector<std::uint64_t> expected{0, 1, 3, 2, 6, 7, 5, 4};
	assert(gray_code_sequence(3) == expected);
	static_assert(gray_code(4) == 6);
	static_assert(inverse_gray_code(6) == 4);
}
```

| 操作 | 内容・返り値 | 計算量 |
| --- | --- | --- |
| `gray_code(index)` | 添字 `std::uint64_t index` にある符号を `std::uint64_t` で返す | $$O(1)$$ |
| `inverse_gray_code(code)` | 符号 `std::uint64_t code` の添字を `std::uint64_t` で返す | $$O(1)$$ |
| `gray_code_sequence(bits)` | ビット数 `int bits` を指定し、全 $$2^b$$ 個の符号を順に `std::vector<std::uint64_t>` で返す | $$O(2^b)$$ |

既定引数はありません。$$b$$ ビットの列における添字と符号の範囲は $$[0,2^b)$$ です。個別の変換・逆変換は 64 ビット全域で使えます。$$b=0$$ の列は `{0}` です。列を生成する場合、負のビット数には `std::invalid_argument` を、要素数がコンテナの上限を超える場合には `std::length_error` を送出します。

個別の変換・逆変換は 64 ビット固定で、時間計算量・追加の使用空間ともに $$O(1)$$ です。列の生成にかかる時間計算量と返り値の使用空間は $$O(2^b)$$、返り値を除く追加の使用空間は $$O(1)$$ です。
