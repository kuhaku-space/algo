#pragma once
#include <vector>
#include "data_structure/union_find.hpp"
#include "graph/graph.hpp"

/// @brief 連結成分分解
/// @details 辺の向きを無視して互いに行き来できる頂点を同じ成分にまとめる（有向グラフでは弱連結成分）。
///          成分には、成分内で最小の頂点番号の昇順に 0 から番号を振る。孤立点は 1 頂点の成分になる。
///          各成分を別々のグラフとして取り出すには、結果を `induced_subgraphs` に渡す。
/// @note 無向グラフ型でない `GridGraph` も有向グラフとして扱うので、`f(i, j, ni, nj)` が行き先のマスだけを
///       見ると、壁のマスから出る辺で壁と隣の領域が同じ成分になる。マスの領域に分けるときは、
///       `s[i][j] == s[ni][nj]` のように両方のマスを見るコールバックにする。
/// @tparam G グラフ型（`ListGraph<T, Directed>` / `CsrGraph<T, Directed>` / `GridGraph` など）
/// @return 各頂点の成分番号（0 始まり）。成分数は最大値 + 1。頂点数 0 なら空
/// @complexity 無向グラフ型なら $O(V+E)$、それ以外なら $O((V+E)\alpha(V))$
/// @code
/// #include <iostream>
/// #include "graph/connected_components.hpp"
/// #include "graph/graph.hpp"
///
/// int main() {
///     // 0-2 と 1-3-4 の 2 成分
///     UndirectedListGraph<void> g(5);
///     g.add_edge(0, 2);
///     g.add_edge(3, 1);
///     g.add_edge(4, 3);
///     for (int c : connected_components(g)) std::cout << c << ' ';
///     std::cout << '\n';
/// }
/// @endcode
template <graph_type G>
std::vector<int> connected_components(const G &g) {
    int n = g.size();
    std::vector<int> comp(n, -1);
    int k = 0;
    if constexpr (undirected_graph_type<G>) {
        // 往復の辺があるので、出る辺だけを辿る BFS で成分を塗れる
        std::vector<int> que(n);
        int head = 0, tail = 0;
        for (int s = 0; s < n; ++s) {
            if (comp[s] != -1) continue;
            comp[s] = k;
            que[tail++] = s;
            while (head < tail) {
                int v = que[head++];
                for (auto &e : g[v]) {
                    if (comp[e.to()] != -1) continue;
                    comp[e.to()] = k;
                    que[tail++] = e.to();
                }
            }
            ++k;
        }
    } else {
        // 逆向きの辺を辿れないので、辺の両端を併合する。逆辺の表を作る BFS より速く、
        // 追加の領域も O(V) で済む（GridGraph では表を作る分だけコールバックの呼び出しも増える）
        UnionFind uf(n);
        for (int v = 0; v < n; ++v) {
            for (auto &e : g[v]) uf.unite(v, e.to());
        }
        // 根ごとの成分番号を、根を見つけた順（成分内の最小頂点の昇順）に振る
        for (int v = 0; v < n; ++v) {
            int r = uf.root(v);
            if (comp[r] == -1) comp[r] = k++;
            comp[v] = comp[r];
        }
    }
    return comp;
}
