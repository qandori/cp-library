---
title: "Lazy Reversible Treap（遅延伝搬・反転可能乱択平衡二分木）"
documentation_of: //data_structure/lazy_reversible_treap.hpp
library_category: data_structure/sequence
---

挿入・削除・区間更新・反転ができる数列です。区間内の値を左から右の順に `op` でまとめた結果を取得できます。

```cpp
#include "lib/data_structure/lazy_reversible_treap.hpp"
#include "lib/math/mint.hpp"

struct F { mint a, b; };
mint op(mint a, mint b) { return a + b; }
mint e() { return 0; }
mint mapping(F f, mint x, int n) { return f.a * x + f.b * n; }
F composition(F f, F g) { return {f.a * g.a, f.a * g.b + f.b}; }
F id() { return {1, 0}; }

using Tree = LazyReversibleTreap<mint, op, e, F, mapping, composition, id, true>;
Tree tree(std::vector<mint>{1, 2, 3});
tree.insert(1, 10);
tree.apply(0, 3, {2, 1});
tree.reverse(1, 4);
auto sum = tree.prod(0, 3);
```

添字は 0 始まり、区間は $$[l,r)$$ です。引数なしで空列、`Tree(vector<S>, seed = 0)` で初期列を構築します。`Tree(seed)` は空列を作り、木の形を決める乱数の初期値（シード）を指定します。

`op` は結合律 `op(op(a,b),c) == op(a,op(b,c))` を満たすようにします。`e()` は空区間の値となる単位元で、`op(e(),x) == x` と `op(x,e()) == x` を満たすようにします。

長さ `n` の区間を `op` でまとめた結果が `x` のとき、`mapping(f,x,n)` は区間の各要素に更新 `f` を適用した結果を返します。`composition(f,g)` は `g` の後に `f` を適用する更新、`id()` は何もしない更新です。

`mapping(id(),x,n) == x`、`mapping(composition(f,g),x,n) == mapping(f,mapping(g,x,n),n)` が必要です。また、長さ `nx`・`ny` の区間の結果を `x`・`y` とすると、`mapping(f,op(x,y),nx+ny) == op(mapping(f,x,nx),mapping(f,y,ny))` を満たすようにします。

最後のテンプレート引数は、常に `op(a,b) == op(b,a)` となる場合だけ `true` にします。既定の `false` では逆順にまとめた結果も保持し、行列積など、順番で結果が変わる演算に対応します。

現在の長さを $$n$$、再構築する列の長さを $$k$$、これまでの最大要素数を $$m$$ とします。添字と区間の端は `int`、要素の型は `S`、更新の型は `F` です。`Tree::value_type` と `Tree::action_type` からも参照できます。位置 $$p$$ は挿入では $$0\le p\le n$$、要素を指定するときは $$0\le p<n$$ です。空区間を含め $$0\le l\le r\le n$$ とします。値の重複を許します。

| 操作 | 内容・返り値 | 時間計算量 |
| --- | --- | --- |
| `Tree(seed = 0)` / `Tree(a, seed = 0)` | 空列／`vector<S> a` から構築。`seed` は `uint64_t` | 空列は $$O(1)$$、配列からは $$O(n)$$ |
| `insert(p,x)` | 位置 `p` の直前に `S x` を挿入。末尾にも挿入可 | 期待 $$O(\log n)$$ |
| `erase(p)` | 要素を削除し、削除前の値を `S` で返す | 期待 $$O(\log n)$$ |
| `push(where,x)` / `pop(where)` | 指定した端に `S x` を挿入／端の値を取り除き `S` で返す。`pop` は空列不可 | 期待 $$O(\log n)$$ |
| `get(p)` / `set(p,x)` | 値を `S` で取得／`S x` を代入 | 期待 $$O(\log n)$$ |
| `apply(p,f)` / `apply(l,r,f)` | 1 点／区間に `F f` を適用 | 期待 $$O(\log n)$$ |
| `reverse(l,r)` | 区間を反転 | 期待 $$O(\log n)$$ |
| `prod(l,r)` / `all_prod()` | 区間／全体を左からまとめた `S`。空なら `e()` | 区間は期待 $$O(\log n)$$、全体は $$O(1)$$ |
| `eval(x)` | 列の関数を先頭から順に `X x` に適用した値を `X` で返す。空なら `x` | $$O(1)$$ |
| `rotate(l,mid,r)` | $$l\le mid\le r$$ とし、$$[l,mid)$$ と $$[mid,r)$$ を入れ替える | 期待 $$O(\log n)$$ |
| `move(l,r,p)` | 区間を切り取り、削除後の列の位置 $$0\le p\le n-(r-l)$$ の直前に挿入 | 期待 $$O(\log n)$$ |
| `to_vector()` | 列を先頭から並べた `vector<S>` を返す | $$O(n)$$ |
| `size()` / `empty()` | 要素数を `int`／空かどうかを `bool` で返す | $$O(1)$$ |
| `assign(a)` / `clear()` | `vector<S> a` で再構築／空にする | 再構築は $$O(m+k)$$、消去は $$O(m)$$ |
| `reserve(k)` / `memory_usage()` | `size_t k` 要素を目安に領域を予約／内部配列の確保バイト数を `size_t` で返す | 予約は $$O(m)$$、取得は $$O(1)$$ |
| `swap(other)` | 同じ型の `Tree& other` と内容・乱数生成器の状態を交換 | $$O(1)$$ |

返り値を示していない変更操作は `void` です。`where` には `Tree::End::front`（先頭）または `Tree::End::back`（末尾）を指定します。空区間の更新・反転・移動では列は変わりません。要素数と予約容量は $$2^{30}$$ 未満です。

`eval(x)` は `S` が関数を表し、`op(f,g)(x) == g(f(x))`、`e()(x) == x` を満たすときに使えます。`const S` に `X` を渡して呼び出せることと、その結果を `X` に代入できることが必要です。

区間アフィン変換と区間和には、演算を指定済みの [AffineSumTreap](affine_sum_treap.md) も使えます。

通常版・軽量版ともに、値のコピー、演算と更新を定数時間とします。構築は $$O(n)$$、挿入・削除・1 点操作・区間操作は内部乱数について期待 $$O(\log n)$$、最悪 $$O(n)$$ 時間です。領域の拡張を含む挿入の期待時間は償却評価です。`size`・`empty`・`all_prod`・`eval`・`memory_usage`・`swap` は $$O(1)$$、`to_vector` は $$O(n)$$、`reserve`・`clear` は $$O(m)$$、`assign` は $$O(m+k)$$ 時間です。空間は $$O(m)$$ で、大きな容量を予約したときはその容量分を含みます。削除したノードを再利用し、`clear` 後もノード領域の容量は残ります。
