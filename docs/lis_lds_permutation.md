---
title: LIS・LDS の長さを指定する順列
documentation_of: //construction/lis_lds_permutation.hpp
redirect_from:
- /sequence/lis_lds_permutation.hpp.html
library_category: construction
---

長さ $$n$$、狭義の最長増加部分列（LIS）の長さ $$a$$、狭義の最長減少部分列（LDS）の長さ $$b$$ を指定して順列を 1 つ構築します。

```cpp
#include "lib/construction/lis_lds_permutation.hpp"
#include <cassert>

int main() {
	const auto p = lis_lds_permutation(7, 3, 3);
	const std::vector<int> expected{2, 1, 0, 5, 4, 3, 6};
	assert(p && *p == expected);
	assert(!lis_lds_permutation(7, 2, 3));
}
```

| 操作 | 内容・返り値 | 計算量 |
| --- | --- | --- |
| `lis_lds_permutation(n, lis_size, lds_size)` | 要素数 $$n$$、LIS 長 $$a$$、LDS 長 $$b$$ の順に `int` で受け取り、条件を満たす順列を `std::optional<std::vector<int>>` で返す | $$O(n)$$ |

既定引数はありません。添字と値の範囲はともに $$[0,n)$$ です。$$n=a=b=0$$ では空列を返します。非空の場合に構築できる条件は、$$n,a,b$$ がすべて正で $$a+b-1\le n\le ab$$ となることです。条件を満たさない入力では `std::nullopt` を返します。

各ブロック内では連続する値を降順に並べ、後のブロックほど大きい値を使います。増加部分列は各ブロックから高々 1 個取れ、減少部分列は 1 ブロック内に収まります。従って、ブロック数を $$a$$、最大ブロック長を $$b$$ にすると指定を満たします。

条件の下限は、増加部分列と減少部分列が高々 1 要素しか共有できないことから従います。上限は、各位置で終わる最長増加部分列の長さが同じ要素を集めると減少部分列になることから従います。そのようなグループは高々 $$a$$ 個で、各グループの長さは高々 $$b$$ です。

構築の時間計算量は $$O(n)$$、返り値の使用空間は $$O(n)$$、返り値を除く追加の使用空間は $$O(1)$$ です。空列または `std::nullopt` を返す場合は、定数時間・定数空間です。
