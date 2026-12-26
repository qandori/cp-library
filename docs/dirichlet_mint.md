---
title: mint の Dirichlet 積と逆元の累積和
documentation_of: //components/dirichlet_mint.hpp
library_category: components/math
---

[Dirichlet 積と逆元の累積和](dirichlet_prefix_sums.md) で使う内部部品です。通常は `DirichletPrefixSums<mint>` を使います。

`dirichlet_detail::Products::run<invert>(points, f, g)` は、`FloorQuotientRange points` の上限を $$n$$ とし、商の昇順に並んだ累積和の表を受け取ります。`f` と `g` は長さ `points.size()` の `const std::vector<mint>&` です。同じ配列を渡せます。`invert = false` なら積、`true` なら `f` の逆元の累積和を同じ順序の `std::vector<mint>` で返します。逆元を求めるときは `f[0]` が非零であることが必要で、`g` は使いません。

この部品は $$1\le n\le 2^{40}$$ で使用します。空の表や範囲外の上限は公開ヘッダーで扱います。正整数 $$a,b$$ のうち $$a\le b\le \lfloor n/(ab)\rfloor$$ を満たす組について、積と商から累積和への寄与をまとめます。

通常版・軽量版ともに、積と逆元はそれぞれ $$O(n^{2/3})$$ 時間、返り値を含めて $$\displaystyle O(\sqrt n)$$ 空間です。呼び出し後に残す共有表はありません。
