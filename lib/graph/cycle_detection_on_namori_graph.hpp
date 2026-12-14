#pragma once
#include <vector>
#include "graph/graph.hpp"

/// @brief なもりグラフ上のサイクル検出
/// @details 各連結成分がちょうど 1 つの閉路を持つ無向グラフ（なもりグラフ）で、閉路と、
///          閉路へ向かう木の向きを求める。
/// @tparam G 無向グラフ（`UndirectedListGraph<T>` / `UndirectedCsrGraph<T>` など）。有向グラフ型（`ListGraph<T>` /
/// `CsrGraph<T>`）は受け付けない
/// @return 長さ $V$ の配列。閉路上の頂点は $-1$、それ以外の頂点は閉路へ 1 歩近づく隣接頂点
/// @complexity $O(V+E)$
template <graph_type G>
std::vector<int> cycle_detection_on_namori_graph(const G &g) {
    static_assert(!directed_graph_type<G>, "cycle_detection_on_namori_graph には無向グラフを渡す");
    int n = g.size();
    std::vector<int> cnt(n);
    std::vector<int> st;
    st.reserve(n);
    for (int i = 0; i < n; ++i) {
        cnt[i] = g[i].size();
        if (cnt[i] == 1) st.emplace_back(i);
    }
    while (!st.empty()) {
        int x = st.back();
        st.pop_back();
        for (auto &e : g[x]) {
            if ((--cnt[e.to()]) == 1) st.emplace_back(e.to());
        }
    }

    std::vector<int> parent(n, -2);
    st.clear();
    for (int i = 0; i < n; ++i) {
        if (cnt[i] >= 2) {
            parent[i] = -1;
            st.emplace_back(i);
        }
    }

    while (!st.empty()) {
        int x = st.back();
        st.pop_back();
        for (auto &e : g[x]) {
            if (parent[e.to()] == -2) {
                parent[e.to()] = x;
                st.emplace_back(e.to());
            }
        }
    }

    return parent;
}
