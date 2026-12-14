#pragma once
#include <utility>
#include <vector>
#include "graph/graph.hpp"

namespace internal {

/// @brief 反復 DFS で閉路を 1 つ探す。Undirected なら来た辺（同じ ID）を戻らない。
/// @details 再帰だと深いグラフでスタックオーバーフローしうるので反復で書く。
/// @complexity $O(V+E)$
template <bool Undirected, class G>
std::pair<std::vector<int>, std::vector<int>> cycle_detection_impl(const G &g) {
    struct cursor {
        int idx;
        adjacency_ref<G> adj;
    };
    int n = g.size();
    if constexpr (Undirected) {
        // 自己ループは長さ 1 の閉路。DFS では来た辺と区別できないので先に探す。
        for (int v = 0; v < n; ++v) {
            for (const auto &e : g[v]) {
                if (e.to() == v) return {{v}, {e.id()}};
            }
        }
    }

    enum { unvisited, on_stack, done };
    std::vector<int> state(n, unvisited);
    // 探索パス: vertices[i] へ入ってきた辺 ID が in_edge[i]（根は -1）
    std::vector<int> vertices, in_edge;
    std::vector<cursor> idx_stack;  // 各頂点の隣接リスト走査位置と、1 回だけ評価した g[v]
    for (int s = 0; s < n; ++s) {
        if (state[s] != unvisited) continue;
        vertices.emplace_back(s);
        in_edge.emplace_back(-1);
        idx_stack.push_back({0, {g, s}});
        state[s] = on_stack;
        while (!vertices.empty()) {
            auto &cur = idx_stack.back();
            if (cur.idx == (int)cur.adj.get().size()) {
                state[vertices.back()] = done;
                vertices.pop_back();
                in_edge.pop_back();
                idx_stack.pop_back();
                continue;
            }
            const auto &e = cur.adj.get()[cur.idx++];
            int to = e.to(), eid = e.id();
            // 多重辺は ID が異なるのでここでは弾かれず、長さ 2 の閉路になる。
            if constexpr (Undirected) {
                if (eid == in_edge.back()) continue;
            }
            if (state[to] == unvisited) {
                state[to] = on_stack;
                vertices.emplace_back(to);
                in_edge.emplace_back(eid);
                idx_stack.push_back({0, {g, to}});
            } else if (state[to] == on_stack) {
                // back edge: パス上の to から末尾までと e が閉路になる
                int pos = (int)vertices.size() - 1;
                while (vertices[pos] != to) --pos;
                std::vector<int> cyc_e(in_edge.begin() + pos + 1, in_edge.end());
                cyc_e.emplace_back(eid);
                return {std::vector<int>(vertices.begin() + pos, vertices.end()), std::move(cyc_e)};
            }
        }
    }
    return {};
}

}  // namespace internal

/// @brief 閉路を 1 つ検出する
/// @return {頂点列, 辺 ID 列}。頂点列の i 番目から i+1 番目（末尾からは先頭）へ辺 ID 列の i
/// 番目で進む。閉路が無ければ両方空。
/// @note 向きはグラフ型で決まる: `UndirectedListGraph` などの無向グラフ型では来た辺を戻らず、
///       それ以外（`GridGraph` を含む）は有向グラフとして探す。自己ループは長さ 1、多重辺は長さ 2
///       の閉路として検出する。
/// @tparam G グラフ型（`ListGraph<T, Directed>` / `CsrGraph<T, Directed>` / `GridGraph` など）
/// @complexity $O(V+E)$
template <graph_type G>
std::pair<std::vector<int>, std::vector<int>> cycle_detection(const G &g) {
    return internal::cycle_detection_impl<undirected_graph_type<G>>(g);
}

/// @brief 閉路があるか返す
/// @note 向きの扱いは `cycle_detection` と同じ。
/// @tparam G グラフ型（`ListGraph<T, Directed>` / `CsrGraph<T, Directed>` / `GridGraph` など）
/// @complexity $O(V+E)$
template <graph_type G>
bool has_cycle(const G &g) {
    return !cycle_detection(g).second.empty();
}
