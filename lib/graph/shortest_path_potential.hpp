#pragma once
#include <cassert>
#include <limits>
#include <ranges>
#include <vector>
#include "graph/graph.hpp"
#include "graph/shortest_path.hpp"

/// @file
/// @brief ポテンシャル付き単一始点最短路 (shortest_path_potential)
/// @details 負辺を含むグラフでも、すべての辺 $u \to v$（重み $w$）で $w + p_u - p_v \geq 0$ となる
///          ポテンシャル $p$ があれば、重みを $w + p_u - p_v$ に置き換えてダイクストラ法で解ける。
///          全点対最短路の Johnson 法で、ベルマンフォード法で 1 回だけ求めたポテンシャルを使い回すのに使う。
/// @code
/// #include <iostream>
/// #include <vector>
/// #include "graph/shortest_path_potential.hpp"
///
/// int main() {
///     list_graph<long long> g(3);
///     g.add_edge(0, 1, 4);
///     g.add_edge(0, 2, 1);
///     g.add_edge(2, 1, -2);
///     // 全頂点へ重み 0 の辺を張った仮想の始点からの距離は、条件を満たすポテンシャルになる
///     std::vector<long long> p = {0, -2, 0};
///     for (long long d : shortest_path_potential(g, p, 0)) std::cout << d << ' ';  // 0 -1 1
///     std::cout << '\n';
/// }
/// @endcode

namespace internal {

// 辺の重みを w + p[u] - p[v] に置き換えて見せるグラフ
template <class G, class U, class T>
struct reduced_cost_graph {
    struct edge {
        int _to, _id;
        T _weight;
        constexpr int to() const { return _to; }
        constexpr int id() const { return _id; }
        constexpr T weight() const { return _weight; }
    };

    const G &g;
    const std::vector<U> &p;

    int size() const { return g.size(); }
    auto operator[](int v) const {
        return g[v] | std::views::transform(
                          [this, v](const auto &e) { return edge{e.to(), e.id(), T(e.weight() + p[v] - p[e.to()])}; });
    }
};

}  // namespace internal

/// @brief ポテンシャル付き単一始点最短路（Johnson 法で使うダイクストラ法）
/// @details 重みを $w + p_u - p_v$ に置き換えたグラフでダイクストラ法を回し、最後に $p_t - p_s$ を足して戻す。
/// @tparam Heap 使用するヒープ。`shortest_path` と同じ
/// @tparam G 実重み付きグラフ型（`list_graph<T>` / `csr_graph<T>` のいずれでも可）
/// @param potentials 長さ $V$ のポテンシャル $p$
/// @pre すべての辺 $u \to v$（重み $w$）で $w + p_u - p_v \geq 0$。実行時には検査しない
/// @return 始点 `s` からの距離。到達できない頂点は `inf`
/// @complexity 二分ヒープでは $O((V+E)\log V)$
template <template <class...> class Heap = dijkstra_priority_queue, properly_weighted_graph_type G, class U,
          class T = graph_weight_t<G>>
std::vector<T> shortest_path_potential(const G &g, const std::vector<U> &potentials, int s = 0,
                                       T inf = std::numeric_limits<T>::max()) {
    assert((int)potentials.size() == g.size());
    internal::reduced_cost_graph<G, U, T> reduced{g, potentials};
    auto dists = internal::dijkstra<Heap>(reduced, s, inf, [](int, int, int) {});
    for (int v = 0; v < g.size(); ++v) {
        if (dists[v] != inf) dists[v] += potentials[v] - potentials[s];
    }
    return dists;
}
