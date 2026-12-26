---
title: 素数上で一次式になる乗法的関数の和の内部処理
documentation_of: //components/multiplicative_linear_sum.hpp
library_category: components/math
---

[乗法的関数の累積和](../math/multiplicative_prefix_sum.hpp.html) の `sum_linear` で使う補助部品です。直接呼ぶ必要はありません。

上限を $$n$$ とします。素数上の値が一次式で表されるとき、素数の個数と和を利用して、乗法的関数の値を 1 から $$n$$ まで合計します。素数の 2 乗以上の冪に対する値はコールバックで指定します。

環の演算とコールバックを $$O(1)$$ として、時間計算量は $$\displaystyle O\!\left(\frac{n^{3/4}}{\log n}\right)$$、追加空間は $$\displaystyle O(\sqrt n)$$ です。呼び出し間で表を保持しません。
