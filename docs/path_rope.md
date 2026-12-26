---
title: 動的木のパスを表す平衡二分木
documentation_of: //components/path_rope.hpp
library_category: components/tree
---

[動的木のパス積](offline_dynamic_tree_path.md) の内部で、頂点列を反転できる平衡二分木として管理します。通常は `OfflineDynamicTreePath` を使います。

`path_rope_detail::Rope<S, op, commutative>` は結合的な演算 `op(a, b)` を使います。返り値は `S` で、`S` はコピー構築・代入・移動・交換ができる型です。`commutative` は省略できず、可換なときだけ `true` を指定できます。

`Rope(values, order)` の引数はそれぞれ `const std::vector<S>&`、`const std::vector<int>&` です。初期値の個数を $$n$$、頂点列の長さを $$m$$ とすると、`order` には $$0$$ 以上 $$n$$ 未満の相異なる頂点番号を並べます。$$1\le m\le 2^{27}$$、$$n$$ は `int` の最大値未満とします。列に含まれる頂点だけを操作できます。

| 操作 | 内容・返り値 | 時間計算量 | 追加空間 |
| --- | --- | --- | --- |
| `Rope(values, order)` | `order` の順に各頂点の初期値を並べる | $$O(n)$$ | $$O(n)$$ |
| `set(v, s)` | 頂点 `v` の値を `S s` に変更。戻り値は `void` | $$O(\log m)$$ | $$O(1)$$ |
| `relink(u, v, w, t)` | 隣接辺 `(u,v)` を外して異なる側の端点 `w,t` をつなぎ、再び 1 本のパスにする。戻り値は `void` | $$O(\log m)$$ | $$O(\log m)$$ |
| `prod(u, v)` | `u` から `v` まで両端を含む積を順に計算して `S` で返す | $$O(\log m)$$ | $$O(\log m)$$ |
| `prefetch_vertex(v)` / `prefetch_block(v)` | 利用できる環境で頂点やブロックの読み出しを先行させる。戻り値は `void` | $$O(1)$$ | $$O(1)$$ |

同じ辺をつなぎ直すこともできます。`prod(u, u)` はその頂点の値です。頂点数 1 のパスの値の変更と取得は定数時間です。通常版・軽量版ともに `S` の操作・記憶量を定数とし、保持空間は $$O(n)$$ です。共有する前計算表はありません。
