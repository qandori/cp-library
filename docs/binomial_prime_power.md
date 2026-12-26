---
title: 素数冪を法とする二項係数
documentation_of: //components/binomial_prime_power.hpp
library_category: components/math
---

[任意 mod の二項係数](binomial_mod.md)で素数冪ごとの計算を担当する内部部品です。通常は `BinomialMod` を使います。

素数を $$p$$、正の指数を $$e$$、法を $$q=p^e$$、前計算の上限を $$L$$ とします。`binomial_mod_detail::PrimePower(p, e, q, limit, weight)` の引数は順に $$p,e,q,L$$、中国剰余定理で使う係数で、すべて `std::uint32_t` です。係数は `coefficient` に保持し、単独で使うときは 1 にします。引数に既定値はありません。

`choose(n, k)` は $$0\le k\le n\le 2^{63}-1$$ の整数を `std::uint64_t` で受け取り、$$\binom{n}{k}\bmod q$$ を `std::uint32_t` で返します。$$L<q-1$$ のときは $$n\le L$$ に限ります。結果に `coefficient` は掛かりません。範囲外の引数は検査しません。

素数を法とするときは Lucas の定理、素数冪を法とするときは階乗に含まれる $$p$$ の個数と、$$p$$ の因子を除いた積を使います。複数桁をまとめる表はサイズを定数で制限しています。

構築は $$O(\min(L,q-1)+\log q)$$ 時間・保持空間です。問い合わせは $$O(\log_p n)$$ 時間、追加空間は $$O(1)$$ です。$$n<p$$ なら定数時間です。
