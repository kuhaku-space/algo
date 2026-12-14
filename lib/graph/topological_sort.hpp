#pragma once
#include <vector>
#include "graph/graph.hpp"

/// @brief トポロジカルソート（Kahn 法）
/// @tparam G グラフ型（`list_graph<T>` / `csr_graph<T>` のいずれでも可）
/// @return すべての辺 $u \to v$ で $u$ が $v$ より前に来る頂点の列。閉路があれば空。
/// @complexity $O(V+E)$
template <graph_type G>
std::vector<int> topological_sort(const G &g) {
    int n = g.size();
    std::vector<int> indeg(n);
    for (int v = 0; v < n; ++v) {
        for (auto &e : g[v]) ++indeg[e.to()];
    }
    // res を入次数 0 の頂点のキューとしても使う
    std::vector<int> res;
    res.reserve(n);
    for (int v = 0; v < n; ++v) {
        if (indeg[v] == 0) res.emplace_back(v);
    }
    for (int i = 0; i < (int)res.size(); ++i) {
        for (auto &e : g[res[i]]) {
            if (--indeg[e.to()] == 0) res.emplace_back(e.to());
        }
    }
    if ((int)res.size() < n) return {};
    return res;
}
