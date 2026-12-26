---
title: 強連結成分分解の辺の格納と縮約
documentation_of: //components/scc_packed.hpp
library_category: components/graph
---

[SCCGraph](scc.md) の内部部品です。有向辺の端点が小さな整数に収まるとき、隣接先をまとめて格納します。入次数または出次数が 0 になった頂点は、単独の成分として順序を確定できます。辺の多いグラフでは、ある頂点と相互に到達できると確認した頂点をまとめてから、残りを [強連結成分分解の共通部品](scc_core.md) で分解します。

`scc_detail::packed::solve(n, edges)` は、頂点数と `std::span<const std::pair<int,int>>` の有向辺列を受け取ります。辺は始点、終点の順で、どちらも `[0,n)` です。自己ループと多重辺を許します。返り値は `std::pair<int,std::vector<int>>` で、成分数と各頂点の成分 ID です。異なる成分を結ぶ辺では始点の ID が終点の ID より小さくなります。入力は変更しません。

この部品は `CP_GCC_LINUX64` が有効なときに使えます。呼び出す前に `scc_detail::packed::supported(n, edges.size())` が `true` であることを確認します。頂点数を $$n$$、辺数を $$m$$ とすると、対応範囲は $$1\le n\le 2^{19}$$、$$1\le m\le 2^{21}$$ で、実行環境も判定に含まれます。空グラフや範囲外の入力には `SCCGraph` を使います。

通常版・軽量版とも、対応判定は時間・追加空間ともに $$O(1)$$、分解は時間・追加空間ともに $$O(n+m)$$ です。添字を列挙する固定長の表には $$O(1)$$ 空間を使います。
