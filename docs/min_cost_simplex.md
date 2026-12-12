---
title: 最小費用流の Network Simplex
documentation_of: //components/min_cost_simplex.hpp
library_category: components/graph
---

[最小費用流](min_cost_flow.md)の内部部品です。通常は `MinCostFlow` を使います。

[最小費用 b-flow](min_cost_b_flow.md) で固定された需給を扱う場合は、以下の `NetworkSimplex` を使います。

$$N$$ は頂点数、$$M$$ は辺数、$$B$$ は作業上限です。

| 操作 | 内容・返り値 | 計算量 |
| --- | --- | --- |
| `flow_detail::NetworkSimplex<Cap,Price>(n,m,budget)` | 頂点数・辺数・作業上限を指定して構築 | 時間・空間 $$O(N+M)$$ |
| `circulation(input,balance,result)` | 構築直後に 1 回だけ呼ぶ。上下限・費用付きの辺と各頂点の「出る流量 − 入る流量」を受け取り、最適な流量・費用・ポテンシャルを格納できた場合に `true` を返す | 時間 $$O(N+M+B)$$、追加空間 $$O(N+M)$$ |
| `flow_detail::simplex_flow<Cap,Cost,Total>(graph,costs,s,t,limit,budget=0)` | 残余グラフに追加した流量・費用を `optional<pair<Cap,Total>>` で返す。作業上限を超えたらグラフを変えず `nullopt` | 時間 $$O(N+M+B)$$、追加空間 $$O(N+M)$$ |

`circulation` の `false` は作業上限や数値範囲の制限でも返るため、実行可能性の判定には使えません。

`simplex_flow` は `graph.build()` を済ませ、`costs` には残余辺ごとの単位費用を指定します。正辺・逆辺の費用は互いに符号反転し、残余グラフに負閉路がないことが必要です。容量・流量上限は非負とし、`s != t` としてください。

`budget=0` はグラフの大きさに応じた上限を選びます。`nullopt` の場合は呼び出し側で[容量スケーリング](min_cost_circulation.md)などに切り替えて解を求めます。
