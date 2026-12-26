---
title: 木上の一次関数合成の総和（頂点・辺更新）
documentation_of: //tree/tree_path_affine_sum.hpp
library_category: tree/query
---

木の各頂点に値、各辺に一次関数を持たせます。各頂点の値を指定した根まで運び、到着した値の総和を求めます。辺を通るたびにその辺の関数を適用し、どちら向きに通っても同じ関数を使います。根自身の値はそのまま加えます。

`TreePathAffineSum<T, fixed_root = false>` の既定では、問い合わせごとに根を選べます。頂点 0 に集めた総和だけを求める場合は `TreePathAffineSum<T, true>` も使えます。固定根版は根から子へ向かう関数の合成を保持せず、`sum_from` は使えません。どちらの版でも辺の型と更新方法は共通です。

```cpp
#include "lib/tree/tree_path_affine_sum.hpp"
#include <cassert>
#include <vector>

int main() {
	using Tree = TreePathAffineSum<long long>;
	std::vector<long long> values{1, 2, 3};
	std::vector<Tree::Edge> edges{ {0, 1, 2, 1}, {1, 2, -1, 4} };
	Tree tree(values, edges);
	TreePathAffineSum<long long, true> fixed(values, edges);
	assert(tree.all_prod() == 9);
	assert(fixed.all_prod() == 9);
	assert(tree.sum_from(2) == 6);
	tree.set_edge(0, 0, -3);
	tree.set_vertex(1, -1);
	assert(tree.sum_from(2) == 15);
	fixed.set_edge(0, 0, -3);
	fixed.set_vertex(1, -1);
	assert(fixed.all_prod() == -5);
}
```

例えば初期状態で頂点 2 から頂点 0 へ運ぶと、まず $$3$$ が $$-3+4=1$$ になり、次に $$2\cdot 1+1=3$$ になります。頂点 0・1 からの寄与はそれぞれ $$1$$ と $$5$$ なので、総和は $$9$$ です。

どちらの版でも `T` には、加算・減算・乗算とその複合代入、`int` からの構築ができる可換環の型を指定します。既定構築・コピー・代入・移動ができ、中間結果も含めてそれぞれの演算が定義されている必要があります。傾きが 0 の定数関数も使えます。

構築時の引数は `std::span<const T> values`、`std::span<const Edge> edges` の順です。頂点数を $$n$$ として、`values` は頂点番号順、`edges` は辺番号順に並べます。頂点番号は `[0,n)`、辺番号は `[0,n-1)` です。`0 <= n <= INT_MAX / 2` で、空でなければ自己ループや多重辺のない連結な木を渡します。入力配列は構築後に変更・破棄できます。

先読みする段数を $$d$$ とします。表の空間は返り値を含む追加空間です。`T` の演算とコピーは定数時間とします。

| 操作 | 内容・返り値 | 時間計算量 | 追加空間 |
| --- | --- | --- | --- |
| `Edge` | `int u, v; T a, b;` の順で、端点と関数 $$x\mapsto ax+b$$ を表す | —（型） | —（型） |
| `TreePathAffineSum()` | 空の木を作る | $$O(1)$$ | $$O(1)$$ |
| `TreePathAffineSum(values, edges)` | 頂点値と辺の配列から構築 | $$O(n)$$ | $$O(n)$$ |
| `size()` / `empty()` | 頂点数を `int`、空かどうかを `bool` で返す | $$O(1)$$ | $$O(1)$$ |
| `set_vertex(v, value)` | 頂点 `v` の値を `T value` に置き換える。`void` | $$O(\log n)$$ | $$O(1)$$ |
| `set_edge(e, a, b)` | 辺 `e` の関数を係数 `T a, b` の $$x\mapsto ax+b$$ に置き換える。`void` | $$O(\log n)$$ | $$O(1)$$ |
| `sum_from(root)` | `fixed_root = false` のときだけ使える。頂点 `root` に集めた総和を `T` で返す | $$O(\log n)$$ | $$O(1)$$ |
| `all_prod()` | 頂点 0 に集めた総和を `T` で返す。空なら `T(0)` | $$O(1)$$ | $$O(1)$$ |
| `prefetch_vertex(v, levels = 1)` / `prefetch_edge(e, levels = 1)` | 頂点 `v` または辺 `e` の操作で使うデータの先読みを依頼。`void` | $$O(\min(d,\log n))$$ | $$O(1)$$ |

頂点番号・辺番号と `levels` は `int` です。先読みは省略できます。`levels` は 0 以上で、0 なら頂点・辺の情報だけを対象にします。先読みや `sum_from` で値・辺・`all_prod()` の根は変わりません。空の木は頂点・辺の両方に空の列を渡しても構築でき、番号を指定する操作は使えません。頂点数が 1 以下のときに使える操作は定数時間です。

どちらの版でも構築は $$O(n)$$ 時間・空間、保持領域は $$O(n)$$ です。各更新は最悪 $$O(\log n)$$ 時間、`all_prod()` は $$O(1)$$ 時間です。既定の版の `sum_from(root)` は最悪 $$O(\log n)$$ 時間です。先読みを含め構築後の操作は $$O(1)$$ の追加空間で、共有表は使いません。
