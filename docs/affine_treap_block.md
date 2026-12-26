---
title: 区間アフィン変換と区間和を扱う Treap の葉
documentation_of: //components/affine_treap_block.hpp
library_category: components/data_structure
---

[AffineSumTreap](affine_sum_treap.md) の内部部品です。葉の中をさらに区切り、反転方向、区間和、未適用のアフィン変換を管理します。

葉に含まれる要素数を $$n$$ とします。通常版・軽量版ともに、葉の構築・列の取り出し・分割・結合・更新・区間和はそれぞれ最悪 $$O(n)$$ 時間、葉全体の和の取得は $$O(1)$$ 時間です。葉の大きさには固定の上限があります。使用空間は確保した要素数に比例します。
