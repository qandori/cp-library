---
title: Dirichlet 積と逆元の累積和
documentation_of: //math/dirichlet_prefix_sums.hpp
library_category: math/number_theory
---

正整数上の関数 $$f,g$$ の累積和から、Dirichlet 積 $$\displaystyle (f*g)(k)=\sum_{ab=k}f(a)g(b)$$ や Dirichlet 積に関する逆元の累積和を求めます。乗法的関数に限らず使えます。

上限を $$n$$ とし、$$\displaystyle \left\lfloor\frac{n}{d}\right\rfloor$$（$$1\le d\le n$$）の異なる値を**昇順**に並べた列を $$q$$ とします。関数 $$f$$ の入力表 `F` の各要素は $$\displaystyle F[i]=\sum_{k=1}^{q_i}f(k)$$ です。返り値も同じ順序の累積和です。`MultiplicativePrefixSum` の降順の表を使う場合は、順序を反転してから渡してください。

例えば、定数関数 $$f(k)=1$$ の累積和は $$q$$ そのものです。これを自分自身と掛けると約数の個数の累積和、逆元を取るとメビウス関数の累積和が得られます。

```cpp
#include "lib/math/dirichlet_prefix_sums.hpp"
#include <cassert>
#include <vector>

int main() {
    DirichletPrefixSums<long long> sums(10);
    std::vector<long long> one;
    for (auto x : sums.quotients()) one.push_back(x);
    auto divisors = sums.convolution(one, one);
    auto mobius = sums.inverse(one);
    assert((one == std::vector<long long>{1, 2, 3, 5, 10}));
    assert((divisors == std::vector<long long>{1, 3, 5, 10, 27}));
    assert(mobius[sums.index(5)] == -2);
}
```

| 操作 | 内容・返り値 | 時間計算量 | 使用空間 |
| --- | --- | --- | --- |
| `DirichletPrefixSums<T>(n = 0)` | `std::uint64_t` の上限を指定する | $$O(1)$$ | $$O(1)$$ |
| `max_n()` | 上限を `std::uint64_t` で返す | $$O(1)$$ | $$O(1)$$ |
| `size()` | 表の要素数を `std::size_t` で返す | $$O(1)$$ | $$O(1)$$ |
| `quotients()` | 昇順の商を列挙する `FloorQuotientRange` を値で返す | $$O(1)$$ | $$O(1)$$ |
| `index(x)` | 表に含まれる商 `x` の 0 始まりの添字を `std::size_t` で返す | $$O(1)$$ | $$O(1)$$ |
| `convolution(F, G)` | $$\displaystyle \sum_{ab\le q_i} f(a)g(b)$$ を各添字に持つ `std::vector<T>` を返す | $$O(n^{2/3})$$ | $$\displaystyle O(\sqrt n)$$ |
| `inverse(F)` | $$f*g$$ が 1 でのみ値 1、他で 0 となる $$g$$ の累積和を `std::vector<T>` で返す | $$O(n^{2/3})$$ | $$\displaystyle O(\sqrt n)$$ |

`F` と `G` は長さ `size()` の `const std::vector<T>&` で、同じ配列も渡せます。入力は変更しません。`index(x)` の引数は `std::uint64_t` で、`quotients()[i]`（`0 <= i < size()`）に現れる値に限ります。`n = 0` では表は空で、積と逆元も空配列を返します。

`T` は可換環の要素で、値初期化と `T(0)` が零元を表し、加減算・乗算・加減算代入が使えることが必要です。空でない表の `inverse` には、さらに `F[0]` が可逆で `T(1) / F[0]` がその逆元を返すことが必要です。例えば `mint` なら非零、符号付き整数なら 1 または −1 が条件です。途中の値も含めて型の範囲に収まり、表と作業領域を確保できる範囲で使ってください。

通常版・軽量版ともに、上の計算量は `T` の演算と記憶量を定数とした場合です。商の全列挙は $$\displaystyle O(\sqrt n)$$ 時間、追加空間は $$O(1)$$ です。積と逆元は呼び出しごとに計算し、使用空間には返り値を含みます。共有する前計算表はありません。
