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

入力の要素数を $$Q$$、[定数表](factorial_mod_batch_table.md)の基準点の間隔の上限を $$B$$ とします。同梱の表では $$B=5088$$ です。

| 操作 | 内容・返り値 | 時間計算量 | 追加空間 |
| --- | --- | --- | --- |
| `factorial_mod_batch(a)` | 入力順に余りを格納した `std::vector<std::uint32_t>` を返す | $$O(Q(B+\log p))$$ | 返り値を含めて $$O(Q+B)$$ |

引数は `std::vector<std::uint32_t>` で、既定値はありません。値渡しのため、変数をそのまま渡すと元の列は変わりません。元の列が不要なら `<utility>` を include して `std::move(a)` を渡すと、領域を再利用できます。返り値の長さは $$Q$$ で、$$0\le i<Q$$ について要素 `i` は `a[i]` の階乗の余りです。空入力なら空の列を返し、重複する要素もそれぞれの位置に結果を返します。32 bit 符号なし整数の全域を受け付け、$$0!$$ は 1、$$p$$ 以上の値の階乗の余りは 0 です。

単発の計算には [factorial_mod](factorial_mod.md)、実行時に法を指定する場合は [FactorialMod](factorial_mod_query.md) を使えます。

基準点の階乗から最大 $$B$$ 個の整数の積で補正します。時間は最悪 $$O(Q(B+\log p))$$、返り値を含む追加空間は $$O(Q+B)$$ です。定数表と係数、復元した値の保持には合計 $$O(p/B+B)$$ の空間を使います。

同梱の表で AVX2 版を使うとき、初めて 8192 要素以上を渡した呼び出しで、全基準点の値を $$O(p/B)$$ 時間で復元して共有します。この処理は $$Q\ge 8192$$ のときだけ行い、所要時間は上記の上界に含まれます。短い列、AVX2 を使わない環境、等間隔の表では全体の復元は不要です。
