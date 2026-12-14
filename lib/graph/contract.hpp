#pragma once
#include <algorithm>
#include <cassert>
#include <type_traits>
#include <vector>
#include "graph/graph.hpp"

/// @file
/// @brief グラフの縮約（同じ成分の頂点を 1 頂点にまとめる）
/// @details 頂点を成分番号でまとめ、成分をまたぐ辺だけを残したグラフを作る。
/// `strongly_connected_components` の結果を渡せば強連結成分を縮約した DAG に、
/// `two_edge_connected_components` の結果を渡せば橋だけを辺に持つ森（bridge tree）になる。

/// @brief 各頂点を成分番号の頂点にまとめたグラフを返す
/// @details 辺 $u \to v$ を `comp[u]` $\to$ `comp[v]` に置き換え、`comp[u] == comp[v]` の辺は捨てる。
/// 多重辺はまとめずに残す。辺は元の辺 ID の昇順に追加するので、返すグラフの辺 ID は、
/// 残った辺に元の辺 ID の昇順で 0 から振り直したものになる。
/// 無向グラフ型なら無向グラフを、それ以外なら有向グラフを返す。
/// 実重み付きなら元の重みを持ち、重みなしなら重みなしのまま。
/// @tparam G グラフ型（`ListGraph<T, Directed>` / `CsrGraph<T, Directed>` のいずれでも可）
/// @param g 頂点数 $n$ のグラフ。$m$ は辺 ID の最大値 $+ 1$（`add_edge` で作ったグラフなら `num_edges()`）
/// @param comp 長さ $n$ の配列。`comp[v]` が頂点 `v` の成分番号で、0 以上
/// @return 頂点数 $k$（`comp` の最大値 $+ 1$、$n = 0$ なら 0）の `ListGraph`
///         （`g` が無向グラフ型なら `UndirectedListGraph`）。重みの型は `g` と同じ
/// @complexity $O(n + m)$
/// @code
/// #include <iostream>
/// #include "graph/contract.hpp"
/// #include "graph/graph.hpp"
/// #include "graph/strongly_connected_components.hpp"
///
/// int main() {
///     // 0 <-> 1 の閉路から 2 へ向かう辺が 2 本
///     ListGraph<int> g(3);
///     g.add_edge(0, 1, 5);
///     g.add_edge(1, 0, 3);
///     g.add_edge(0, 2, 7);
///     g.add_edge(1, 2, 4);
///     auto h = contract(g, strongly_connected_components(g));
///     std::cout << h.size() << '\n';
///     for (int v = 0; v < h.size(); ++v) {
///         for (auto &e : h[v]) std::cout << v << " -> " << e.to() << " (" << e.weight() << ")\n";
///     }
/// }
/// @endcode
template <graph_type G>
auto contract(const G &g, const std::vector<int> &comp) {
    using W = graph_weight_arg_t<G>;
    int n = g.size();
    assert((int)comp.size() == n);
    int k = 0;
    for (int c : comp) {
        assert(c >= 0);
        k = std::max(k, c + 1);
    }
    internal::edges_by_id es(g);
    ListGraph<W, !undirected_graph_type<G>> res(k);
    for (int i = 0; i < es.size(); ++i) {
        if (!es.found[i]) continue;
        int x = comp[es.from[i]], y = comp[es.to[i]];
        if (x == y) continue;
        if constexpr (std::is_void_v<W>) res.add_edge(x, y);
        else res.add_edge(x, y, es.weight[i]);
    }
    return res;
}
