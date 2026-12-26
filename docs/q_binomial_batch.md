---
title: q 二項係数の一括計算（素数 mod）
documentation_of: //math/q_binomial_batch.hpp
library_category: math/combinatorics
---

素数 $$p$$ と整数 $$0\le q<p$$ を固定して、複数の組 $$(n,k)$$ に対する $$q$$ 二項係数を入力順に求めます。$$0\le k\le n$$ では $$\displaystyle\prod_{i=1}^{k}\frac{1-X^{n-k+i}}{1-X^i}$$ を多項式に直してから $$X=q$$ を代入し、$$p$$ で割った余りを返します。分母が 0 になる場合も扱えます。

```cpp
#include "lib/math/q_binomial_batch.hpp"
#include <cassert>
#include <cstdint>
#include <utility>
#include <vector>

int main() {
	using U = std::uint32_t;
	QBinomialBatch choose(7, 2, 6);
	std::vector<std::pair<U, U>> queries = { {4, 2}, {6, 3}, {0, 0}, {3, 4} };
	assert((choose.comb(queries) == std::vector<U>{0, 2, 1, 0}));
}
```

`U` は `std::uint32_t`、$$N$$ は $$n$$ の上限、$$Q$$ は一度に渡す組の数です。$$q\ne 0$$ のとき、$$d$$ を $$p$$ を法とする $$q$$ の乗法位数とし、$$A=\min(N,d-1)$$、$$B=\lfloor N/d\rfloor$$ とします。引数に既定値はありません。

| 操作 | 内容・返り値 | 時間計算量 | 使用空間 |
| --- | --- | --- | --- |
| `QBinomialBatch(U prime, U q, U max_n)` | 法 $$p=\texttt{prime}$$、代入する値 $$q$$、上限 $$N=\texttt{max\_n}$$ で前計算する | $$q\ne 0$$ なら $$O(A+B+\log p)$$、$$q=0$$ なら $$O(1)$$ | $$q\ne 0$$ なら $$O(A+B)$$、$$q=0$$ なら $$O(1)$$ |
| `comb(queries) const` | 余りの列を `std::vector<U>` で返す | $$O(Q)$$ | 返り値を含めて $$O(Q)$$ |

`prime` は素数を指定します。素数判定は行いません。$$p<2$$、$$q\ge p$$、$$N\ge p$$ のいずれかを満たすと `std::invalid_argument` を送出します。

`queries` は `std::span<const std::pair<U, U>>` です。各組は $$n,k$$ の順で、$$0\le n\le N$$ とします。上限を超える $$n$$ があれば $$k$$ にかかわらず `std::out_of_range` を送出します。$$k>n$$ なら 0、$$k=0$$ または $$k=n$$ なら 1 です。$$k\le n$$ で $$q=0$$ なら常に 1、$$q=1$$ なら通常の二項係数です。返り値は長さ $$Q$$ で各要素は $$[0,p)$$ に入ります。空入力なら空の列を返し、重複した組の結果は各位置に入ります。

同じオブジェクトで `comb` を繰り返し呼べます。1 組ずつ求める場合や $$N\ge p$$ の場合は [QBinomialMod](q_binomial_mod.md) を使えます。

$$q\ne 0$$ のとき、$$q$$ 二項係数用に $$A$$ まで、通常の二項係数用に $$B$$ までの表を用意します。前計算は $$O(A+B+\log p)$$ 時間、各オブジェクトの保持空間は $$O(A+B)$$ です。$$q=0$$ のときは表を持たず、構築は $$O(1)$$ 時間・空間です。どの場合も固定幅の法に対して `comb` は $$O(Q)$$ 時間・追加空間です。逆元を一括で求める場合もべき乗の反復は 32 回以内です。
