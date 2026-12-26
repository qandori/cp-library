---
title: 乗法的関数の累積和
documentation_of: //math/multiplicative_prefix_sum.hpp
library_category: math/number_theory
redirect_from:
- /math/number_theory/multiplicative_prefix_sum.hpp.html
- /lightweight/math/number_theory/multiplicative_prefix_sum.hpp.html
---

乗法的関数 $$f$$ の $$\displaystyle F(x)=\sum_{i=1}^x f(i)$$ を計算します。`f(1) = 1` とし、互いに素な $$a,b$$ について $$f(ab)=f(a)f(b)$$ を満たす関数が対象です。上限を含み、`F(0) = 0` です。

例えば、オイラーのトーティエント関数 $$\varphi(n)$$ は、1 以上 $$n$$ 以下で $$n$$ と互いに素な整数の個数です。その和は次のように求められます。

```cpp
#include "lib/math/multiplicative_prefix_sum.hpp"
#include "lib/math/mint.hpp"

MultiplicativePrefixSum<mint> sieve(100);
auto prime_prefix = sieve.prime_sum_linear(mint(-1), mint(1));
auto phi = [](std::uint64_t p, unsigned, std::uint64_t pe) {
    return mint(pe - pe / p);
};

auto answer = sieve.sum(prime_prefix, phi); // 3044
auto prefix = sieve.prefix_sum(prime_prefix, phi);
auto at10 = sieve.get(prefix, 10); // 32
```

上限での和だけが必要で、素数 $$p$$ に対して $$f(p)=a+bp$$ と書ける場合は、静的メンバ関数 `sum_linear` で直接求められます。例えば上の `phi` を使うと `MultiplicativePrefixSum<mint>::sum_linear(100, mint(-1), mint(1), phi)` は 3044 を返します。

各商に対する和も必要な場合は、素数上の累積和の表 `prime_prefix` と、素数冪に対する値を返す関数 `prime_power` を用意します。

## prime_prefix に渡すもの

`prime_prefix` は長さ `sieve.size()` の `std::vector<T>` です。`q = sieve.quotients()` とすると、各要素に次の値を入れます。

$$\displaystyle \texttt{prime\_prefix}[i]=G(q_i)=\sum_{\substack{p\leq q_i\\p\text{ prime}}} f(p).$$

**`quotients()[i]` 以下の素数だけについて、`f(p)` を合計した値**です。1 や合成数の寄与は含めません。添字 `i` は `quotients()` の添字で、素数の番号や整数値そのものではありません。全体の累積和への復元は `prefix_sum` が行い、`f(1) = 1` と高い素数冪・異なる素数の積の寄与を加えます。

例えば `n = 10` で、冒頭と同じトーティエント関数を使う場合は、素数上の値が $$f(p)=p-1$$ なので、渡す表は次のようになります。

| `i` | `quotients()[i]` | 合計する値 | `prime_prefix[i]` |
| --- | ---: | --- | ---: |
| 0 | 10 | `(2-1)+(3-1)+(5-1)+(7-1)` | 13 |
| 1 | 5 | `(2-1)+(3-1)+(5-1)` | 7 |
| 2 | 3 | `(2-1)+(3-1)` | 3 |
| 3 | 2 | `2-1` | 1 |
| 4 | 1 | 素数なし | 0 |

つまり、この場合の引数は `std::vector<T>{13, 7, 3, 1, 0}` です。`prime_power(p,e,pe)` に `T(pe-pe/p)` を返す関数を渡すと、`prefix_sum` の返す表は `{32, 10, 4, 2, 1}` になります。

素数上の値が $$f(p)=a+bp$$ なら、`sieve.prime_sum_linear(a,b)` の戻り値をそのまま渡せます。最初のトーティエントの例では $$f(p)=p-1$$ なので、`prime_sum_linear(T(-1),T(1))` で作ります。他の形では `prime_sum` で作った表の線形結合や、自分で用意した正しい表を渡せます。同じ上限 `n` の `quotients()` に合わせた表を使ってください。

## API

以下では $$q_i=\texttt{quotients()}[i]$$ とします。

| 操作 | 内容・返り値 | 計算量 |
| --- | --- | --- |
| `MultiplicativePrefixSum<T>(n = 0)` | 上限 `n` の計算領域を作る | $$\displaystyle O(\sqrt n\log\log n)$$ |
| `max_n()` / `size()` | 上限／商の表の要素数 | $$O(1)$$ |
| `quotients()` | 異なる正の `n/i` を降順に並べた `const vector<uint64_t>&` | $$O(1)$$ |
| `index(x)` | `quotients()` に含まれる正の `x` の添字 | $$O(1)$$ |
| `prime_sum_linear(a,b)` | 各要素が $$\displaystyle\sum_{p\leq q_i,\ p\text{ prime}}(a+bp)$$ の `vector<T>` を返す | $$\displaystyle O\!\left(\frac{n^{3/4}}{\log n}\right)$$ |
| `prime_sum(integer_prefix)` | **入力：** $$\displaystyle\texttt{integer\_prefix}(x)=\sum_{k=1}^x g(k)$$ を `T` で返す関数。$$g(1)=1$$ かつ全ての正整数 $$a,b$$ に対して $$g(ab)=g(a)g(b)$$ を満たす完全乗法的な $$g$$ に限る。**返り値：** 各要素が $$\displaystyle\sum_{p\leq q_i,\ p\text{ prime}}g(p)$$ の `vector<T>` | $$\displaystyle O\!\left(\frac{n^{3/4}}{\log n}\right)$$ |
| `static sum_linear(n,a,b,prime_power)` | $$f(p)=a+bp$$ のとき、1 から $$n$$ までの和を `T` で返す | $$\displaystyle O\!\left(\frac{n^{3/4}}{\log n}\right)$$ |
| `sum(prime_prefix,prime_power)` | `F(n)` を `T` で返す | $$\displaystyle O\!\left(\frac{n^{3/4}}{\log n}\right)$$ |
| `prefix_sum(prime_prefix,prime_power)` | 各要素が $$\displaystyle F(q_i)=\sum_{k=1}^{q_i}f(k)$$ の `vector<T>` を返す | $$\displaystyle O\!\left(\frac{n^{3/4}}{\log n}\right)$$ |
| `get(table,x)` | 作った表の `x` に対する値。`x = 0` は 0 | $$O(1)$$ |
| `swap(other)` | 二つの計算領域を交換する | $$O(1)$$ |

