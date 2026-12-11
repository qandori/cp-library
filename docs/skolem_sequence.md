---
title: Skolem Sequence
documentation_of: //construction/skolem_sequence.hpp
redirect_from:
- /sequence/skolem_sequence.hpp.html
library_category: construction
---

次数 $$n$$ の Skolem Sequence は長さ $$2n$$ の整数列です。$$1$$ 以上 $$n$$ 以下の各整数 $$k$$ がちょうど 2 回現れ、その 2 つの添字の差は $$k$$ です。$$n$$ が非負で、$$n \bmod 4$$ が $$0$$ または $$1$$ のときに構築できます。

```cpp
#include "lib/construction/skolem_sequence.hpp"
#include <cassert>

int main() {
	auto sequence = skolem_sequence(4);
	assert(sequence && sequence->size() == 8);
	assert(!skolem_sequence(3));
}
```

| 操作 | 内容・返り値 | 計算量 |
| --- | --- | --- |
| `skolem_sequence(n)` | 次数 `int n` を指定し、条件を満たす列を 1 つ `std::optional<std::vector<int>>` で返す | $$O(n)$$ |

既定引数はありません。返される列の添字は $$0$$ 以上 $$2n$$ 未満です。$$n=0$$ では値を持つ空のベクターを返します。$$n<0$$、または $$n \bmod 4$$ が $$2$$ か $$3$$ の場合は `std::nullopt` を返します。構築には長さ $$2n$$ の `std::vector<int>` を確保できることが必要です。

構成法は [Skolem (1957), On Certain Distributions of Integers in Pairs with Given Differences](https://doi.org/10.7146/math.scand.a-10490) の定理 2 によります。

構築の時間計算量は $$O(n)$$、返り値の使用空間は $$O(n)$$、返り値を除く追加の使用空間は $$O(1)$$ です。空列を返す場合と `std::nullopt` を返す場合は定数時間・定数空間です。
