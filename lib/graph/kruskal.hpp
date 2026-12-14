#pragma once
#include <algorithm>
#include <concepts>
#include <vector>
#include "data_structure/union_find.hpp"
#include "graph/graph.hpp"

/// @brief クラスカル法（無向グラフの最小全域森）
/// @details 辺は辺 ID ごとに `get_edge(id)` で 1 本ずつ見るので、無向辺の往復を重複してソートしない。
/// @tparam G 重み付きグラフ型（`list_graph<T>` / `csr_graph<T>` のいずれでも可）
/// @return 最小全域森の辺（`get_edge` が返す向き）
/// @complexity $O(E\log E)$
template <weighted_graph_type G>
requires requires(const G &g, int id) {
    { g.num_edges() } -> std::convertible_to<int>;
    g.get_edge(id);
}
std::vector<graph_edge_t<G>> kruskal(const G &g) {
    using E = graph_edge_t<G>;
    int m = g.num_edges();
    std::vector<E> edge_list;
    edge_list.reserve(m);
    for (int id = 0; id < m; ++id) edge_list.emplace_back(g.get_edge(id));
    std::sort(edge_list.begin(), edge_list.end());
    UnionFind uf(g.size());
    std::vector<E> res;
    for (auto &e : edge_list) {
        if (uf.unite(e.from(), e.to())) res.emplace_back(e);
    }
    return res;
}
