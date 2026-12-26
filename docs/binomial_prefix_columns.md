---
title: 二項係数の累積和の列ごとの前計算
documentation_of: //components/binomial_prefix_columns.hpp
library_category: components/math
---

[二項係数の累積和](binomial_prefix_sum.md) と[軽量版](binomial_prefix_sum_light.md) で、`mint` の累積和を計算する内部部品です。

上限を $$N$$、列の間隔を $$B$$ とします。`binomial_prefix_detail::MintColumns::build(t, n, block)` は、階乗・逆階乗・2 の累乗と 2 の逆元を保持する表、上限 $$N$$、間隔 $$B$$ をこの順に受け取って表を作り直します。返り値は `void` です。$$64\le B\le 512$$、$$B-1\le N<998244353$$ とします。

`query(t, n, k) const` は構築時と同じ表と $$0\le n\le N$$、$$0\le k\le n+1$$ を受け取り、$$\displaystyle S(n,k)=\sum_{i=0}^{k-1}\binom{n}{i}$$ を `mint` で返します。$$k=0$$ なら 0 です。整数の引数は `int` で、引数に既定値はありません。

正の $$B$$ の倍数 $$a$$ に対し、$$U(n)=(a-1)! S(n,a)/2^n$$ を一定間隔で保存します。$$U(2a-1)=(a-1)!/2$$ と $$\displaystyle U(n+1)-U(n)=-\frac{n!}{2^{n+1}(n-a+1)!}$$ から表を作ります。問い合わせでは最寄りの行と列からの差を内積で求めます。

行の間隔は 64 で $$B/8$$ 以上です。構築は $$O(N+N^2/B)$$ 時間、保持空間は $$O(N+N^2/B^2)$$、問い合わせは $$O(B)$$ 時間・$$O(1)$$ 追加空間です。
