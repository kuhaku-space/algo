#pragma once
#include <algorithm>
#include <vector>
#include "graph/graph.hpp"

/// @brief 二重頂点連結成分分解の結果
/// @details `vertices[k]` と `edges[k]` が $k$ 番目の成分の頂点集合と辺 ID の集合。
///          関節点は複数の成分に属し、それ以外の頂点はちょうど 1 つの成分に属する。
///          孤立点（自己ループしか持たない頂点を含む）は、辺を持たない 1 頂点の成分になる。
/// @complexity データ型で実行時計算量はない
struct BiconnectedComponents {
    /// @brief 各成分の頂点集合
    std::vector<std::vector<int>> vertices;
    /// @brief 各成分の辺 ID の集合。自己ループはどの成分にも含めない
    std::vector<std::vector<int>> edges;
};

/// @brief 二重頂点連結成分分解
/// @details 辺を、どの 1 頂点を取り除いても連結のままである極大な部分グラフ（ブロック）に分ける。
///          橋は両端点だけからなる成分になる。多重辺は同じ成分に入る。
///          `LowLink` と同じく、無向辺の往復が同じ辺 ID を持つことで親へ戻る辺を見分ける。
/// @tparam G 無向グラフ型（`UndirectedListGraph<T>` / `UndirectedCsrGraph<T>` など）
/// @return 成分ごとの頂点集合と辺 ID の集合。頂点数 0 なら成分も 0 個
/// @complexity $O(V+E)$
/// @code
/// #include <iostream>
/// #include "graph/biconnected_components.hpp"
/// #include "graph/graph.hpp"
///
/// int main() {
///     // 0-1-2-0 の三角形と、関節点 2 でつながる辺 2-3、孤立点 4
///     UndirectedListGraph<void> g(5);
///     g.add_edge(0, 1);
///     g.add_edge(1, 2);
///     g.add_edge(2, 0);
///     g.add_edge(2, 3);
///     auto bcc = biconnected_components(g);
///     for (int k = 0; k < (int)bcc.vertices.size(); ++k) {
///         std::cout << "vertices:";
///         for (int v : bcc.vertices[k]) std::cout << ' ' << v;
///         std::cout << " / edges:";
///         for (int e : bcc.edges[k]) std::cout << ' ' << e;
///         std::cout << '\n';
///     }
/// }
/// @endcode
template <undirected_graph_type G>
BiconnectedComponents biconnected_components(const G &g) {
    int n = g.size();
    BiconnectedComponents res;
    std::vector<int> ord(n, -1), low(n);
    // 成分が確定していない頂点と辺を訪問順に積む。子 c から親 p へ戻るときに
    // low[c] >= ord[p] なら、c より上の頂点と p が 1 つの成分になり、
    // 辺 p→c より上の辺がその成分の辺になる。
    std::vector<int> vertex_stack, edge_stack;
    vertex_stack.reserve(n);
    // 反復 DFS（再帰だと深いグラフでスタックオーバーフローしうる）
    struct frame {
        int v, parent_edge_id, idx;
        internal::adjacency_ref<G> adj;  // 1 回だけ評価した g[v]
    };
    std::vector<frame> stk;
    stk.reserve(n);
    int number = 0;
    for (int s = 0; s < n; ++s) {
        if (ord[s] != -1) continue;
        ord[s] = low[s] = number++;
        stk.push_back({s, -1, 0, {g, s}});
        bool isolated = true;
        while (!stk.empty()) {
            frame &f = stk.back();
            int v = f.v;
            if (f.idx < (int)f.adj.get().size()) {
                const auto &e = f.adj.get()[f.idx++];
                int to = e.to(), id = e.id();
                if (id == f.parent_edge_id) continue;  // 親へ来た辺そのものは無視
                if (ord[to] == -1) {
                    isolated = false;
                    ord[to] = low[to] = number++;
                    vertex_stack.emplace_back(to);
                    edge_stack.emplace_back(id);
                    stk.push_back({to, id, 0, {g, to}});
                } else if (ord[to] < ord[v]) {
                    // 祖先への後退辺。子孫側から見たときだけ積むので、各辺は 1 回だけ積まれる
                    low[v] = std::min(low[v], ord[to]);
                    edge_stack.emplace_back(id);
                }
            } else {
                int pe = f.parent_edge_id;
                stk.pop_back();
                if (stk.empty()) break;
                int p = stk.back().v;
                low[p] = std::min(low[p], low[v]);
                if (low[v] < ord[p]) continue;
                // p が関節点（または根）で、v 以下の部分木と p が 1 つの成分になる
                auto &vs = res.vertices.emplace_back();
                int u;
                do {
                    u = vertex_stack.back();
                    vertex_stack.pop_back();
                    vs.emplace_back(u);
                } while (u != v);
                vs.emplace_back(p);
                auto &es = res.edges.emplace_back();
                int id;
                do {
                    id = edge_stack.back();
                    edge_stack.pop_back();
                    es.emplace_back(id);
                } while (id != pe);
            }
        }
        if (isolated) {
            res.vertices.push_back({s});
            res.edges.emplace_back();
        }
    }
    return res;
}
