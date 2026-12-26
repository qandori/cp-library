---
title: 階乗の一括計算用の定数表
documentation_of: //components/factorial_mod_batch_table.hpp
library_category: components/math
---

[階乗の一括計算](factorial_mod_batch.md)で参照する固定表です。通常は `math/factorial_mod_batch.hpp` を include します。

法を $$p=998244353$$ とします。`factorial_mod_batch_detail::stride` は基準点の間隔の上限 $$B$$、`factorial_mod_batch_detail::packed` は基準点のうち一部の階乗を格納した文字列です。基準点 $$x$$ の値は $$x!\cdot 2^{32}\bmod p$$ で、下位から 6 bit ずつに分け、各値に 48 を加えた 5 文字で表します。

## 同梱の表

$$B=5088$$ です。整数 $$0\le k\le 98304$$ に対して基準点を $$\displaystyle x_k=\left\lfloor\frac{pk}{196608}\right\rfloor$$ とし、隣り合う基準点の差は 5077 または 5078 です。文字列には次の順に値を格納しています。

1. 奇数の $$k$$ のうち、3 の倍数でないか、16 で割った余りが 1 または 15 であるものを昇順に並べた 36864 項
2. $$k=0,32768,65536,98304$$ の 4 項

末尾の読み出し用の 3 文字と終端文字を含めて 184344 バイトです。

## 等間隔の表

生成時に $$1792\le B\le 16384$$ の範囲で 16 の倍数かつ $$8B$$ が $$p-1$$ を割り切る値を指定すると、等間隔の表を使えます。区間数を $$H=(p-1)/(2B)$$ とし、整数 $$0\le k\le H$$ に対する基準点は $$x_k=kB$$ です。$$k\bmod 4=2$$、$$k\bmod 16=8$$、$$k\bmod 64=32$$ のいずれにも当てはまらない位置の値を昇順に格納します。等間隔の表では $$B$$ を小さくするほど補正する積が短くなり、ソースは大きくなります。

## 再生成と差し替え

[生成プログラム](https://github.com/qandori/cp-library/blob/main/tools/generate_factorial_mod_batch.cpp)を引数なしで実行するか、第 1 引数に `5088` を指定すると同梱の表を生成します。等間隔の表にする場合は第 1 引数にその間隔を指定します。第 2 引数を省略するとヘッダーを、展開済みの C++ ファイルを指定すると表を差し替えたソース全体を標準出力に書きます。提出先のサイズ上限を確認してください。

```sh
g++ -O2 -std=c++23 tools/generate_factorial_mod_batch.cpp -o /tmp/gen_factorials
/tmp/gen_factorials > /tmp/factorial_mod_batch_table.hpp
cmp /tmp/factorial_mod_batch_table.hpp components/factorial_mod_batch_table.hpp
/tmp/gen_factorials 1792 submissions/many_factorials.cpp > /tmp/factorials.cpp
wc -c /tmp/factorials.cpp
```

格納された 1 項の取得は $$O(1)$$ 時間・追加空間です。表は $$O(p/B)$$ の空間を使い、実行時の前計算や動的な確保はありません。
