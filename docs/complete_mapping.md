---
title: Complete Mapping
documentation_of: //construction/complete_mapping.hpp
redirect_from:
- /sequence/complete_mapping.hpp.html
library_category: construction
---

法 $$n$$ の剰余類上で、$$p_i$$ と $$(i+p_i)\bmod n$$ がどちらも $$0,\ldots,n-1$$ の順列になるような列 $$p$$ を構築します。

```cpp
#include "lib/construction/complete_mapping.hpp"
#include <cassert>

int main() {
	const auto p = complete_mapping(5);
	assert(p && p->size() == 5);
	const std::vector<int> expected{0, 2, 4, 1, 3};
	for (int i = 0; i < 5; ++i) assert((i + (*p)[i]) % 5 == expected[i]);
	assert(!complete_mapping(4));
}
```

| 操作 | 内容・返り値 | 計算量 |
| --- | --- | --- |
| `complete_mapping(n)` | 法 `int n` を指定し、条件を満たす順列を 1 つ `std::optional<std::vector<int>>` で返す | $$O(n)$$ |

既定引数はありません。$$n$$ が正の奇数なら、長さ $$n$$ の順列を返します。添字と値はともに $$[0,n)$$ です。$$n=1$$ では `{0}` を返します。偶数または $$n\le0$$ の場合は `std::nullopt` を返します。

奇数の場合は $$p_i=i$$ とすると、$$2i\bmod n$$ が順列になります。偶数の場合、$$i+p_i$$ の総和は $$n(n-1)$$ なので法 $$n$$ で $$0$$ です。一方、剰余和が順列なら、その総和は法 $$n$$ で $$n/2$$ になり、矛盾します。

構築の時間計算量は $$O(n)$$、返り値の使用空間は $$O(n)$$、返り値を除く追加の使用空間は $$O(1)$$ です。`std::nullopt` を返す場合は定数時間・定数空間です。
