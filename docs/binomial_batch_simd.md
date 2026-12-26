---
title: 二項係数の一括計算のための剰余演算
documentation_of: //components/binomial_batch_simd.hpp
library_category: components/math
---

[PrimeBinomialBatch](prime_binomial_batch.md) と [QBinomialBatch](q_binomial_batch.md) で使う内部部品です。AVX2 を使用できるビルド向けに、奇素数 $$p<2^{30}$$ を法とする 8 要素ずつの演算を提供します。

`binomial_batch_detail::Ring(p)` は `std::uint32_t` の法を受け取ります。`prod(a, b)` は各要素について $$ab/2^{32}\bmod p$$ に合同な $$[0,2p)$$ の値を返します。`a` と `b` は各要素が $$[0,2p)$$ の `__m256i` です。`norm(a)` は各要素を $$[0,p)$$ に直します。

`divide(src, out, n, eval)` は `Query` 型の組の配列 `src` を先頭から $$n$$ 組処理します。`Query` は `std::uint32_t` 同士の `std::pair` です。`eval` は先頭のポインタと残りの組数を受け取り、先頭 8 組の分子と分母を Montgomery 表現の `Frac` で返します。分母は法の倍数にできません。端数は $$(0,0)$$ で補います。`out` に元の順序で $$[0,p)$$ の `std::uint32_t` の商を書き込み、返り値は `void` です。

`compact(src, out, n, eval)` は $$k>n'$$ の組 $$(n',k)$$ を一部除いてから計算する場合に使います。`out` はゼロ初期化した配列です。処理する場合、`eval` に入力先頭・出力先頭・組数をこの順で渡し、除いた組には 0 を補って順序を戻し、`true` を返します。`false` なら未処理です。空入力では `divide` は何も書き込まず、`compact` は `false` を返します。

構築と各ベクトル演算は固定幅で $$O(1)$$ 時間・空間です。渡した組数に比例する時間・空間で `eval` が動く場合、`divide` と `compact` はいずれも $$O(n)$$ 時間・追加空間です。並べ替え用の固定表は共有します。
