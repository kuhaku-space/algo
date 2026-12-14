#pragma once
#include <algorithm>
#include <concepts>
#include <optional>
#include <utility>
#include <vector>
#include "graph/graph.hpp"

/// @brief オイラー路
/// @details `vertices[i]` から辺 `edges[i]` を通って `vertices[i + 1]` へ進む。
///          `vertices` は `edges` より 1 つ長い。
/// @complexity データ型で実行時計算量はない
struct EulerianTrail {
    /// @brief 通る頂点の列
    std::vector<int> vertices;
    /// @brief 通る辺 ID の列。すべての辺 ID がちょうど 1 回ずつ現れる
    std::vector<int> edges;
};

/// @brief すべての辺をちょうど 1 回ずつ通る路（オイラー路）を 1 つ求める（Hierholzer 法）
/// @details 有向グラフ型なら辺の向きに沿って、無向グラフ型ならどちらの向きにも通る。
///          始点は、有向なら出次数が入次数より 1 大きい頂点、無向なら次数が奇数の頂点があればそれを、
///          なければ辺を持つ最小の頂点を選ぶ。後者のとき路は始点に戻る閉路になる。
///          辺がなければ頂点 0 だけからなる路を返す（頂点数 0 なら頂点の列も空）。
/// @tparam G 型で向きを宣言し、`num_edges()` を持つグラフ（`ListGraph<T>` / `CsrGraph<T>` とその無向版）。
///         辺 ID は 0 以上 `g.num_edges()` 未満であること
/// @return オイラー路。次数の条件を満たさないか、辺を持つ頂点が連結でなければ `std::nullopt`
/// @complexity $O(V+E)$
/// @code
/// #include <iostream>
/// #include "graph/eulerian_trail.hpp"
/// #include "graph/graph.hpp"
///
/// int main() {
///     // 一筆書き: 0-1-2-0 の三角形に辺 2-3 を足す
///     UndirectedListGraph<void> g(4);
///     g.add_edge(0, 1);
///     g.add_edge(1, 2);
///     g.add_edge(2, 0);
///     g.add_edge(2, 3);
///     auto t = eulerian_trail(g);
///     for (int v : t->vertices) std::cout << v << ' ';
///     std::cout << '\n';
///     for (int e : t->edges) std::cout << e << ' ';
///     std::cout << '\n';
/// }
/// @endcode
template <graph_type G>
requires(directed_graph_type<G> || undirected_graph_type<G>) && requires(const G &g) {
    { g.num_edges() } -> std::convertible_to<int>;
}
std::optional<EulerianTrail> eulerian_trail(const G &g) {
    constexpr bool directed = directed_graph_type<G>;
    int n = g.size(), m = g.num_edges();
    EulerianTrail res;
    if (m == 0) {
        if (n > 0) res.vertices.emplace_back(0);
        return res;
    }

    // 有向なら (出次数) - (入次数)、無向なら次数を数えて始点を決める
    std::vector<int> deg(n);
    for (int v = 0; v < n; ++v) {
        for (const auto &e : g[v]) {
            ++deg[v];
            if constexpr (directed) --deg[e.to()];
        }
    }
    int start = -1, odd = 0;
    for (int v = 0; v < n; ++v) {
        if constexpr (directed) {
            if (deg[v] == 0) continue;
            if (deg[v] < -1 || deg[v] > 1) return std::nullopt;
            ++odd;
            if (deg[v] == 1) start = v;
        } else {
            if (deg[v] % 2 == 0) continue;
            ++odd;
            if (start == -1) start = v;
        }
    }
    if (odd > 2) return std::nullopt;
    if (start == -1) {
        for (int v = 0; v < n && start == -1; ++v) {
            if (!g[v].empty()) start = v;
        }
    }

    // Hierholzer 法。行き詰まった頂点から順に路に加え、最後に反転する
    std::vector<int> ptr(n, 0);
    std::vector<bool> used(directed ? 0 : m);  // 無向辺は往復 2 本が同じ ID なので、使った ID を覚える
    std::vector<std::pair<int, int>> stk;      // (頂点, そこへ来た辺 ID)
    stk.reserve(m + 1);
    res.vertices.reserve(m + 1);
    res.edges.reserve(m);
    stk.emplace_back(start, -1);
    while (!stk.empty()) {
        auto [v, id] = stk.back();
        const auto &adj = g[v];
        int &i = ptr[v];
        if constexpr (!directed) {
            while (i < (int)adj.size() && used[adj[i].id()]) ++i;
        }
        if (i < (int)adj.size()) {
            const auto &e = adj[i++];
            if constexpr (!directed) used[e.id()] = true;
            stk.emplace_back(e.to(), e.id());
        } else {
            res.vertices.emplace_back(v);
            if (id != -1) res.edges.emplace_back(id);
            stk.pop_back();
        }
    }
    // 辺を持つ頂点が連結でなければ、通れなかった辺が残る
    if ((int)res.edges.size() != m) return std::nullopt;
    std::reverse(res.vertices.begin(), res.vertices.end());
    std::reverse(res.edges.begin(), res.edges.end());
    return res;
}
