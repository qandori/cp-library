---
title: 反転可能な Treap の分割・結合
documentation_of: //components/block_treap.hpp
library_category: components/data_structure
---

[Lazy Reversible Treap](lazy_reversible_treap.md) が使う内部部品です。複数の要素を葉にまとめ、葉の間に優先度を持たせます。順序で積が変わる場合には両方向の積を保持します。

現在の要素数を $$n$$、最大要素数を $$m$$ とします。通常版・軽量版ともに、構築と列の取り出しは $$O(n)$$、分割・結合・区間操作は期待 $$O(\log n)$$、最悪 $$O(n)$$ 時間です。領域の拡張は償却評価です。全体の積は $$O(1)$$ 時間で取得できます。空間は $$O(m)$$ で、大きな容量を予約した場合はその容量分を含みます。
