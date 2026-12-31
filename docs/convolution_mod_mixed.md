---
title: FFT と NTT を併用する畳み込み
documentation_of: //components/convolution_mod_mixed.hpp
library_category: components/convolution
---

[3 素数による畳み込みの復元](convolution_mod_crt.md) から利用する内部部品です。法は $$1\,000\,000\,007$$ です。AVX2 と FMA に対応する環境で、倍精度の最近接丸めを使います。

`convolution_mod_detail::mixed::Product::multiply(left,right,out,scratch,n)` は、長さ $$n$$ にゼロ埋めした 2 列を受け取ります。各係数は定数項から順に非負の剰余で格納します。`enabled(n)` が真の場合に使えます。バッファは互いに重ならないように 64 バイト境界に配置し、`out` と `scratch` はそれぞれ `unsigned` で $$4n$$ 個分を用意します。

係数を中心化し、[FFT](convolution_mod_fft.md) の近似値から積を復元します。2 列のユークリッドノルムの積が十分小さい場合は近似値を整数に丸めます。それ以外は、[法 998244353 の NTT](ntt_mod_998244353.md) で低次側と高次側をまとめて求める方法、[法 33292289 の NTT](ntt_mod_33292289.md)、法 998244353 の NTT で全係数の剰余を求める方法を使い分けます。

成功時は積の末尾に 0 を 1 個補った $$2n$$ 個の係数を `out` に書いて `true` を返します。入力は変更される場合があります。丸めモード、入力のノルム、復元した係数と近似値の差のいずれかが条件を満たさない場合は、入力を元に戻して `false` を返します。呼び出し元は 3 素数で再計算します。

入力を再び取得できる場合は、`multiply<true>` で入力領域を作業領域の一部として使えます。この場合は `out` を先頭として $$8n$$ 個の連続する領域を確保し、`left`、`right`、`scratch` をそれぞれ `out + 4*n`、`out + 5*n`、`out + 6*n` とします。失敗時にも入力が変更されるため、再計算の前に読み直します。

`blocked(n,m)` が真の場合は、長さ $$n$$ の列と、それより短い長さ $$m$$ の列に対して `multiply_blocks(large,small,n,m)` を使えます。`large` には $$n+m-1$$ 個分を確保します。短い列の変換結果を再利用して長い列を分割し、隣り合う積が重なる部分を加算します。返り値は `void` で、`large` に積を上書きします。`small` は変更しません。

判定は定数時間・定数空間です。`multiply` は最悪 $$O(n\log n)$$ 時間、指定バッファを含めて $$O(n)$$ 空間です。`multiply_blocks` は最悪 $$O(n\log m)$$ 時間、入力と結果の領域を除いて $$O(m)$$ 空間です。いずれも固定長の回転因子の表を共有します。
