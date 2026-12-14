#pragma once
#include <algorithm>
#include <utility>
#include <vector>
#include "graph/graph.hpp"

/// @brief トポロジカルソート
/// @details DFS の帰りがけ順を反転した順序を返す。
/// @tparam G グラフ型（`list_graph<T>` / `csr_graph<T>` のいずれでも可）
/// @return すべての辺 $u \to v$ で $u$ が $v$ より前に来る頂点の列。閉路があれば空。
/// @complexity $O(V+E)$
template <graph_type G>
std::vector<int> topological_sort(const G &g) {
    int n = g.size();
    enum : char { unvisited, on_stack, done };
    std::vector<char> state(n, unvisited);
    std::vector<int> res;
    res.reserve(n);
    // 反復 DFS（再帰だと深いグラフでスタックオーバーフローしうる）。
    // 子を処理し終えた後に res へ push する帰りがけ順を再現し、最後に反転する。
    // 探索中（on_stack）の頂点へ戻る辺があれば閉路がある。
    std::vector<std::pair<int, int>> stk;
    stk.reserve(n);
    for (int i = 0; i < n; ++i) {
        if (state[i] != unvisited) continue;
        state[i] = on_stack;
        stk.emplace_back(i, 0);
        while (!stk.empty()) {
            auto &[v, idx] = stk.back();
            if (idx < (int)g[v].size()) {
                int to = g[v][idx++].to();
                if (state[to] == on_stack) return {};
                if (state[to] == unvisited) {
                    state[to] = on_stack;
                    stk.emplace_back(to, 0);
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
