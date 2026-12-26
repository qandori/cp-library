---
title: 階乗の一括計算用の定数表
documentation_of: //components/factorial_mod_batch_table.hpp
library_category: components/math
---

[階乗の一括計算](factorial_mod_batch.md)で参照する固定表です。通常は `math/factorial_mod_batch.hpp` を include します。

法を $$p=998244353$$、間隔を $$B$$、半分の範囲の区間数を $$H=(p-1)/(2B)$$ とします。`factorial_mod_batch_detail::stride` は $$B$$、`factorial_mod_batch_detail::packed` は $$0\le k\le H$$ で $$k\bmod 4\ne 2$$ となる位置について、$$(kB)!\cdot 2^{32}\bmod p$$ を昇順の添字で格納した文字列です。1 項は下位から 6 bit ずつに分け、各値に 48 を加えた 5 文字で表します。同梱の表では $$B=14336$$、$$H=34816$$ で、26113 項と末尾の読み出し用の 3 文字、終端文字を合わせて 130569 バイトです。

$$F(k)=(kB)!\bmod p$$ とします。表にない位置 $$k=2i$$ では $$i$$ と $$H-i$$ がともに奇数です。階乗の積を偶数と奇数に分け、Wilson の定理を使うと、$$F(2i)$$ は $$F(H)\cdot 2^{2iB} F(i)/F(H-i)\bmod p$$ で求まります。除算は法 $$p$$ での逆元を掛ける操作です。

[生成プログラム](https://github.com/qandori/cp-library/blob/main/tools/generate_factorial_mod_batch.cpp)を引数なしで実行すると、同梱のヘッダーを再生成できます。第 1 引数には $$1792\le B\le 16384$$ で 16 の倍数、かつ $$8B$$ が $$p-1$$ を割り切る間隔を指定できます。第 2 引数にこの表を展開済みの C++ ファイルを指定すると、表を差し替えたソース全体を標準出力に書きます。間隔を小さくするほど、補正する積は短くなり、ソースは大きくなります。提出先のサイズ上限を確認してください。

```sh
g++ -O2 -std=c++23 tools/generate_factorial_mod_batch.cpp -o /tmp/gen_factorials
/tmp/gen_factorials > /tmp/factorial_mod_batch_table.hpp
cmp /tmp/factorial_mod_batch_table.hpp components/factorial_mod_batch_table.hpp
/tmp/gen_factorials 1904 submissions/many_factorials.cpp > /tmp/factorials.cpp
wc -c /tmp/factorials.cpp
```

格納された 1 項の取得は $$O(1)$$ 時間・追加空間です。表は $$O(p/B)$$ の空間を使い、実行時の前計算や動的な確保はありません。