`prime_power(p,e,pe)` は $$f(p^e)$$ を `T` で返します。`p` は素数、`e >= 1`、`pe = p^e <= n` です。同じ引数には同じ値を返してください。`prime_prefix` の素数上の値と、このコールバックの `e = 1` の値は一致する必要があります。高い冪に対する値は任意に指定できます。

`sum_linear` の引数は順に、上限 `std::uint64_t n`、定数項 `T a`、一次の係数 `T b`、上記の `prime_power` です。引数は全て必須です。`n = 0` では 0、`n = 1` では 1 を返します。`prime_power(p,1,p)` は `a + b * T(p)` と一致させてください。コールバックが呼ばれる回数や順序は決まっていません。定数式 `T::mod()` と `x.val()` を持つ場合、前者は法、後者は法未満の非負の剰余を返すものとします。

`T` は整数・modint など、0・1 の構築と加減乗算ができる型を使います。加算・乗算は順序や括弧の付け方を変えても同じ結果になり、`a*(b+c) == a*b+a*c` を満たす必要があります。0 の加算と 1 の乗算は値を変えず、各値から自身を引くと 0 になるものとします。コールバックの戻り値も `T` にしてください。除算は不要で、合成数 mod の型も使えます。`prime_sum_linear` と `sum_linear` では `std::uint64_t` から `T` への変換も使います。整数型の場合は、中間値もその型に収めてください。大きな整数和には `__int128_t` などを使えます。

代表的な指定は次の通りです。

| 関数 | 素数上の表 | `prime_power(p,e,pe)` |
| --- | --- | --- |
| 常に 1 | `prime_sum_linear(T(1),T(0))` | `T(1)` |
| 恒等関数 | `prime_sum_linear(T(0),T(1))` | `T(pe)` |
| トーティエント φ | `prime_sum_linear(T(-1),T(1))` | `T(pe-pe/p)` |
| メビウス μ | `prime_sum_linear(T(-1),T(0))` | `e == 1 ? T(-1) : T(0)` |
| 約数個数 τ | `prime_sum_linear(T(2),T(0))` | `T(e+1)` |
| 約数和 σ | `prime_sum_linear(T(1),T(1))` | $$\displaystyle\sum_{j=0}^{e}T(p)^j$$ |
| 平方数なら 1 | `prime_sum_linear(T(0),T(0))` | `T(e%2 == 0)` |

`prime_sum(integer_prefix)` では、補助関数 $$g$$ が完全乗法的、すなわち互いに素という制約なしに $$g(ab)=g(a)g(b)$$、かつ $$g(1)=1$$ であることが必要です。通常の乗法性だけでは不十分で、例えばトーティエント関数の累積和を直接渡すことはできません。`integer_prefix(x)` に $$\displaystyle\sum_{i=1}^x g(i)$$ を与えると、各点で $$\displaystyle\sum_{p\leq x,\ p\text{ prime}}g(p)$$ を返します。`g(i)=1,i,i^2` などが使えます。返された表を定数倍して足し合わせれば、素数上の値が多項式などで表せる関数にも対応できます。別の方法で作った正しい素数上の表を `sum`・`prefix_sum` に渡しても構いません。

## 範囲と計算量

`n` は非負の `std::uint64_t` です。全ての表は `quotients()` と同じ長さ・順序です。`get`・`index` の正の引数はこの列に含まれる値だけに限ります。特に 1〜整数平方根までは全て含まれます。`prefix_sum` は長さ `n` の配列を作る操作ではありません。任意の上限 `m` の和は、上限 `m` のオブジェクトを構築して `sum` で求められます。

上限 0 では表は空で、`sum` と `get(table,0)` は 0 です。上限 1 では `sum` は 1 です。呼び出しはオブジェクトや入力の表を変更しないため、別の関数や異なる素数冪の値で計算領域を再利用できます。コピーは独立し、ムーブ後の元は上限 0 の状態になります。必要な領域は入力に応じて増えるため、時間とメモリに収まる範囲で使ってください。

内部の処理は Library Checker の [提出 405757](https://judge.yosupo.jp/submission/405757) と [提出 427205](https://judge.yosupo.jp/submission/427205) を参考にしています。

`T` の演算とコールバックを $$O(1)$$ とすると、構築は $$\displaystyle O(\sqrt n\log\log n)$$ 時間・$$\displaystyle O(\sqrt n)$$ 空間です。`prime_sum`・`prime_sum_linear`・`sum_linear`・`sum`・`prefix_sum` はそれぞれ $$\displaystyle O\!\left(\frac{n^{3/4}}{\log n}\right)$$ 時間、保持する表と作業領域は $$\displaystyle O(\sqrt n)$$ です。`sum_linear` は呼び出し間で表を保持しません。表の参照は $$O(1)$$、コピーは $$\displaystyle O(\sqrt n)$$ 時間・空間です。`n <= 1` は定数時間で処理します。
