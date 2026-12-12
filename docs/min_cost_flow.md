---
title: 最小費用流
documentation_of: //flow/min_cost_flow.hpp
redirect_from:
- /graph/min_cost_flow.hpp.html
- /lightweight/graph/min_cost_flow.hpp.html
- /graph/flow/min_cost_flow.hpp.html
- /lightweight/graph/flow/min_cost_flow.hpp.html
library_category: flow
---

容量と単位費用を持つ有向グラフで、指定した始点から終点へ流す量と、その最小費用を求めます。`flow(s,t,limit)` は `limit` 以下で可能な最大の追加流量と、その最小費用を返します。辺に下限を付ける場合や、頂点ごとに出る量と入る量の差を指定する場合は [MinCostBFlow](min_cost_b_flow.md) を使います。

```cpp
#include "lib/flow/min_cost_flow.hpp"
#include <cassert>

int main() {
	MinCostFlow<> graph(3);
	graph.add_edge(0, 1, 5, -2);
	graph.add_edge(1, 2, 3, 7);
	auto [flow, cost] = graph.flow(0, 2, 2);
	assert(flow == 2 && cost == 10);
	auto [next, extra_cost] = graph.flow(0, 2, 2);
	assert(next == 1 && extra_cost == 5);
	assert(graph.get_edge(0).flow == 3);

	graph.reset_flow();
	assert(graph.get_edge(0).flow == 0);
}
```

整数容量で単位費用を小数にする場合は、`MinCostFlow<Cap,Cost>` の第 2 型引数に浮動小数点型を指定します。

```cpp
#include "lib/flow/min_cost_flow.hpp"
#include <cassert>

int main() {
	MinCostFlow<int, double> graph(3);
	int edge = graph.add_edge(0, 1, 3, 0.25);
	graph.add_edge(1, 2, 3, 1.5);
	auto [flow, cost] = graph.flow(0, 2, 2);
	assert(flow == 2 && cost == 3.5);
	assert(graph.get_edge(edge).flow == 2);
}
```

残余グラフでは、容量 `cap` の辺に流量 `f` があると、元の向きにはさらに `cap - f`、逆向きには取り消すために `f` だけ流せます。元の辺の単位費用が `c` なら、逆向きの辺の単位費用は `-c` です。

`potentials()` は各頂点のポテンシャル `p[v]` を返します。辺 `u -> v` の単位費用 `c` は `c + p[u] - p[v]` で補正します。残余容量が正の全ての辺でこの値が非負になるように選ぶと、負の費用の辺があっても Dijkstra 法を使えます。

表の $$N$$ は頂点数、$$M$$ は辺数、$$U\geq2$$ は容量と各回の流量上限の最大値の上界、$$A$$ は `slope` で経路に流量を追加する回数です。同じ単位費用の経路をまとめて処理する場合も、経路ごとに 1 回と数えます。固定幅の数値演算を定数時間として、時間と返り値を含む追加空間を書きます。

ポテンシャルが未準備のときに「初期化」を行います。残余容量が正の辺だけを考え、全ての費用が非負の場合、または残余グラフが DAG の場合は、初期化に $$O(N+M)$$ 時間かかります。負の費用の辺と閉路が両方ある場合は、入次数 0 の頂点を繰り返し取り除いた後に残る頂点数を $$R$$ として $$O(N+RM)$$ 時間です。閉路から到達できる頂点も $$R$$ に含めます。

`flow`・`slope` の流量上限が 0 の場合は初期化を行わず、ともに $$O(1)$$ 時間・追加空間です。表の `flow`・`slope` は上限が正の場合の計算量です。

