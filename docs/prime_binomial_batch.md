---
title: 素数を法とする二項係数の一括計算
documentation_of: //math/prime_binomial_batch.hpp
library_category: math/combinatorics
---

素数 $$p$$ と上限 $$N<p$$ を決めておき、複数の組 $$(n,k)$$ について $$\displaystyle\binom{n}{k}\bmod p$$ を入力順に返します。同じ前計算を繰り返し利用できます。

```cpp
#include "lib/math/prime_binomial_batch.hpp"
#include <cassert>
#include <cstdint>
#include <utility>
#include <vector>

int main() {
	using U = std::uint32_t;
	PrimeBinomialBatch choose(7, 6);
	std::vector<std::pair<U, U>> queries = { {5, 2}, {4, 5}, {0, 0}, {5, 2} };
	assert((choose.comb(queries) == std::vector<U>{3, 0, 1, 3}));
}
```

整数型 `U` は `std::uint32_t`、一度に渡す組の数を $$Q$$ とします。引数に既定値はありません。

| 操作 | 内容・返り値 | 時間計算量 | 使用空間 |
| --- | --- | --- | --- |
| `PrimeBinomialBatch(U prime, U max_n)` | 法 $$p=\texttt{prime}$$ と上限 $$N=\texttt{max\_n}$$ で前計算する | $$O(N+\log p)$$ | 保持する表が $$O(N)$$ |
| `comb(queries) const` | 各組に対する余りを `std::vector<U>` で返す | $$O(Q)$$ | 返り値を含めて $$O(Q)$$ |

`prime` は素数を指定します。素数判定は行いません。$$p<2$$ または $$N\ge p$$ なら `std::invalid_argument` を送出します。

`queries` は `std::span<const std::pair<U, U>>` です。要素の順序は `first` が $$n$$、`second` が $$k$$ です。$$0\le n\le N$$ とし、上限を超える $$n$$ があれば $$k$$ にかかわらず `std::out_of_range` を送出します。$$k>n$$ なら 0、$$k=0$$ または $$k=n$$ なら 1 です。返り値の長さは $$Q$$、各要素は $$[0,p)$$ の整数です。空入力なら空の列になり、重複した組には各位置で同じ結果が入ります。

1 組ずつ求める場合には [comb](comb.md)、合成数を法とする場合には [BinomialMod](binomial_mod.md) が使えます。

前計算は $$O(N+\log p)$$ 時間、各オブジェクトの表は $$O(N)$$ 空間です。`comb` では固定幅の法に対して、各要素を定数回処理します。一括で逆元を求める場合もべき乗の反復は 32 回以内で、全体で $$O(Q)$$ 時間、作業領域と返り値を合わせて $$O(Q)$$ 空間です。
