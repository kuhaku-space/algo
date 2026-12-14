#pragma once
#include <algorithm>
#include <functional>
#include <queue>
#include <vector>
#include "data_structure/union_find.hpp"
#include "graph/graph.hpp"

/// @file
/// @brief 最小全域森 (minimum_spanning_tree)
/// @details 辺の一覧を持つグラフ（`ListGraph<T>` / `CsrGraph<T>`）には Kruskal 法、
///          持たないグラフ（`GridGraph` など）には Prim 法を使う。どちらも非連結なら最小全域森を返す。
/// @code
/// #include <iostream>
/// #include "graph/minimum_spanning_tree.hpp"
///
/// int main() {
///     UndirectedListGraph<int> g(4);
///     g.add_edge(0, 1, 3);
///     g.add_edge(1, 2, 1);
///     g.add_edge(0, 2, 2);
///     g.add_edge(2, 3, 5);
///     long long cost = 0;
///     for (auto &e : minimum_spanning_tree(g)) cost += e.weight();
///     std::cout << cost << '\n';  // 8
/// }
/// @endcode

/// @brief 無向グラフの最小全域森を返す
/// @details `num_edges()` と `get_edge(id)` を持つグラフでは、辺 ID ごとに 1 本ずつ集めて Kruskal 法で求める
///          （無向辺の往復を重複して数えない）。持たないグラフでは、未訪問の頂点ごとに Prim 法を始め直す。
/// @tparam G 重み付きグラフ型（`UndirectedListGraph<T>` / `UndirectedCsrGraph<T>` / `GridGraph` など）。
///           辺の向きを無視して解くので、有向グラフ型（`ListGraph<T>` / `CsrGraph<T>`）は受け付けない
/// @return 最小全域森の辺。辺の数は「頂点数 − 連結成分数」。
/// @complexity $O(E\log E)$
template <weighted_graph_type G>
std::vector<graph_edge_t<G>> minimum_spanning_tree(const G &g) {
    static_assert(!directed_graph_type<G>, "minimum_spanning_tree には無向グラフを渡す");
    using E = graph_edge_t<G>;
    int n = g.size();
    std::vector<E> res;
    if constexpr (requires {
                      g.num_edges();
                      g.get_edge(0);
                  }) {
        // Kruskal 法
        int m = g.num_edges();
        std::vector<E> edges;
        edges.reserve(m);
        for (int id = 0; id < m; ++id) edges.emplace_back(g.get_edge(id));
        std::sort(edges.begin(), edges.end());
        UnionFind uf(n);
        for (auto &e : edges) {
            if (uf.unite(e.from(), e.to())) res.emplace_back(e);
        }
    } else {
        // Prim 法: 木に入った頂点から出る辺をヒープに積み、木の外へ向かう最小の辺を採る
        std::vector<bool> visited(n);
        std::priority_queue<E, std::vector<E>, std::greater<>> heap;
        for (int s = 0; s < n; ++s) {
            if (visited[s]) continue;
            visited[s] = true;
            for (auto &e : g[s]) heap.emplace(e);
            while (!heap.empty()) {
                auto edge = heap.top();
                heap.pop();
                int v = edge.to();
                if (visited[v]) continue;
                visited[v] = true;
                res.emplace_back(edge);
                for (auto &e : g[v]) {
                    if (!visited[e.to()]) heap.emplace(e);
                }
            }
        }
    }
    return res;
}
