---
title: 桁数の少ない非負整数の一括入力
documentation_of: //components/fast_io_small.hpp
library_category: components/util
---

[ResidueInput](fast_io_residue_input.md) で、主に 7 桁以下の非負整数をまとめて読み取るための内部部品です。

`fast_io_detail::SmallInput::read(input, values)` は `fast_io_detail::ResidueInput&` と `std::span<unsigned>` をこの順で受け取り、`values` の要素数だけ空白区切りの整数を読み込んで入力順に格納します。返り値は `void` で、引数に既定値はありません。空の出力先には整数を読み込まず、同じ値が続いても個別に格納します。`unsigned` に収まる十進表記の非負整数が必要です。8 桁以上の値も読み取れます。

読み取るバイト数を $$B$$ とすると、読み取りは $$O(B)$$ 時間です。入力元と出力先を除く追加空間は $$O(1)$$ で、桁の並べ替えに使う固定表は共有します。
