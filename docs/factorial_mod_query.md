---
title: 任意 mod の階乗クエリ
documentation_of: //math/factorial_mod_query.hpp
library_category: math/combinatorics
---

実行時に法を指定して一度前計算すると、非負整数 $$n$$ を受け取るたびに $$n!$$ の余りを求められます。素数・素数冪・合成数に対応します。クエリの先読みや最大の $$n$$ の指定は不要です。

```cpp
#include "lib/math/factorial_mod_query.hpp"
#include <cassert>

int main() {
	FactorialMod f(1000000007);
	FactorialMod g(72);
	assert(f(10) == 3628800);
	assert(g.fact(5) == 48);
	assert(g(6) == 0);
	assert(f(0) == 1);
	assert(f(1000000007) == 0);
}
```

法を $$m$$ とします。引数に既定値はありません。

| 操作 | 内容・返り値 | 時間 |
| --- | --- | --- |
| `FactorialMod(modulus)` | `std::uint32_t` の法を指定して前計算する | $$O(\sqrt m\log m)$$ |
| `f.fact(n)` / `f(n)` | `std::uint64_t` の $$n$$ に対して $$n!\bmod m$$ を `std::uint32_t` で返す | $$O(\sqrt m)$$ |
| `f.mod()` | 法を `std::uint32_t` で返す | $$O(1)$$ |

法は `1 <= modulus <= UINT32_MAX` とし、0 では `std::invalid_argument` を送出します。負の引数は渡さないでください。返り値は `[0,modulus)` に入ります。$$0!=1$$ とし、法が 1 なら常に 0 を返します。$$n\ge m$$ なら定数時間で 0 を返します。異なる法のオブジェクトを同時に利用できます。

法が 998244353 の場合、クエリが少なければ [factorial_mod](factorial_mod.md)、多数の値が先に分かっていれば [階乗の一括計算](factorial_mod_batch.md) も使えます。

大きな素因数 $$p>\sqrt m$$ がある場合、$$d=m/p$$ とおきます。$$n<d$$ では階乗表を使い、$$n\ge d$$ では $$n!$$ が $$d$$ の倍数であることを利用して、法 $$p$$ で求めた値から法 $$m$$ での余りを復元します。法 $$p$$ では多項式補間と畳み込みで一定間隔の階乗を前計算し、クエリごとに残りの区間の積を求めます。大きな素因数がない場合は、余りが 0 になるまでの階乗表を使います。

構築は $$O(\sqrt m\log m)$$ 時間、作業空間・保持空間はともに $$O(\sqrt m)$$ です。`fact` と `operator()` は最悪 $$O(\sqrt m)$$ 時間、`mod` は $$O(1)$$ 時間で、いずれも追加空間は $$O(1)$$ です。
