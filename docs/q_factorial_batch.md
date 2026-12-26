---
title: q 二項係数の一括計算のための積の表
documentation_of: //components/q_factorial_batch.hpp
library_category: components/math
---

[QBinomialBatch](q_binomial_batch.md) で使う AVX2 向けの内部部品です。奇素数 $$p<2^{30}$$ と整数 $$1<q<p$$ に対して、$$d$$ を $$p$$ を法とする $$q$$ の乗法位数とします。`U` は `std::uint32_t`、`Query` は `std::pair<U, U>` です。引数に既定値はありません。

- `binomial_batch_detail::QTable::period(U p, U q, U n)` は上限 $$0\le n<p$$ を指定し、$$\min(d,n+1)$$ を `U` で返します。
- `binomial_batch_detail::QTable(U p, U q, U n)` は $$0\le n<d$$ を上限として、$$0\le t\le n$$ に対する積 $$\displaystyle\prod_{i=1}^t(q^i-1)\bmod p$$ を求めるための表を作ります。空積は 1 です。
- `solve(const Query *src, U *out, std::size_t size) const` は `src` の先頭から $$Q=\texttt{size}$$ 組 $$(t,k)$$ を読み、各組の $$q$$ 二項係数を $$p$$ で割った余りを `out` に順に書き込みます。返り値は `void` です。$$0\le t\le n$$ とし、$$k>t$$ では 0 です。入力と出力には重ならない $$Q$$ 要素の領域を用意します。重複した組もすべて処理し、空入力では何も書き込みません。

`period` は $$O(\min(n,d))$$ 時間・$$O(1)$$ 空間です。$$n,d$$ がともに $$\sqrt p$$ を超えるときのみ $$p-1$$ を試し割りで分解するため、追加の $$O(\sqrt p+\log^2 p)$$ 時間もこの上界に収まります。表の構築は $$O(n+\log p)$$ 時間、保持空間は $$O(n)$$ です。固定幅の法に対して `solve` は $$O(Q)$$ 時間・追加空間です。
