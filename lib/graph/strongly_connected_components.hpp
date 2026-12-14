#pragma once
#include <type_traits>
#include <utility>
#include <vector>
#include "graph/graph.hpp"
#include "internal/internal_csr.hpp"

namespace internal {

// 隣接 range の要素から行き先の頂点を取り出す（辺なら to()、Csr<int> なら値そのもの）
template <class E>
constexpr int scc_head(const E &e) {
    if constexpr (std::is_integral_v<E>) return e;
    else return e.to();
}

// g.size()、g[v].size()、g[v][i] だけを使う Kosaraju 法
template <class G>
std::vector<int> scc_impl(const G &g) {
    int n = g.size();
    std::vector<int> comp(n, -1), order;
    order.reserve(n);
    std::vector<bool> used(n);

    std::vector<std::pair<int, int>> redges;
    for (int v = 0; v < n; ++v) {
        for (auto &e : g[v]) redges.emplace_back(scc_head(e), v);
    }
    Csr<int> rg(n, redges);

    // 反復 DFS（再帰だと深いグラフでスタックオーバーフローしうる）
    // stk には頂点・隣接リストの走査位置と、1 回だけ評価した g[v] を積む。子を処理し終えた後に
    // order へ push することで、再帰版と同じ帰りがけ順を再現する。
    struct frame {
        int v, idx;
        adjacency_ref<G> adj;
    };
    std::vector<frame> stk;
    stk.reserve(n);
    for (int s = 0; s < n; ++s) {
        if (used[s]) continue;
        used[s] = true;
        stk.push_back({s, 0, {g, s}});
        while (!stk.empty()) {
            auto &[v, idx, adj] = stk.back();
            if (idx < (int)adj.get().size()) {
                int to = scc_head(adj.get()[idx++]);
                if (!used[to]) {
                    used[to] = true;
                    stk.push_back({to, 0, {g, to}});
                }
            } else {
                order.emplace_back(v);
                stk.pop_back();
            }
        }
    }

    // 帰りがけ順の逆順に、逆グラフ上の反復 DFS で成分番号を振る
    std::vector<int> rstk;
    rstk.reserve(n);
    int ptr = 0;
    for (auto it = order.rbegin(); it != order.rend(); ++it) {
        int i = *it;
        if (~comp[i]) continue;
        comp[i] = ptr;
        rstk.emplace_back(i);
        while (!rstk.empty()) {
            int v = rstk.back();
            rstk.pop_back();
            for (int u : rg[v]) {
                if (~comp[u]) continue;
                comp[u] = ptr;
                rstk.emplace_back(u);
            }
        }
        ++ptr;
    }
    return comp;
}

}  // namespace internal

/// @brief 強連結成分分解
/// @return 各頂点の成分番号（0 始まり）。番号はトポロジカル順で、辺 $u \to v$ があれば
///         `comp[u] <= comp[v]` になる。
/// @tparam G グラフ型（`ListGraph<T>` / `CsrGraph<T>` のいずれでも可）
/// @complexity $O(V+E)$
template <graph_type G>
std::vector<int> strongly_connected_components(const G &g) {
    return internal::scc_impl(g);
}

/// @brief 辺の重みも ID も持たない `internal::Csr<int>` の強連結成分分解（`TwoSat` などが使う）
/// @return `strongly_connected_components(const G &)` と同じくトポロジカル順の成分番号
/// @complexity $O(V+E)$
inline std::vector<int> strongly_connected_components(const internal::Csr<int> &g) { return internal::scc_impl(g); }