| 操作・型 | 内容・返り値 | 時間計算量 | 追加空間 |
| --- | --- | --- | --- |
| `MinCostFlow<Cap,Cost,Total>(n = 0)` | `n` 頂点で構築。`Cap`・`Cost` の既定は `std::int64_t`。`Total` の既定は整数費用で `__int128_t`、浮動小数点費用で `Cost` | $$O(1)$$ | $$O(1)$$ |
| `size()` / `edge_count()` | 頂点数／辺数を `int` で返す | $$O(1)$$ | $$O(1)$$ |
| `reserve(m)` | 元の辺 `m` 本分の領域を確保 | 再確保時 $$O(M)$$、確保済みなら $$O(1)$$ | 再確保時 $$O(m)$$、確保済みなら $$O(1)$$ |
| `add_edge(from,to,cap,cost)` | 容量と単位費用を指定して有向辺を追加し、0 始まりの辺番号を `int` で返す | 償却 $$O(1)$$ | 通常 $$O(1)$$、再確保時 $$O(M)$$ |
| `flow(s,t,limit = Capの最大値)` | 最大追加流量と今回増えた費用を `pair<Cap,Total>` で返す | 初期化＋ $$O(M(N+M\log(N+M))\log U)$$ | $$O(N+M)$$ |
| `slope(s,t,limit = Capの最大値)` | 今回の追加流量と費用の折れ線を `vector<pair<Cap,Total>>` で返す。最初は `(0,0)`、傾きが同じ区間は統合 | 初期化＋ 整数費用 $$O(A(N+M))$$、浮動小数点費用 $$O(A(N+M\log(N+M)))$$ | $$O(N+M+A)$$ |
| `get_edge(i)` | 辺番号 `i` の容量・単位費用と現在の流量を `Edge` で返す | $$O(1)$$ | $$O(1)$$ |
| `edges()` | 全辺の情報を追加順の `vector<Edge>` で返す | $$O(M)$$ | $$O(M)$$ |
| `reset_flow()` | 全ての流量を 0 に戻す。頂点と辺は残す | $$O(M)$$ | $$O(1)$$ |
| `potentials()` | 現在の残余グラフのポテンシャルを `const vector<Cost>&` で返す | 必要なら初期化。変換が必要な場合は $$O(N)$$、それ以外は $$O(1)$$ | 隣接配列の構築時 $$O(N+M)$$、それ以外の初期化・変換時 $$O(N)$$、準備済みで変換不要なら $$O(1)$$ |
| `Edge` | 追加した有向辺の情報 | —（型） | —（型） |
| `capacity_type` / `cost_type` / `total_type` | それぞれ `Cap`・`Cost`・`Total` の別名 | —（型） | —（型） |

頂点番号は `[0,N)`、辺番号は `[0,M)` です。自己辺・多重辺・負の費用に対応します。**各呼び出し前の残余グラフ全体に負閉路がないこと**が必要です。負の辺がある場合も、ポテンシャルを求めてから処理します。

| `Edge` のメンバー | 型 | 意味 |
| --- | --- | --- |
| `from` | `int` | 元の有向辺の始点 |
| `to` | `int` | 元の有向辺の終点 |
| `cap` | `Cap` | `add_edge` で指定した容量 |
| `flow` | `Cap` | 現在 `from` から `to` へ流れている量。追加直後と `reset_flow()` 後は 0 |
| `cost` | `Cost` | `from` から `to` へ 1 単位流す費用 |

`get_edge(i)` と `edges()` は、呼び出した時点の辺の情報をコピーして返します。`cap - flow` が元の向きの残余容量です。

`Cap` は 64 bit 以下の標準整数型で `bool` を除き、容量・流量上限は非負です。

- 整数費用では `Cost` は 64 bit 以下の標準の符号付き整数型、`Total` は符号付き整数型です。`cost` に `Cost` の最小値は指定できません。ポテンシャル・最短距離・補正後の費用とそれらの計算途中は `Cost` に、費用合計と積は `Total` に収めてください。有限の最短距離は `Cost` の最大値未満にします。既定の合計値は [FastOutput](fast_io.md) で出力できます。
- 浮動小数点費用では `Cost`・`Total` は `float`・`double`・`long double` のいずれかです。単位費用は有限値を指定し、途中計算は `long double` の有限範囲に、返す費用は `Total` に収めます。費用の比較には丸め誤差があり、差が丸め誤差と同程度の経路は順序が変わることがあります。`Cost` が `float` または `double` の場合、`potentials()` では頂点ごとに `Cost` へ変換するため、返る値がその型の有限範囲に収まるようにしてください。

`s`・`t` は相異なる有効な頂点にします。頂点数は非負、元の辺数は `INT_MAX/2` 以下です。`flow` と `slope` は現在の残余グラフから続け、返り値の流量・費用は今回の追加分です。容量が足りなければ流せた最大量を返すため、全て流せたかは `flow == limit` で確認します。始点・終点を変えることもできます。辺の追加後も続けられますが、負閉路が生じないことを確認してください。

`slope` は最短の経路へ順に流量を追加し、費用の変わり方を全て求めます。`potentials()` の参照は次の変更操作まで有効です。

表の `flow` の式は $$M\geq1$$ の場合です。上限が正でも、辺がない場合や `slope` で追加が 0 回の場合は初期化に加えて $$O(N+M)$$ 時間です。辺追加後に `potentials()` または上限が正の流量計算で隣接配列を構築するときは、$$O(N+M)$$ 時間で構築し、次の辺追加まで再利用します。保持空間と作業空間は $$O(N+M)$$、`slope` の返り値は $$O(A)$$ 空間で、追加が 0 回なら定数空間です。領域を余分に予約した場合や `reset_flow()` 後も、確保済みの配列領域は残ります。共有する前計算はありません。
