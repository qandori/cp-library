---
title: 動的木のパス積（クエリ先読み）
documentation_of: //tree/offline_dynamic_tree_path.hpp
library_category: tree/dynamic
---

木の辺の付け替えと頂点の値の変更を登録し、各時点で指定した 2 頂点間のパス積をまとめて求めます。始点から終点へ順に演算するので、文字列の連結や関数の合成のような非可換な演算も扱えます。森を扱う場合や、問い合わせの直後に答えが必要な場合は [Link Cut Tree](link_cut_tree.md) を使えます。

```cpp
#include "lib/tree/offline_dynamic_tree_path.hpp"
#include <cassert>
#include <string>

std::string concat(const std::string &a, const std::string &b) { return a + b; }
std::string empty() { return {}; }

int main() {
	OfflineDynamicTreePath<std::string, concat, empty> tree({"a", "b", "c"}, { {0, 1}, {1, 2} });
	int a = tree.query_prod(2, 0);
	tree.relink(0, 1, 0, 2);
	tree.set(2, "X");
	int b = tree.query_prod(0, 1);
	auto answer = tree.solve();
	assert(answer[a] == "cba" && answer[b] == "aXb");
}
```

`OfflineDynamicTreePath<S, op, e, commutative = false>` の演算 `op(a, b)` は結合律を満たし、`e()` は両側単位元を返すものとします。どちらも返り値は `S` です。演算が可換なら `commutative = true` を指定できます。`S` はコピー構築・代入・移動・交換ができる型にしてください。例えば加算なら単位元は 0 です。

初期値の配列 `std::vector<S> values` と、無向辺の配列 `std::vector<std::pair<int, int>> links` をこの順に値で渡します。頂点数を $$n$$ として、頂点番号は $$0$$ 以上 $$n$$ 未満です。頂点があれば、辺は重複・自己ループのない連結な木を作る必要があります。頂点も辺もない空の木は構築できます。

`relink(u, v, w, x)` は、存在する辺 `(u,v)` を取り除き、分かれた 2 成分を辺 `(w,x)` でつなぎます。各辺の端点の順序は自由で、削除した辺をそのまま追加し直せます。各操作の後も木であることが必要です。

操作数 $$q$$ は辺の付け替え、値の変更、問い合わせを合わせた登録数です。$$n$$ は `int` の最大値未満、$$q$$ はその最大値以下にしてください。問い合わせ番号は登録順で 0 から始まります。

| 操作 | 内容・返り値 | 時間計算量 | 追加空間 |
| --- | --- | --- | --- |
| `OfflineDynamicTreePath(values, links)` | 初期状態を保持 | $$O(n)$$ | $$O(n)$$ |
| `reserve(k)` | 非負の `int k` 件分の操作を予約。変更値の配列は必要に応じて拡張。戻り値は `void` | 再確保時 $$O(q)$$ | $$O(k)$$ |
| `relink(u, v, w, x)` | 辺を付け替える。戻り値は `void` | 償却 $$O(1)$$ | 償却 $$O(1)$$ |
| `set(u, key)` | 頂点 `u` の値を `S key` に上書き。戻り値は `void` | 償却 $$O(1)$$ | 償却 $$O(1)$$ |
| `query_prod(u, v)` | 両端を含む `u` から `v` へのパス積を問い合わせ、番号を `int` で返す | 償却 $$O(1)$$ | 償却 $$O(1)$$ |
| `solve()` | 各問い合わせを登録した時点の答えを番号順の `std::vector<S>` で返す | 最悪 $$O((n+q)\log n)$$ | $$O(n+q)$$ |

`query_prod(u, u)` の答えは頂点 `u` の値です。同じ頂点やパスに繰り返し操作できます。`solve()` は登録内容を変えず、後から追加した操作も含めて毎回初めから計算します。問い合わせがなければ定数時間で空の配列を返します。頂点が 1 個の場合、計算時間は操作数に比例します。

通常版・軽量版ともに `S` の演算・コピー・記憶量を定数とした計算量です。例のように文字列を直接持つ場合は長さに応じた時間と空間が別に必要です。配列の再確保を伴う操作の登録は $$O(q)$$ 時間・空間です。`reserve` は容量が足りていれば定数時間・定数追加空間です。予約した最大操作数を $$k$$（未予約なら 0）とすると保持空間は $$O(n+q+k)$$ で、共有する前計算表はありません。
