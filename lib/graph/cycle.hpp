#pragma once
#include <algorithm>
#include <utility>
#include <vector>
#include "graph/graph.hpp"

/// @brief 有向グラフの閉路検出（閉路を構成する辺 ID 列を返す）
/// @return 閉路を構成する辺 ID の列（入力順で連結する）。閉路が無ければ空。
/// @note 各辺 ID は `list_graph::add_edge` の追加順（= 入力順）。多重辺・自己ループに対応。
/// @tparam G グラフ型（`list_graph<T>` / `csr_graph<T>` のいずれでも可）
/// @complexity $O(V+E)$
template <graph_type G>
std::vector<int> cycle_detection_directed(const G &g) {
    struct cursor {
        int idx;
        internal::adjacency_ref<G> adj;
    };
    int n = g.size();
    enum { unvisited, on_stack, done };
    std::vector<int> state(n, unvisited);
    // 現在の探索パス: vertices[i] へ入ってきた辺 ID が in_edge[i]（根は -1）
    std::vector<int> vertices, in_edge;
    std::vector<int> cycle;

    // 反復 DFS（再帰だと深いグラフでスタックオーバーフローしうる）
    for (int s = 0; s < n && cycle.empty(); ++s) {
        if (state[s] != unvisited) continue;
        std::vector<cursor> idx_stack;  // 各頂点の隣接リスト走査位置と、1 回だけ評価した g[v]
        vertices.emplace_back(s);
        in_edge.emplace_back(-1);
        idx_stack.push_back({0, {g, s}});
        state[s] = on_stack;
        while (!vertices.empty()) {
            int v = vertices.back();
            auto &cur = idx_stack.back();
            if (cur.idx < (int)cur.adj.get().size()) {
                auto e = cur.adj.get()[cur.idx++];
                int to = e.to();
                int eid = e.id();
                if (state[to] == unvisited) {
                    state[to] = on_stack;
                    vertices.emplace_back(to);
                    in_edge.emplace_back(eid);
                    idx_stack.push_back({0, {g, to}});
                } else if (state[to] == on_stack) {
                    // back edge 発見: パス上の to から現在の v までが閉路。
                    // vertices 上で to の位置を探し、そこから末尾までの in_edge と
                    // 今の辺 e を連結する。
                    int pos = (int)vertices.size() - 1;
                    while (vertices[pos] != to) --pos;
                    for (int i = pos + 1; i < (int)vertices.size(); ++i) cycle.emplace_back(in_edge[i]);
                    cycle.emplace_back(eid);
                    break;
                }
                // state[to] == done なら無視
            } else {
                state[v] = done;
                vertices.pop_back();
                in_edge.pop_back();
                idx_stack.pop_back();
            }
        }
        if (cycle.empty()) {
            vertices.clear();
            in_edge.clear();
        }
    }
    return cycle;
}

/// @brief 無向グラフの閉路検出（閉路を構成する頂点列と辺 ID 列を返す）
/// @return {頂点列, 辺 ID 列}。閉路が無ければ両方空。
/// @note 無向辺は `list_graph::add_edges` で追加し、往復 2 本に同じ ID が振られていること。
///       自己ループは長さ 1、多重辺は長さ 2 の閉路として検出する。
/// @tparam G グラフ型（`list_graph<T>` / `csr_graph<T>` のいずれでも可）
/// @complexity $O(V+E)$
template <graph_type G>
std::pair<std::vector<int>, std::vector<int>> cycle_detection_undirected(const G &g) {
    struct cursor {
        int idx;
        internal::adjacency_ref<G> adj;
    };
    int n = g.size();
    // 自己ループは長さ 1 の閉路
    for (int v = 0; v < n; ++v) {
        for (auto &e : g[v]) {
            if (e.to() == v) return {{v}, {e.id()}};
        }
    }

    enum { unvisited, on_stack, done };
    std::vector<int> state(n, unvisited);
    // 探索パス: vertices[i] へ入ってきた辺 ID が in_edge[i]（根は -1）
    std::vector<int> vertices, in_edge;
    std::vector<int> cyc_v, cyc_e;

    for (int s = 0; s < n && cyc_v.empty(); ++s) {
        if (state[s] != unvisited) continue;
        std::vector<cursor> idx_stack;  // 各頂点の隣接リスト走査位置と、1 回だけ評価した g[v]
        vertices.emplace_back(s);
        in_edge.emplace_back(-1);
        idx_stack.push_back({0, {g, s}});
        state[s] = on_stack;
        while (!vertices.empty()) {
            int v = vertices.back();
            auto &cur = idx_stack.back();
            if (cur.idx < (int)cur.adj.get().size()) {
                auto e = cur.adj.get()[cur.idx++];
                int to = e.to();
                int eid = e.id();
                // 親へ戻る辺（来た辺そのもの）は無視。多重辺は ID が異なるので
                // ここでは弾かれず、下の back edge 検出で長さ 2 の閉路になる。
                if (eid == in_edge.back()) continue;
                if (state[to] == unvisited) {
                    state[to] = on_stack;
                    vertices.emplace_back(to);
                    in_edge.emplace_back(eid);
                    idx_stack.push_back({0, {g, to}});
                } else if (state[to] == on_stack) {
                    // back edge 発見: パス上の to から現在の v までが閉路。
                    int pos = (int)vertices.size() - 1;
                    while (vertices[pos] != to) --pos;
                    for (int i = pos; i < (int)vertices.size(); ++i) cyc_v.emplace_back(vertices[i]);
                    for (int i = pos + 1; i < (int)vertices.size(); ++i) cyc_e.emplace_back(in_edge[i]);
                    cyc_e.emplace_back(eid);
                    break;
                }
            } else {
                state[v] = done;
                vertices.pop_back();
                in_edge.pop_back();
                idx_stack.pop_back();
            }
        }
        if (cyc_v.empty()) {
            vertices.clear();
            in_edge.clear();
        }
    }
    return {cyc_v, cyc_e};
}

/// @brief 有向グラフに閉路があるか返す
/// @tparam G グラフ型（`list_graph<T>` / `csr_graph<T>` のいずれでも可）
/// @complexity $O(V+E)$
template <graph_type G>
bool has_cycle(const G &g) {
    return !cycle_detection_directed(g).empty();
}
