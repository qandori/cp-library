---
title: 二項係数の累積和のオンライン処理部品
documentation_of: //components/binomial_prefix_online.hpp
library_category: components/math
---

[二項係数の累積和](https://qandori.github.io/cp-library/math/binomial_prefix_sum.hpp.html) の通常版・軽量版で共有する内部実装です。利用するときは公開ヘッダーを include してください。

`binomial_prefix_detail::Online<Mint,Table>` は、素数 mod の要素型 `Mint` と階乗・逆階乗・2 の累乗を生成する `Table` を使います。前計算表には `n,k` を一定間隔で選んだ点に対応する値を保存します。`max_n` は非負かつ `INT_MAX` と法より小さく、`block_size` は非負にします。

上限 `max_n` を $$N$$、使用するブロック幅を $$B$$、問い合わせの個数を $$Q$$ とします。

| 操作 | 内容・返り値 | 計算量 |
| --- | --- | --- |
| `Online(max_n=0,block_size=0)` | 上限とブロック幅を指定して構築。幅 0 は平方根を基準に決定 | $$O(N+N^2/B)$$ |
| `build(max_n,block_size=0)` | 前計算を作り直す。返り値は `void` | $$O(N+N^2/B)$$ |
| `query(n,k)` | 右端を含まない累積和を `Mint` で返す | $$O(B)$$ |
| `query_batch(queries)` | 各組の `query(n,k)` の結果を入力順に `std::vector<Mint>` で返す | $$O(QB)$$ |
| `prod(n,l,r)` | `l <= r` の区間和を `Mint` で返す | $$O(\min(B,r-l))$$ |
| `max_n()` | 上限を `int` で返す | $$O(1)$$ |
| `block_size()` | ブロック幅を `int` で返す | $$O(1)$$ |
| `table_size()` | 格子に保存した `Mint` の個数を `std::size_t` で返す | $$O(1)$$ |

`query_batch` の引数は `std::span<const std::pair<int, int>>` です。各組は順に $$n,k$$ で、$$0\le n\le N$$ とします。右端 $$k$$ の扱いは `query` と同じです。空入力には空の列を返し、同じ組が複数あればそれぞれの位置に同じ答えを返します。前計算表は変化しません。表で省略可能と示した引数以外に既定値はありません。`prod` の空区間は定数時間で処理します。

`n` は前計算した範囲内で指定し、`k`・`l`・`r` は `std::int64_t` です。負の添字と `n` より大きい添字の二項係数は 0 として扱います。上限 0 にも対応します。

構築と `build` は $$O(N+N^2/B)$$ 時間、保持空間は $$O(N+N^2/B^2)$$ です。`query_batch` は $$O(QB)$$ 時間、返り値を含めて $$O(Q)$$ 追加空間です。`query` は $$O(B)$$、`prod` は $$O(\min(B,r-l))$$、その他の取得操作は $$O(1)$$ 時間で、追加空間はそれぞれ $$O(1)$$ です。`Mint` の演算を定数時間とし、前計算で使う定数回の逆元計算の時間は別に加わります。
