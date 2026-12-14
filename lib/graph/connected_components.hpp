#pragma once
#include <utility>
#include <vector>
#include "graph/graph.hpp"
#include "internal/internal_csr.hpp"

/// @brief 連結成分分解
/// @details 辺の向きを無視して互いに行き来できる頂点を同じ成分にまとめる（有向グラフでは弱連結成分）。
///          成分には、成分内で最小の頂点番号の昇順に 0 から番号を振る。孤立点は 1 頂点の成分になる。
///          各成分を別々のグラフとして取り出すには、結果を `induced_subgraphs` に渡す。
/// @tparam G グラフ型（`ListGraph<T, Directed>` / `CsrGraph<T, Directed>` のいずれでも可）
/// @return 各頂点の成分番号（0 始まり）。成分数は最大値 + 1。頂点数 0 なら空
/// @complexity $O(V+E)$
/// @code
/// #include <iostream>
/// #include "graph/connected_components.hpp"
/// #include "graph/graph.hpp"
///
/// int main() {
///     // 0-2 と 1-3-4 の 2 成分
///     UndirectedListGraph<void> g(5);
///     g.add_edge(0, 2);
///     g.add_edge(3, 1);
///     g.add_edge(4, 3);
///     for (int c : connected_components(g)) std::cout << c << ' ';
///     std::cout << '\n';
/// }
/// @endcode
template <graph_type G>
std::vector<int> connected_components(const G &g) {
    int n = g.size();
    // 無向グラフ型でなければ、辺を逆向きにも辿れるよう逆辺を用意する
    constexpr bool need_reverse = !undirected_graph_type<G>;
    internal::Csr<int> rev;
    if constexpr (need_reverse) {
        std::vector<std::pair<int, int>> es;
        for (int v = 0; v < n; ++v) {
            for (auto &e : g[v]) es.emplace_back(e.to(), v);
        }
        rev = internal::Csr<int>(n, es);
    }
    std::vector<int> comp(n, -1), que(n);
    int head = 0, tail = 0, k = 0;
    auto visit = [&](int v) {
        if (comp[v] != -1) return;
        comp[v] = k;
        que[tail++] = v;
    };
    for (int s = 0; s < n; ++s) {
        if (comp[s] != -1) continue;
        visit(s);
        while (head < tail) {
            int v = que[head++];
            for (auto &e : g[v]) visit(e.to());
            if constexpr (need_reverse) {
                for (int u : rev[v]) visit(u);
            }
        }
        ++k;
    }
    return comp;
}
