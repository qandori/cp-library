---
title: 階乗の一括計算 mod 998244353
documentation_of: //math/factorial_mod_batch.hpp
library_category: math/combinatorics
---

法を $$p=998244353$$ とし、非負整数の列に対して各要素の階乗を $$p$$ で割った余りを返します。

```cpp
#include "lib/math/factorial_mod_batch.hpp"
#include <cassert>
#include <cstdint>
#include <vector>

int main() {
	std::vector<std::uint32_t> a = {5, 0, 998244352, 5, 998244353};
	auto f = factorial_mod_batch(a);
	assert((f == std::vector<std::uint32_t>{120, 1, 998244352, 120, 0}));
}
```

入力の要素数を $$Q$$、[定数表](factorial_mod_batch_table.md)の間隔を $$B$$ とします。同梱の表では $$B=14336$$ です。

| 操作 | 内容・返り値 | 時間計算量 | 追加空間 |
| --- | --- | --- | --- |
| `factorial_mod_batch(a)` | 入力順に余りを格納した `std::vector<std::uint32_t>` を返す | $$O(Q(B+\log p))$$ | 返り値を含めて $$O(Q+B)$$ |

引数は `std::vector<std::uint32_t>` で、既定値はありません。値渡しのため、変数をそのまま渡すと元の列は変わりません。元の列が不要なら `<utility>` を include して `std::move(a)` を渡すと、領域を再利用できます。返り値の長さは $$Q$$ で、$$0\le i<Q$$ について要素 `i` は `a[i]` の階乗の余りです。空入力なら空の列を返し、重複する要素もそれぞれの位置に結果を返します。32 bit 符号なし整数の全域を受け付け、$$0!$$ は 1、$$p$$ 以上の値の階乗の余りは 0 です。

単発の計算には [factorial_mod](factorial_mod.md)、実行時に法を指定する場合は [FactorialMod](factorial_mod_query.md) を使えます。

定数表の最寄りの項から最大 $$B/2$$ 個の整数の積で補正します。時間は最悪 $$O(Q(B+\log p))$$、返り値を含む追加空間は $$O(Q+B)$$ です。固定表と係数の保持には合計 $$O(p/B+B)$$ の空間を使い、実行時の前計算は不要です。
