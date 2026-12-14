#pragma once
#include <algorithm>
#include <concepts>
#include <iterator>
#include <vector>
#include "graph/graph.hpp"

/// @brief 無向グラフの三角形（長さ 3 の閉路）をすべて列挙する
/// @details 各辺を次数の小さい頂点から大きい頂点へ向けると、どの頂点の出次数も $O(\sqrt{E})$ になる。
///          向けた辺で $u \to v \to w$ かつ $u \to w$ となる組を探す。
///          自己ループは無視し、多重辺は 1 本とみなすので、各三角形をちょうど 1 回ずつ列挙する。
/// @tparam G 無向グラフ型（`UndirectedListGraph<T>` / `UndirectedCsrGraph<T>` など）。有向グラフ型は受け付けない
/// @param f 三角形ごとに `f(a, b, c)` を呼ぶ。3 頂点の並びは決まっていない
/// @complexity $O(V+E\sqrt{E})$
/// @code
/// #include <iostream>
/// #include "graph/enumerate_triangles.hpp"
/// #include "graph/graph.hpp"
///
/// int main() {
///     // 4 頂点の完全グラフには三角形が 4 つある
///     UndirectedListGraph<void> g(4);
///     for (int i = 0; i < 4; ++i) {
///         for (int j = i + 1; j < 4; ++j) g.add_edge(i, j);
///     }
///     enumerate_triangles(g, [](int a, int b, int c) { std::cout << a << ' ' << b << ' ' << c << '\n'; });
/// }
/// @endcode
template <graph_type G, std::invocable<int, int, int> F>
requires(!directed_graph_type<G>)
void enumerate_triangles(const G &g, F &&f) {
    int n = g.size();
    std::vector<int> deg(n);
    for (int v = 0; v < n; ++v) deg[v] = std::ranges::distance(g[v]);
    // 次数、同じなら番号の小さい頂点から大きい頂点へ向ける
    auto before = [&](int u, int v) { return deg[u] < deg[v] || (deg[u] == deg[v] && u < v); };
    // 向けた辺を CSR に詰める。多重辺は印を付けて 1 本だけ残す
    std::vector<int> start(n + 1, 0), mark(n, -1);
    for (int v = 0; v < n; ++v) {
        for (const auto &e : g[v]) {
            int to = e.to();
            if (before(v, to) && mark[to] != v) mark[to] = v, ++start[v + 1];
        }
    }
    for (int v = 0; v < n; ++v) start[v + 1] += start[v];
    std::vector<int> adj(start[n]);
    std::ranges::fill(mark, -1);
    for (int v = 0, k = 0; v < n; ++v) {
        for (const auto &e : g[v]) {
            int to = e.to();
            if (before(v, to) && mark[to] != v) mark[to] = v, adj[k++] = to;
        }
    }

    std::ranges::fill(mark, -1);
    for (int u = 0; u < n; ++u) {
        for (int i = start[u]; i < start[u + 1]; ++i) mark[adj[i]] = u;
        for (int i = start[u]; i < start[u + 1]; ++i) {
            int v = adj[i];
            for (int j = start[v]; j < start[v + 1]; ++j) {
                if (mark[adj[j]] == u) f(u, v, adj[j]);
            }
        }
    }
}
