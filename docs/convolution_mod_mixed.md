---
title: FFT と NTT を併用する畳み込み
documentation_of: //components/convolution_mod_mixed.hpp
library_category: components/convolution
---

[3 素数による畳み込みの復元](convolution_mod_crt.md) から利用する内部部品です。法は $$1\,000\,000\,007$$ です。AVX2 と FMA に対応する環境で、倍精度の最近接丸めを使います。

`convolution_mod_detail::mixed::Product::multiply(left,right,out,scratch,n)` は長さ $$n$$ にゼロ埋めした 2 列を中心化し、[FFT](convolution_mod_fft.md) の近似値と、[NTT](ntt_mod_998244353.md) で求めた法 $$998244353$$ の剰余を組み合わせます。`enabled(n)` が真の場合に使います。バッファは 64 byte 境界に配置し、`out` と `scratch` はそれぞれ `unsigned` で $$4n$$ 個分を用意します。

成功時は積の末尾に 0 を 1 個補った $$2n$$ 個の係数を `out` に書いて `true` を返し、入力が変更される場合があります。丸めモード、入力のノルム、復元した係数と近似値の差のいずれかが条件を満たさない場合は、入力を元に戻して `false` を返します。呼び出し元は 3 素数で再計算します。

`blocked(n,m)` が真の場合は、長さ $$n$$ の列と、それより短い長さ $$m$$ の列に対して `multiply_blocks(large,small,n,m)` を使えます。`large` には $$n+m-1$$ 個分を確保します。短い列の変換結果を再利用して長い列を分割し、隣り合う積が重なる部分を加算します。返り値は `void` で、`large` に積を上書きします。`small` は変更しません。

判定は定数時間・定数空間です。`multiply` は最悪 $$O(n\log n)$$ 時間、指定バッファを含めて $$O(n)$$ 空間です。`multiply_blocks` は最悪 $$O(n\log m)$$ 時間、入力と結果の領域を除いて $$O(m)$$ 空間です。いずれも固定長の回転因子の表を共有します。
