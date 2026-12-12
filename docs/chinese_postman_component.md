---
title: 中国人郵便配達問題の共通部品
documentation_of: //components/chinese_postman.hpp
library_category: components/graph
---

[無向版](undirected_chinese_postman.md)と[有向版](directed_chinese_postman.md)が共有する内部部品です。元の辺を追加順に保持し、各辺の通過回数から Euler 閉路を構成して元の辺 ID の列を復元します。巡回路が必要な場合は各公開ライブラリの `solve_tour` を使います。

頂点数を $$n$$、元の辺数を $$m$$、巡回路で通過する辺数を $$L$$ とします。辺の保持空間は $$O(m)$$、辺の追加は償却 $$O(1)$$ 時間です。辺の端点または初期通過回数を返す処理は $$O(m)$$ 時間・追加空間です。巡回路の復元は $$O(n+m+L)$$ 時間、返り値を除く追加空間は $$O(n+m)$$、返り値は $$O(L)$$ 空間です。元の辺が 0 本の場合は $$O(1)$$ 時間・追加空間です。
