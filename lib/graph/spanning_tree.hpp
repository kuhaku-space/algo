#pragma once
#include <type_traits>
#include <vector>
#include "graph/graph.hpp"

/// @brief 頂点 r を含む連結成分の BFS 木（全域木）を無向グラフとして返す
/// @details 木の辺は入力の辺の重みを保つ。重みなしグラフなら `UndirectedListGraph<void>` を返す。
///          r から到達できない頂点は孤立点になる。
/// @tparam G グラフ型（`ListGraph<T>` / `CsrGraph<T>` のいずれでも可）
/// @complexity $O(V+E)$
template <graph_type G>
UndirectedListGraph<graph_weight_arg_t<G>> spanning_tree(const G &g, int r = 0) {
    using W = graph_weight_arg_t<G>;
    int n = g.size();
    UndirectedListGraph<W> res(n);
    std::vector<bool> visited(n);
    // que を BFS のキューとして使う
    std::vector<int> que{r};
    que.reserve(n);
    visited[r] = true;
    for (int i = 0; i < (int)que.size(); ++i) {
        int x = que[i];
        for (auto &e : g[x]) {
            int to = e.to();
            if (visited[to]) continue;
            visited[to] = true;
            que.emplace_back(to);
            if constexpr (std::is_void_v<W>) res.add_edge(x, to);
            else res.add_edge(x, to, e.weight());
        }
    }
    return res;
}
