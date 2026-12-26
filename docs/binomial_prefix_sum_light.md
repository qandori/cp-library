---
title: 軽量な二項係数の累積和
documentation_of: //math/binomial_prefix_sum_light.hpp
library_category: math/combinatorics
redirect_from:
- /math/combinatorics/binomial_prefix_sum_light.hpp.html
- /lightweight/math/combinatorics/binomial_prefix_sum_light.hpp.html
---

$$\displaystyle S(n,k)=\sum_{i=0}^{k-1}\binom ni$$ を素数 mod で計算します。右端を含みません。$$k\leq0$$ なら 0、$$k\geq n+1$$ なら $$2^n$$ です。

直前のクエリとの差分で更新する場合は [差分更新版](https://qandori.github.io/cp-library/math/binomial_prefix_sum_incremental_light.hpp.html) を使えます。

通常版と同じ名前で使います。他の modint にも対応します。同じ機能は通常版か軽量版のいずれか一方を include してください。

```cpp
#include "lib/math/binomial_prefix_sum_light.hpp"
#include <cassert>
#include <utility>
#include <vector>

int main() {
	BinomialPrefixSum<> sum(10000);
	auto a = sum.query(5, 3); // 16
	auto b = sum.prod(5, 1, 3); // 15

	assert(a == mint(16) && b == mint(15));
	std::vector<std::pair<int, int>> queries = { {5, 3}, {2, -1}, {2, 3}, {5, 3} };
	assert((sum.query_batch(queries) == std::vector<mint>{16, 0, 4, 16}));
}
```

上限 `max_n` を $$N$$、使用するブロック幅を $$B$$、問い合わせの個数を $$Q$$ とします。

| 操作 | 内容・返り値 | 計算量 |
| --- | --- | --- |
| `BinomialPrefixSum<Mint>(max_n,block_size=0)` | `0 <= n <= max_n` のクエリを前計算。`Mint` の既定は `mint`、`max_n` の既定は 0 | $$O(N+N^2/B)$$ |
| `build(max_n,block_size=0)` | 範囲とブロック幅を変更して前計算を作り直す。返り値は `void` | $$O(N+N^2/B)$$ |
| `query(n,k)` | $$S(n,k)$$ を `Mint` で返す。`k` は `std::int64_t` | $$O(B)$$ |
| `query_batch(queries)` | 各組の `query(n,k)` の結果を入力順に `std::vector<Mint>` で返す | $$O(QB)$$ |
| `prod(n,l,r)` | $$\displaystyle \sum_{i=l}^{r-1}\binom ni$$ を `Mint` で返す。`l`・`r` は `std::int64_t`、`l <= r` が必要。空区間は 0、範囲外の添字の項も 0 | $$O(\min(B,r-l))$$ |
| `max_n()` | 前計算した $$n$$ の上限を `int` で返す | $$O(1)$$ |
| `block_size()` | 使用中のブロック幅を `int` で返す | $$O(1)$$ |
| `table_size()` | 前計算表に保存した `Mint` の個数を `std::size_t` で返す。階乗などの配列は含まない | $$O(1)$$ |

`query_batch` の引数は `std::span<const std::pair<int, int>>` です。各組は順に $$n,k$$ で、$$0\le n\le N$$ とします。右端 $$k$$ の扱いは `query` と同じです。空入力には空の列を返し、同じ組が複数あればそれぞれの位置に同じ答えを返します。前計算表は変化しません。表で省略可能と示した引数以外に既定値はありません。`prod` の空区間は定数時間で処理します。

`BinomialPrefixSum` は $$n$$ の上限を指定して構築します。`query`・`prod` はクエリを 1 個ずつ渡して使えます。呼び出し順序は自由で、`const` なオブジェクトからも取得できます。同じクエリも繰り返し呼び出せます。前計算表には、`n,k` を一定間隔で選んだ点に対応する値を保存します。

`max_n` は非負で `INT_MAX` 未満、法より小さい必要があります。`block_size` は非負で、0 の場合は `max_n + 1` の平方根を切り捨て、1 以上にした幅を使います。大きくすると前計算の保存量が減り、クエリ時に直接足す項が増えます。`query`・`prod` の `n` は前計算の範囲内で指定します。

`Mint` は素数 mod の modint です。`mod()`・`inv()`・整数からの構築・加減乗算に対応し、既定構築で 0 になる型を指定できます。使用中に法を変更しないでください。等値比較は不要です。既存の `init_comb` や `COMB_MAX` は使いません。

構築と `build` は $$O(N+N^2/B)$$ 時間、表の保持には $$O(N+N^2/B^2)$$ 空間を使います。既定の幅では構築が $$O(N\sqrt N)$$ 時間、保持空間が $$O(N)$$、`query` が $$O(\sqrt N)$$ 時間です。`query_batch` は $$O(QB)$$ 時間、返り値を含めて $$O(Q)$$ 追加空間です。`query` と `prod` はそれぞれ $$O(B)$$、$$O(\min(B,r-l))$$ 時間、その他の取得操作は $$O(1)$$ 時間で、追加空間はいずれも $$O(1)$$ です。法上の演算を定数時間とし、前計算には定数回の逆元計算を含みます。

クエリ数 $$Q>0$$ が事前に分かる場合、ブロック幅の目安は $$\displaystyle B=\max(1,\lfloor N/\sqrt Q\rfloor)$$ です。クエリが少ないときは幅を大きくすることで前計算を軽くできます。次の例は独立したプログラムです。

```cpp
#include "lib/math/binomial_prefix_sum_light.hpp"
#include <algorithm>
#include <cmath>

int main() {
	const int max_n = 200000, queries = 64;
	int block = std::max(1, int(max_n / std::sqrt(double(queries))));
	BinomialPrefixSum<> sum(max_n, block);
	auto value = sum.query(12345, 100);
	(void)value;
}
```

前計算には [kemuniku の実装](https://judge.yosupo.jp/submission/413314) と [Miyashita の実装](https://judge.yosupo.jp/submission/426578) を参考にしています。
