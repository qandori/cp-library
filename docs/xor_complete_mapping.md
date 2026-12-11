---
title: XOR Complete Mapping
documentation_of: //construction/xor_complete_mapping.hpp
redirect_from:
- /sequence/xor_complete_mapping.hpp.html
library_category: construction
---

$$n$$ が正の 2 冪のとき、$$p_i$$ と $$p_i\mathbin{\mathtt{xor}}i$$ がどちらも $$0,\ldots,n-1$$ の順列になるような列 $$p$$ を構築します。

```cpp
#include "lib/construction/xor_complete_mapping.hpp"
#include <cassert>

int main() {
	const auto p = xor_complete_mapping(4);
	const std::vector<int> expected{0, 2, 3, 1};
	assert(p && *p == expected);
	assert(!xor_complete_mapping(2));
}
```

| 操作 | 内容・返り値 | 計算量 |
| --- | --- | --- |
| `xor_complete_mapping(n)` | 要素数 `int n` を指定し、条件を満たす順列を 1 つ `std::optional<std::vector<int>>` で返す | $$O(n)$$ |

既定引数はありません。返される列の長さは $$n$$ で、添字と値はともに $$[0,n)$$ です。$$n=1$$ では `{0}` を返します。$$n=2$$、または $$n$$ が正の 2 冪でない場合は `std::nullopt` を返します。$$n=2$$ では、どちらの順列を選んでも 2 つの XOR の値が等しくなります。

$$n=2^k$$、$$k\ge2$$ のとき、$$i$$ を 1 ビット左シフトして下位 $$k$$ ビットを取り、元の最上位ビットが 1 なら下位 2 ビットを反転します。得られる $$p_i$$ の最下位ビットから元の最上位ビットが分かるので、$$p_i$$ から $$i$$ を一意に復元できます。$$i\mapsto p_i\mathbin{\mathtt{xor}}i$$ もビットごとの XOR に関して線形です。$$p_i=i$$ なら、最下位ビットは元の最上位ビットと等しく、下位 2 番目のビットは 0 になります。それより上のビットも直下のビットと等しいので、すべて 0 です。従って $$p_i\mathbin{\mathtt{xor}}i=0$$ となるのは $$i=0$$ のみで、この写像も全単射です。

構築の時間計算量は $$O(n)$$、返り値の使用空間は $$O(n)$$、返り値を除く追加の使用空間は $$O(1)$$ です。`std::nullopt` を返す場合は定数時間・定数空間です。
