---
title: 魔方陣
documentation_of: //construction/magic_square.hpp
redirect_from:
- /math/magic_square.hpp.html
library_category: construction
---

$$1$$ から $$n^2$$ までの整数を 1 回ずつ使い、すべての行・列と、両隅を結ぶ 2 本の対角線の和が等しい $$n\times n$$ の行列を構築します。各和は $$n(n^2+1)/2$$ です。

```cpp
#include "lib/construction/magic_square.hpp"
#include <cassert>

int main() {
	const auto square = magic_square(3);
	const std::vector<std::vector<std::int64_t>> expected{
		{8, 1, 6},
		{3, 5, 7},
		{4, 9, 2}
	};
	assert(square && *square == expected);
	assert(!magic_square(2));
}
```

| 操作 | 内容・返り値 | 計算量 |
| --- | --- | --- |
| `magic_square(n)` | 一辺の長さ `int n` を指定し、条件を満たす行列を 1 つ `std::optional<std::vector<std::vector<std::int64_t>>>` で返す | $$O(n^2)$$ |

既定引数はありません。行と列の添字はともに $$[0,n)$$ です。$$n=1$$ では唯一の要素が $$1$$ の $$1\times 1$$ 行列を返します。$$n=2$$ または $$n\le 0$$ では `std::nullopt` を返します。$$n\ge3$$ の構築には、$$n^2$$ 個の要素を格納する領域が必要です。

奇数次には Siamese 法を使います。$$n$$ が 4 の倍数なら、連番を並べて各 $$4\times4$$ ブロックの対角線上で補数を取ります。$$n\equiv2\pmod4$$ なら Strachey 法を使います。[Magic Square](https://mathworld.wolfram.com/MagicSquare.html) · [Strachey 法](https://en.wikipedia.org/wiki/Strachey_method_for_magic_squares)

構築の時間計算量と返り値の使用空間は $$O(n^2)$$、返り値を除く追加の使用空間は $$O(1)$$ です。`std::nullopt` を返す場合は定数時間・定数空間です。
