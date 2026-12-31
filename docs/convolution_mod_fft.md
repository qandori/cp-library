---
title: 畳み込みの係数の近似計算
documentation_of: //components/convolution_mod_fft.hpp
library_category: components/convolution
---

[FFT と NTT を併用する畳み込み](convolution_mod_mixed.md) の内部部品です。虚数単位を $$i$$ とします。複素数の実部と虚部に、それぞれ積の低次側と高次側の係数を格納します。いずれの操作も戻り値は `void` です。

- `convolution_mod_detail::mixed::fft::approximate(a,b,out,work,n)` は、中心化した長さ $$n$$ の整数列を 2 本受け取ります。$$n$$ は $$2^{15},2^{17},2^{19}$$ のいずれかです。$$X^n=i$$ として計算し、逆変換の最後の段を残した結果を `work` に書き込みます。入力列と作業領域は重ねず、`out.words` と `work.words` にはそれぞれ `unsigned` で $$4n$$ 個分を確保します。残りの変換と正規化は呼び出し側の `combine` で行います。
- `approximate<true>(a,b,out,work,n)` は入力領域を上書きできる場合に使います。`work.words` から `unsigned` で $$6n$$ 個分を確保し、`a` と `b` はそれぞれ `work.words + 2*n` と `work.words + 3*n` に置きます。`out.words` は `a` と同じ位置です。結果は `work` と `work + 2*n` の 2 領域に分かれます。
- `transform_block<false>(x,x,h)` は長さ $$h$$ の複素数列を変換し、`x` を上書きします。$$h$$ は $$2^{12},2^{14},2^{16}$$ のいずれかです。`transform_block<true>(x,y,h)` は変換済みの `y` を使い、$$X^h=i$$ とした積を $$h$$ 倍して `x` に書き込みます。`y` は変更しません。

近似値をそのまま整数へ丸めると誤差が残る場合があります。各バッファは 64 バイト境界に配置します。回転因子の共有表は固定長で、入力長に依存しません。

`approximate` の時間は $$O(n\log n)$$、バッファを含む追加空間は $$O(n)$$ です。`transform_block` の時間は $$O(h\log h)$$、入力バッファを除く追加空間は $$O(1)$$ です。
