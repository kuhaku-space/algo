#pragma once
#include <algorithm>
#include <vector>
#include "graph/graph.hpp"

/// @brief トポロジカルソート
/// @details DFS の帰りがけ順を反転した順序を返す。
/// @tparam G 有向グラフ型（`ListGraph<T>` / `CsrGraph<T>` / `GridGraph` など。無向グラフ型は不可）
/// @return すべての辺 $u \to v$ で $u$ が $v$ より前に来る頂点の列。閉路があれば空。
/// @complexity $O(V+E)$
template <graph_type G>
std::vector<int> topological_sort(const G &g) {
    static_assert(!undirected_graph_type<G>, "topological_sort には有向グラフを渡す");
    int n = g.size();
    enum : char { unvisited, on_stack, done };
    std::vector<char> state(n, unvisited);
    std::vector<int> res;
    res.reserve(n);
    // 反復 DFS（再帰だと深いグラフでスタックオーバーフローしうる）。
    // 子を処理し終えた後に res へ push する帰りがけ順を再現し、最後に反転する。
    // 探索中（on_stack）の頂点へ戻る辺があれば閉路がある。
    // 各フレームは頂点・隣接の走査位置と、1 回だけ評価した g[v] を持つ。
    struct frame {
        int v, idx;
        internal::adjacency_ref<G> adj;
    };
    std::vector<frame> stk;
    stk.reserve(n);
    for (int i = 0; i < n; ++i) {
        if (state[i] != unvisited) continue;
        state[i] = on_stack;
        stk.push_back({i, 0, {g, i}});
        while (!stk.empty()) {
            auto &[v, idx, adj] = stk.back();
            if (idx < (int)adj.get().size()) {
                int to = adj.get()[idx++].to();
                if (state[to] == on_stack) return {};
                if (state[to] == unvisited) {
                    state[to] = on_stack;
                    stk.push_back({to, 0, {g, to}});
                }
            } else {
                state[v] = done;
                res.emplace_back(v);
                stk.pop_back();
            }
        }
    }
    std::reverse(res.begin(), res.end());
    return res;
}
