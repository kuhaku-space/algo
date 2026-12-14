#pragma once
#include <type_traits>
#include <vector>
#include "graph/graph.hpp"

/// @file
/// @brief 辺の細分（各辺に中点を追加する）
/// @details すべての辺の間に新しい頂点を 1 つずつ挟んだグラフを作る。
/// 経路の長さがちょうど 2 倍になるので、木の直径が偶数になって中心が 1 頂点に定まるなど、
/// 偶奇による場合分けを消したいときに使う。

/// @brief 各辺に中点を追加したグラフを返す
/// @details 辺 ID が `i` の辺 $u \to v$ を、新しい頂点 $n + i$ を挟んだ 2 本の辺
/// $u \to n + i$・$n + i \to v$ に置き換える。元の頂点の番号は変わらない。
/// 無向グラフ型なら無向グラフを、それ以外なら有向グラフを返し、
/// 辺 ID が飛ばずに振られていれば、返すグラフでは前半の辺の ID が $2i$、後半の辺の ID が
/// $2i + 1$ になる。
/// 実重み付きなら 2 本とも元の重みを持ち、重みなしなら重みなしのままなので、
/// どちらでも任意の 2 頂点間の距離はちょうど 2 倍になる。
/// @tparam G グラフ型（`ListGraph<T, Directed>` / `CsrGraph<T, Directed>` のいずれでも可）
/// @param g 頂点数 $n$ のグラフ。$m$ は辺 ID の最大値 $+ 1$（`add_edge` で作ったグラフなら `num_edges()`）
/// @return 頂点数 $n + m$ の `ListGraph`（`g` が無向グラフ型なら `UndirectedListGraph`）。重みの型は `g` と同じ。
///         格納されていない辺 ID の頂点 $n + i$ は孤立点になる
/// @complexity $O(n + m)$
/// @code
/// #include <iostream>
/// #include "graph/graph.hpp"
/// #include "graph/subdivide_edges.hpp"
///
/// int main() {
///     UndirectedListGraph<int> g(3);
///     g.add_edge(0, 1, 5);  // 辺 0
///     g.add_edge(1, 2, 7);  // 辺 1
///     auto h = subdivide_edges(g);
///     std::cout << h.size() << '\n';
///     for (int v = 0; v < h.size(); ++v) {
///         for (auto &e : h[v]) std::cout << v << " -> " << e.to() << " (" << e.weight() << ")\n";
///     }
/// }
/// @endcode
template <graph_type G>
auto subdivide_edges(const G &g) {
    using W = graph_weight_arg_t<G>;
    int n = g.size();
    internal::edges_by_id es(g);
    int m = es.size();
    ListGraph<W, !undirected_graph_type<G>> res(n + m);
    for (int i = 0; i < m; ++i) {
        if (!es.found[i]) continue;
        auto add = [&](int a, int b) {
            if constexpr (std::is_void_v<W>) res.add_edge(a, b);
            else res.add_edge(a, b, es.weight[i]);
        };
        add(es.from[i], n + i);
        add(n + i, es.to[i]);
    }
    return res;
}
