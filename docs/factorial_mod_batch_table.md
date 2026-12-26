---
title: 階乗の一括計算用の定数表
documentation_of: //components/factorial_mod_batch_table.hpp
library_category: components/math
---

[階乗の一括計算](factorial_mod_batch.md)で参照する固定表です。通常は `math/factorial_mod_batch.hpp` を include します。

法を $$p=998244353$$、間隔を $$B$$、半分の範囲の区間数を $$H=(p-1)/(2B)$$ とします。`factorial_mod_batch_detail::stride` は $$B$$、`factorial_mod_batch_detail::packed` は $$0\le k\le H$$ のうち次の条件のいずれにも当てはまらない位置について、$$(kB)!\cdot 2^{32}\bmod p$$ を添字の昇順に格納した文字列です。

- $$k\bmod 4=2$$
- $$k\bmod 16=8$$
- $$k\bmod 64=32$$

1 項は下位から 6 bit ずつに分け、各値に 48 を加えた 5 文字で表します。同梱の表では $$B=8704$$、$$H=57344$$ で、38529 項と末尾の読み出し用の 3 文字、終端文字を合わせて 192649 バイトです。

$$F(k)=(kB)!\bmod p$$ とします。表にない位置 $$k=2i$$ について、階乗の積を偶数と奇数に分け、Wilson の定理を使うと $$\displaystyle F(2i)=F(H)\cdot 2^{2iB}\frac{F(i)}{F(H-i)}\bmod p$$ です。除算は法 $$p$$ での逆元を掛ける操作です。$$H$$ は 64 の倍数で、$$i$$ と $$H-i$$ を割り切る 2 の最大の冪はともに 1、4、16 のいずれかです。したがって両方の値を表から直接取得できます。

[生成プログラム](https://github.com/qandori/cp-library/blob/main/tools/generate_factorial_mod_batch.cpp)を引数なしで実行すると、同梱のヘッダーを再生成できます。第 1 引数には $$1792\le B\le 16384$$ で 16 の倍数、かつ $$8B$$ が $$p-1$$ を割り切る間隔を指定できます。第 2 引数にこの表を展開済みの C++ ファイルを指定すると、表を差し替えたソース全体を標準出力に書きます。間隔を小さくするほど、補正する積は短くなり、ソースは大きくなります。提出先のサイズ上限を確認してください。

```sh
g++ -O2 -std=c++23 tools/generate_factorial_mod_batch.cpp -o /tmp/gen_factorials
/tmp/gen_factorials > /tmp/factorial_mod_batch_table.hpp
cmp /tmp/factorial_mod_batch_table.hpp components/factorial_mod_batch_table.hpp
/tmp/gen_factorials 1792 submissions/many_factorials.cpp > /tmp/factorials.cpp
wc -c /tmp/factorials.cpp
```

格納された 1 項の取得は $$O(1)$$ 時間・追加空間です。表は $$O(p/B)$$ の空間を使い、実行時の前計算や動的な確保はありません。
