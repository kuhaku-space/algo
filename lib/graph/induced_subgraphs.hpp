#pragma once
#include <algorithm>
#include <cassert>
#include <type_traits>
#include <vector>
#include "graph/graph.hpp"

/// @file
/// @brief 誘導部分グラフへの分割（成分ごとに別のグラフへ切り出す）
/// @details 頂点を成分番号で分け、各成分の頂点集合が誘導する部分グラフを、頂点番号と辺 ID を
/// 0 から振り直した別々のグラフとして作る。
/// `connected_components` の結果を渡せば連結グラフへの分割に、`strongly_connected_components` の結果を
/// 渡せば各強連結成分の部分グラフになる。成分を 1 頂点にまとめる `contract` とは逆に、成分の中身を取り出す。

/// @brief 誘導部分グラフへの分割の結果
/// @details 成分 $k$ の頂点 $i$ は元の頂点 `vertices[k][i]`、辺 ID $j$ は元の辺 ID `edges[k][j]` に対応する。
///          逆に、元の頂点 $v$ は成分 `comp[v]` の頂点 `index[v]` に対応する。
/// @tparam W 辺の重みの型。`void` なら重みなし
/// @tparam Directed `true` なら有向グラフ、`false` なら無向グラフ
/// @complexity データ型で実行時計算量はない
template <class W, bool Directed>
struct InducedSubgraphs {
    /// @brief 各成分の誘導部分グラフ
    std::vector<ListGraph<W, Directed>> graphs;
    /// @brief 各成分の頂点の元の頂点番号。元の頂点番号の昇順
    std::vector<std::vector<int>> vertices;
    /// @brief 各成分の辺の元の辺 ID。元の辺 ID の昇順
    std::vector<std::vector<int>> edges;
    /// @brief 元の各頂点の、属する成分の中での頂点番号
    std::vector<int> index;
};

/// @brief 各成分が誘導する部分グラフに分割する
/// @details 両端点が同じ成分にある辺だけを、その成分のグラフに残す。成分をまたぐ辺は捨てる。
/// 各成分の頂点は元の頂点番号の昇順に、辺は元の辺 ID の昇順に 0 から番号を振り直す。
/// 多重辺と自己ループはそのまま残す。
/// 無向グラフ型なら無向グラフを、それ以外なら有向グラフを返す。
/// 実重み付きなら元の重みを持ち、重みなしなら重みなしのまま。
/// 頂点を持たない成分番号（`comp` に現れない番号）は、頂点数 0 のグラフになる。
/// @tparam G グラフ型（`ListGraph<T, Directed>` / `CsrGraph<T, Directed>` のいずれでも可）
/// @param g 頂点数 $n$ のグラフ。$m$ は辺 ID の最大値 $+ 1$（`add_edge` で作ったグラフなら `num_edges()`）
/// @param comp 長さ $n$ の配列。`comp[v]` が頂点 `v` の成分番号で、0 以上
/// @return 成分数 $k$（`comp` の最大値 $+ 1$、$n = 0$ なら 0）の `InducedSubgraphs`。
///         各グラフは `ListGraph`（`g` が無向グラフ型なら `UndirectedListGraph`）で、重みの型は `g` と同じ
/// @complexity $O(n + m + k)$
/// @code
/// #include <iostream>
/// #include "graph/connected_components.hpp"
/// #include "graph/graph.hpp"
/// #include "graph/induced_subgraphs.hpp"
///
/// int main() {
///     // 0-2 と 1-3-4 の 2 成分
///     UndirectedListGraph<int> g(5);
///     g.add_edge(0, 2, 5);
///     g.add_edge(3, 1, 7);
///     g.add_edge(4, 3, 9);
///     auto res = induced_subgraphs(g, connected_components(g));
///     for (int k = 0; k < (int)res.graphs.size(); ++k) {
///         auto &h = res.graphs[k];
///         std::cout << "component " << k << ':';
///         for (int v : res.vertices[k]) std::cout << ' ' << v;
///         std::cout << '\n';
///         for (int j = 0; j < h.num_edges(); ++j) {
///             auto &e = h.get_edge(j);
///             std::cout << "  " << e.from() << " - " << e.to() << " (" << e.weight() << "), original edge "
///                       << res.edges[k][j] << '\n';
///         }
///     }
/// }
/// @endcode
template <graph_type G>
auto induced_subgraphs(const G &g, const std::vector<int> &comp) {
    using W = graph_weight_arg_t<G>;
    int n = g.size();
    assert((int)comp.size() == n);
    int k = 0;
    for (int c : comp) {
        assert(c >= 0);
        k = std::max(k, c + 1);
    }
    InducedSubgraphs<W, !undirected_graph_type<G>> res;
    res.vertices.resize(k);
    res.edges.resize(k);
    res.index.resize(n);
    for (int v = 0; v < n; ++v) {
        res.index[v] = res.vertices[comp[v]].size();
        res.vertices[comp[v]].emplace_back(v);
    }
    res.graphs.reserve(k);
    for (int c = 0; c < k; ++c) res.graphs.emplace_back(res.vertices[c].size());
    internal::edges_by_id es(g);
    for (int i = 0; i < es.size(); ++i) {
        if (!es.found[i]) continue;
        int u = es.from[i], v = es.to[i], c = comp[u];
        if (c != comp[v]) continue;
        res.edges[c].emplace_back(i);
        if constexpr (std::is_void_v<W>) res.graphs[c].add_edge(res.index[u], res.index[v]);
        else res.graphs[c].add_edge(res.index[u], res.index[v], es.weight[i]);
    }
    return res;
}
