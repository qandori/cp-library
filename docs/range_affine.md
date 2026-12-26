---
title: 区間アフィン変換の共通部品
documentation_of: //components/range_affine.hpp
library_category: components/data_structure
---

[区間アフィン変換・一点取得](range_affine_point_get.md)、[区間アフィン変換・区間和](range_affine_range_sum.md)、[AffineSumTreap](affine_sum_treap.md) が使う内部処理です。通常はこれらの公開クラスを使います。

`range_affine_detail::Affine<Mint>{a,b}` は `x` を `a*x+b` に変換します。`mapping(f,x)` は `f(x)` を `Mint` で返します。`composition(f,g)` は `g` の後に `f` を適用する変換、`id()` は恒等変換を返します。`Mint` の演算の条件は各公開クラスを参照してください。

`Mint` の演算を定数時間とすると、各操作の時間・使用空間は $$O(1)$$ です。
