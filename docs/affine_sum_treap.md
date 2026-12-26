---
title: 挿入・削除・反転・区間アフィン変換・区間和
documentation_of: //data_structure/affine_sum_treap.hpp
library_category: data_structure/sequence
---

`AffineSumTreap<T = mint>` は、区間の各値を $$ax+b$$ に変更し、区間和を取得する [Lazy Reversible Treap](lazy_reversible_treap.md) です。途中への挿入・削除・反転が必要な列に使えます。

```cpp
#include "lib/data_structure/affine_sum_treap.hpp"
#include <vector>

int main() {
	using Tree = AffineSumTreap<>;
	Tree seq(std::vector<mint>{1, 2, 3});
	seq.push(Tree::End::front, 5);
	seq.apply(1, 3, {2, 1});
	seq.reverse(0, 3);
	return seq.prod(1, 4).val() == 11 ? 0 : 1;
}
```

値と和の型 `T` は、加算・乗算ができ、整数から構築できる自明にコピー可能な 8 バイト以下の既定構築可能な型を使います。加算は可換で、分配律が成り立つ必要があります。`mint` なら $$998244353$$、`std::uint64_t` なら $$2^{64}$$ を法とします。符号付き整数を使う場合は途中の計算も含めてオーバーフローさせないでください。

`Tree::action_type` は `T a, b` をこの順に持ちます。`apply(p,{a,b})` は位置 `p`、`apply(l,r,{a,b})` は半開区間 $$[l,r)$$ に変換を適用します。返り値は `void` です。後から指定した変換を最後に適用します。`prod(l,r)` と `all_prod()` はそれぞれ区間和と全体の和を `T` で返し、空なら 0 を返します。

列長を $$n$$ とし、添字は 0 始まりで $$0\le p<n$$、$$0\le l\le r\le n$$ です。挿入位置には $$n$$ も指定できます。同じ値を複数含められます。空区間の更新は何もしません。要素数と予約容量は $$2^{30}$$ 未満です。構築方法・既定値・編集操作の引数と返り値は [Lazy Reversible Treap の操作表](lazy_reversible_treap.md) と共通で、`S` を `T`、`F` を `Tree::action_type` に読み替えます。

最大要素数を $$m$$、再構築後の長さを $$k$$ とします。通常版・軽量版ともに、構築・列の取り出しは $$O(n)$$、1 点・区間の操作と挿入・削除は期待 $$O(\log n)$$、最悪 $$O(n)$$ 時間です。領域の拡張を含む挿入は償却評価です。全体の和・要素数・空判定・確保量の取得・交換は $$O(1)$$、領域予約と消去は $$O(m)$$、再構築は $$O(m+k)$$ 時間です。空間は $$O(m)$$ で、大きな容量を予約したときはその容量分を含みます。
