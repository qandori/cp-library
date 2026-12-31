---
title: 3 素数による畳み込みの復元
documentation_of: //components/convolution_mod_crt.hpp
library_category: components/convolution
---

[任意法・整数畳み込み](convolution_mod.md) のうち、法が $$1\,000\,000\,007$$ の場合に使う内部部品です。Linux x86_64 の GCC で AVX2 を使います。

長い列の長さを $$n$$、短い列の長さを $$m$$、出力長を $$L=n+m-1$$ とします。`convolution_mod_detail::DenseProduct<Hybrid>::fits(n,m)` は非空の入力に対し、入力長と CPU が対応しているかを返します。引数の順序は問いません。$$2^{13}<L\le 2^{20}$$ で、$$n<8m$$ または `Hybrid` で分割計算が可能なときに使えます。

`run(a,b)` は長い列を先に渡し、積の係数を低次から `std::vector<Word>` で返します。入力を直接書き込む場合は、構築後に `large()` と `small()` が指す領域にそれぞれ $$n,m$$ 個の非負の剰余を格納します。`multiply()` は結果の先頭を指す `const Word *` を返します。入力領域は上書きされる場合があり、結果は次の書き込みまたはオブジェクトの破棄まで有効です。再利用するときは 2 列の係数をすべて書き直します。

`read_product(read)` は `read(large(),small())` で入力を受け取り、`multiply()` と同じ形式で結果を返します。`read` は指定された 2 領域に係数を書き、成功したかを `bool` で返す関数です。再計算のため最大 2 回呼ばれるので、毎回同じ列を渡してください。読み込みに失敗すると `read_product` は `nullptr` を返します。

両方が定数列なら各次数に寄与する項数を使います。`CrtProduct` はそれ以外の積を 3 素数で求め、中国剰余定理で復元します。`Hybrid` を指定すると、対応する長さでは先に [FFT と NTT を併用する方式](convolution_mod_mixed.md) を試します。

`fits` は定数時間・定数空間です。構築と積の計算を合わせた時間は、定数列同士なら $$O(L)$$、分割時は $$O(n\log m)$$、それ以外は最悪 $$O(L\log L)$$ です。`read_product` にはこのほかに `read` の実行時間が掛かります。追加空間は入力の格納先と返り値を含めて $$O(L)$$ です。
