---
title: q 二項係数（素数 mod）
documentation_of: //math/q_binomial_mod.hpp
library_category: math/combinatorics
---

素数 $$p$$ を法として $$q$$ 二項係数（ガウスの二項係数）を求めます。$$0\le k\le n$$ では $$\displaystyle\prod_{i=1}^{k}\frac{1-X^{n-k+i}}{1-X^i}$$ を多項式としてから $$X=q$$ を代入します。分母が 0 になる場合も扱えます。$$q=0$$ なら常に 1、$$q=1$$ なら通常の二項係数です。

```cpp
#include "lib/math/q_binomial_mod.hpp"
#include <cassert>

int main() {
	QBinomialMod choose(7, 2, 100);
	assert(choose(4, 2) == 0);
	assert(choose.comb(6, 3) == 2);
	assert(choose(0, 0) == 1);
	assert(choose(3, 4) == 0);
}
```

上限が法より小さく、複数の組をまとめて求める場合は [QBinomialBatch](q_binomial_batch.md) も使えます。

- `QBinomialMod(std::uint32_t prime, std::uint32_t q, std::int64_t max_n)` は素数 $$p=\mathrm{prime}$$、$$0\le q<p$$、上限 $$N=\mathrm{max\_n}\ge 0$$ を指定して構築します。`prime < 2`、`q >= prime`、`max_n < 0` なら `std::invalid_argument` を送出します。素数判定は行いません。
- `mod() const` は $$p$$ を `std::uint32_t`、`max_n() const` は $$N$$ を `std::int64_t` で返します。
- `comb(std::int64_t n, std::int64_t k) const` と `operator()(n,k) const` は $$[0,p)$$ の余りを `std::uint32_t` で返します。$$n<0$$、$$k<0$$、$$k>n$$ なら 0 を返します。それ以外で $$n>N$$ なら `std::out_of_range` を送出します。上限内で $$k=0$$ または $$k=n$$ なら 1 です。

$$q\ne 0$$ のとき、$$d$$ を $$q$$ の $$p$$ を法とする乗法位数とします。$$q$$ 二項係数用に $$A=\min(N,d-1)$$ まで、通常の二項係数用に $$B=\min(\lfloor N/d\rfloor,p-1)$$ まで前計算します。構築は $$O(A+B+\log p)$$ 時間、保持空間は各オブジェクトにつき $$O(A+B)$$ です。問い合わせは $$n<dp$$ なら $$O(1)$$ 時間、それ以外は $$O(\log_p(n/d))$$ 時間です。$$q=0$$ のときは構築・問い合わせともに $$O(1)$$ 時間・空間です。`mod` と `max_n` は常に $$O(1)$$ 時間です。各操作の追加作業空間は構築を除き $$O(1)$$ です。
