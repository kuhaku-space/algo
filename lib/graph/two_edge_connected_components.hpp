#pragma once
#include <algorithm>
#include <vector>
#include "graph/graph.hpp"

/// @brief 二辺連結成分分解
/// @details 橋をすべて取り除いたときの連結成分に頂点を分ける。同じ成分の 2 頂点は、
///          辺を共有しない 2 本の道で結ばれる。多重辺は橋にならず、自己ループは成分に影響しない。
///          `LowLink` と同じく、無向辺の往復が同じ辺 ID を持つことで親へ戻る辺を見分ける。
/// @tparam G 無向グラフ型（`UndirectedListGraph<T>` / `UndirectedCsrGraph<T>` など）
/// @return 各頂点の成分番号（0 始まり）。成分数は最大値 + 1。頂点数 0 なら空
/// @complexity $O(V+E)$
/// @code
/// #include <iostream>
/// #include "graph/graph.hpp"
/// #include "graph/two_edge_connected_components.hpp"
///
/// int main() {
///     // 0-1-2-0 の三角形と、橋 2-3
///     UndirectedListGraph<void> g(4);
///     g.add_edge(0, 1);
///     g.add_edge(1, 2);
///     g.add_edge(2, 0);
///     g.add_edge(2, 3);
///     for (int c : two_edge_connected_components(g)) std::cout << c << ' ';
///     std::cout << '\n';
/// }
/// @endcode
template <undirected_graph_type G>
std::vector<int> two_edge_connected_components(const G &g) {
    int n = g.size();
    std::vector<int> ord(n, -1), low(n), comp(n, -1);
    // 成分が確定していない頂点を訪問順に積む。v を出るときに low[v] == ord[v] なら、
    // v より上に積まれた頂点が v と同じ成分になる（v に入ってきた辺が橋）。
    std::vector<int> pending;
    pending.reserve(n);
    // 反復 DFS（再帰だと深いグラフでスタックオーバーフローしうる）
    struct frame {
        int v, parent_edge_id, idx;
        internal::adjacency_ref<G> adj;  // 1 回だけ評価した g[v]
    };
    std::vector<frame> stk;
    stk.reserve(n);
    int number = 0, k = 0;
    for (int s = 0; s < n; ++s) {
        if (ord[s] != -1) continue;
        ord[s] = low[s] = number++;
        pending.emplace_back(s);
        stk.push_back({s, -1, 0, {g, s}});
        while (!stk.empty()) {
            frame &f = stk.back();
            int v = f.v;
            if (f.idx < (int)f.adj.get().size()) {
                const auto &e = f.adj.get()[f.idx++];
                if (e.id() == f.parent_edge_id) continue;  // 親へ来た辺そのものは無視
                int to = e.to();
                if (ord[to] == -1) {
                    ord[to] = low[to] = number++;
                    pending.emplace_back(to);
                    stk.push_back({to, e.id(), 0, {g, to}});
                } else {
                    low[v] = std::min(low[v], ord[to]);
                }
            } else {
                stk.pop_back();
                if (low[v] == ord[v]) {
                    int u;
                    do {
                        u = pending.back();
                        pending.pop_back();
                        comp[u] = k;
                    } while (u != v);
                    ++k;
                }
                if (!stk.empty()) {
                    int p = stk.back().v;
                    low[p] = std::min(low[p], low[v]);
                }
            }
        }
    }
    return comp;
}
