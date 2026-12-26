---
title: 動的森の連結成分和・部分木和（クエリ先読み）
documentation_of: //tree/offline_dynamic_forest_sum.hpp
library_category: tree/dynamic
---

辺の追加・削除と頂点の値の加算を登録して、連結成分や部分木の和をまとめて求めます。操作の直後に答えが必要な場合は [Top Tree](top_tree.md) を使えます。

```cpp
#include "lib/tree/offline_dynamic_forest_sum.hpp"
#include <cassert>

int main() {
	OfflineDynamicForestSum<long long, true> tree({1, 2, 4, 8});
	tree.link(0, 1);
	tree.link(1, 2);
	tree.add_subtree(0, 1, 3);
	int a = tree.query_subtree_sum(0, 1);
	tree.cut(1, 2);
	tree.link(2, 3);
	int b = tree.query_sum(3);
	auto answer = tree.solve();
	assert(answer[a] == 12 && answer[b] == 15);
}
```

`OfflineDynamicForestSum<T, lazy = false>` は、頂点ごとの初期値を並べた `std::vector<T>` を受け取ります。頂点数を $$n$$ とし、頂点番号は $$0$$ 以上 $$n$$ 未満です。辺はすべて無向で、初めは辺がありません。空の配列で構築できます。

部分木は親 `p` と子 `v` の順に指定します。この 2 頂点を結ぶ辺が必要です。辺を取り除いたときに `v` を含む側が対象で、この指定自体で辺は消えません。連結成分には指定した頂点自身も含みます。

`T` には値初期化で零元が得られる可換群を使います。コピー、加算代入・減算代入が必要です。`lazy = true` ならさらに加算・減算・単項の負号と、`T` の値に非負の `int` を右から掛けてその回数だけの和を求める演算が必要です。途中の和・差・積も型の範囲に収めてください。

辺の操作・加算・問い合わせの合計を $$q$$ とします。$$n$$ は `int` の最大値以下、$$q$$ はその最大値から 2 を引いた値以下とします。問い合わせ番号は 2 種類の問い合わせを合わせた登録順で、0 から始まります。

| 操作 | 内容・返り値 | 時間計算量 | 追加空間 |
| --- | --- | --- | --- |
| `OfflineDynamicForestSum(a)` | 配列 `a` を値で受け取り、初期値を保持 | $$O(n)$$ | $$O(n)$$ |
| `reserve(k)` | 非負の `int k` 件分の操作の種類と頂点を予約。加算値の配列は必要に応じて拡張。戻り値は `void` | 再確保時 $$O(q)$$ | $$O(k)$$ |
| `link(u, v)` | 異なる連結成分を結ぶ辺を追加。戻り値は `void` | 償却 $$O(1)$$ | 償却 $$O(1)$$ |
| `cut(u, v)` | 存在する辺を削除。戻り値は `void` | 償却 $$O(1)$$ | 償却 $$O(1)$$ |
| `add(v, x)` | 頂点 `v` に `T x` を加算。戻り値は `void` | 償却 $$O(1)$$ | 償却 $$O(1)$$ |
| `add_component(v, x)` | `lazy = true` のときだけ、連結成分の全頂点に `T x` を加算。戻り値は `void` | 償却 $$O(1)$$ | 償却 $$O(1)$$ |
| `add_subtree(p, v, x)` | `lazy = true` のときだけ、指定した部分木の全頂点に `T x` を加算。戻り値は `void` | 償却 $$O(1)$$ | 償却 $$O(1)$$ |
| `query_sum(v)` | 連結成分の和を問い合わせ、番号を `int` で返す | 償却 $$O(1)$$ | 償却 $$O(1)$$ |
| `query_subtree_sum(p, v)` | 部分木の和を問い合わせ、番号を `int` で返す | 償却 $$O(1)$$ | 償却 $$O(1)$$ |
| `solve()` | その時点までの全問い合わせの答えを番号順の `std::vector<T>` で返す | 最悪 $$O((n+q)\log n)$$ | $$O(n+q)$$ |

通常版・軽量版ともに、`T` の演算と記憶量を定数とします。自己ループ、辺の重複や閉路を作る追加、存在しない辺の削除はできません。削除した辺は再び追加できます。加算と問い合わせは何度でも登録できます。

`solve()` は登録順に従って毎回初めから計算します。登録内容は変わらず、後から操作を追加できます。問い合わせがなければ空配列を定数時間で返します。頂点が 1 個なら計算時間は操作数に比例します。

操作の登録は配列の再確保時に $$O(q)$$ 時間・空間かかります。`reserve` は容量が足りていれば定数時間・定数追加空間です。予約した最大の操作数を $$k$$（未予約なら 0）として、保持空間は $$O(n+q+k)$$ です。呼び出し間で共有する前計算表はありません。

参考文献は Ding・Gu・Sun の [New Algorithms for Incremental Minimum Spanning Trees and Temporal Graph Applications](https://arxiv.org/abs/2504.04619) の第 5 節です。
