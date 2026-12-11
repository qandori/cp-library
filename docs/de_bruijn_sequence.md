---
title: De Bruijn Sequence
documentation_of: //construction/de_bruijn_sequence.hpp
redirect_from:
- /sequence/de_bruijn_sequence.hpp.html
library_category: construction
---

$$q$$ 種類の記号からなる長さ $$k$$ の列が、すべてちょうど 1 回ずつ連続区間として現れる巡回列を構築します。巡回列の長さは $$q^k$$ です。

```cpp
#include "lib/construction/de_bruijn_sequence.hpp"
#include <cassert>

int main() {
	const auto sequence = de_bruijn_sequence(2, 3);
	const std::vector<int> expected{0, 0, 0, 1, 0, 1, 1, 1};
	assert(sequence == expected);
}
```

この巡回列を添字 0 から順に読むと、長さ 3 の区間は `000, 001, 010, 101, 011, 111, 110, 100` です。末尾を越えた添字は先頭へ折り返します。

| 操作 | 内容・返り値 | 計算量 |
| --- | --- | --- |
| `de_bruijn_sequence(alphabet_size, order)` | 記号数 $$q$$ と区間長 $$k$$ をこの順に `int` で指定し、巡回列を `std::vector<int>` で返す | $$O(q^k)$$ |

既定引数はありません。記号は $$[0,q)$$ の整数で、返される列の添字は $$[0,q^k)$$ です。$$q=1$$ なら `{0}`、$$k=1$$ なら `{0, 1, ..., q-1}` を返します。$$q\le0$$ または $$k\le0$$ では `std::invalid_argument`、必要な要素数が `std::vector<int>` の上限を超える場合は `std::length_error` を送出します。

構成には、長さが $$k$$ の約数である Lyndon 語を辞書順に連結する方法を用います。[De Bruijn Sequence の連結による構成](https://debruijnsequence.org/db/concat)

構築の時間計算量と返り値の使用空間は $$O(q^k)$$、返り値を除く追加の使用空間は $$O(k)$$ です。$$q=1$$ の場合は定数時間・定数空間です。
