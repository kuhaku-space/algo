#pragma once
#include "graph/biconnected_components.hpp"
#include "graph/graph.hpp"

/// @brief block-cut tree を返す
/// @details 元の頂点 $v$（$0 \le v < n$）と、`biconnected_components(g)` の $i$ 番目の成分を表す
///          頂点 $n + i$ を持ち、成分 $i$ に属する各頂点 $v$ と $n + i$ を辺で結んだ森を返す。
///          元の頂点は、関節点なら次数 2 以上、それ以外なら次数 1 になる（孤立点も 1 頂点の成分と結ぶ）。
///          元の頂点と成分の頂点が交互に並ぶので、木の上で $u$ と $v$ を結ぶパスにある元の頂点が、
///          $u$ から $v$ へのどの道も必ず通る頂点になる。
///          `g` が連結なら木になる。辺は成分の番号順に、成分内は `vertices[i]` の順に追加する。
/// @tparam G 無向グラフ型（`UndirectedListGraph<T>` / `UndirectedCsrGraph<T>` など）
/// @return 頂点数 $n + k$（$k$ は成分数）の `UndirectedListGraph<void>`。頂点数 0 なら空
/// @complexity $O(V+E)$
/// @code
/// #include <iostream>
/// #include "graph/block_cut_tree.hpp"
/// #include "graph/graph.hpp"
///
/// int main() {
///     // 0-1-2-0 の三角形と、関節点 2 でつながる辺 2-3
///     UndirectedListGraph<void> g(4);
///     g.add_edge(0, 1);
///     g.add_edge(1, 2);
///     g.add_edge(2, 0);
///     g.add_edge(2, 3);
///     auto t = block_cut_tree(g);
///     std::cout << t.size() << '\n';
///     for (int v = 0; v < t.size(); ++v) {
///         std::cout << v << ':';
///         for (auto &e : t[v]) std::cout << ' ' << e.to();
///         std::cout << '\n';
///     }
/// }
/// @endcode
template <undirected_graph_type G>
UndirectedListGraph<void> block_cut_tree(const G &g) {
    int n = g.size();
    auto bcc = biconnected_components(g);
    int k = bcc.vertices.size();
    UndirectedListGraph<void> res(n + k);
    for (int i = 0; i < k; ++i) {
        for (int v : bcc.vertices[i]) res.add_edge(n + i, v);
    }
    return res;
}
