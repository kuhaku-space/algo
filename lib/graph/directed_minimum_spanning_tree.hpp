#pragma once
#include <cassert>
#include <optional>
#include <type_traits>
#include <utility>
#include <vector>
#include "graph/graph.hpp"

/// @brief 根付き有向全域木（arborescence）
/// @details 根から全頂点へ、木の辺だけを辿って到達できる。
/// @tparam T 辺の重みの型
/// @complexity データ型で実行時計算量はない
template <class T>
struct Arborescence {
    /// @brief 木の辺の重みの総和
    T cost;
    /// @brief `parent[v]` は頂点 `v` の親。根は $-1$
    std::vector<int> parent;
    /// @brief `parent_edge[v]` は親から頂点 `v` へ入る辺の ID。根は $-1$
    std::vector<int> parent_edge;
};

/// @brief 最小有向全域木（Chu–Liu/Edmonds 法）
/// @details 根 `root` から全頂点へ到達できる有向全域木のうち、辺の重みの総和が最小のものを求める。
///          各頂点に入る辺を併合可能ヒープで持ち、閉路を縮約しながら最小の入辺を選ぶ（Tarjan / Gabow らの方法）。
///          重みは負でもよい。自己ループと根に入る辺は使わない。多重辺はそのまま扱う。
/// @tparam G 実重み付きグラフ型。無向グラフ型（`UndirectedListGraph<T>` など）は受け付けない
/// @param root 根
/// @return 最小有向全域木。`root` から到達できない頂点があれば `std::nullopt`。
///         重みの総和は辺の重みの型で計算するので、あふれない型を選ぶ
/// @complexity $O(E\log E)$
/// @code
/// #include <iostream>
/// #include "graph/directed_minimum_spanning_tree.hpp"
/// #include "graph/graph.hpp"
///
/// int main() {
///     ListGraph<int> g(3);
///     g.add_edge(0, 1, 5);
///     g.add_edge(0, 2, 1);
///     g.add_edge(2, 1, 2);
///     g.add_edge(1, 2, 1);
///     auto t = directed_minimum_spanning_tree(g, 0);
///     std::cout << t->cost << '\n';                                  // 3
///     for (int v = 0; v < 3; ++v) std::cout << t->parent[v] << ' ';  // -1 2 0
///     std::cout << '\n';
/// }
/// @endcode
template <properly_weighted_graph_type G>
requires(!undirected_graph_type<G>)
std::optional<Arborescence<std::remove_cvref_t<graph_weight_t<G>>>> directed_minimum_spanning_tree(const G &g,
                                                                                                   int root) {
    using T = std::remove_cvref_t<graph_weight_t<G>>;
    int n = g.size();
    assert(0 <= root && root < n);

    // 使う辺を集める。辺 i はヒープの節点 i を兼ね、val[i] は縮約で差し引いた分を反映した重み。
    std::vector<int> from, to, ids;
    std::vector<T> val;
    for (int v = 0; v < n; ++v) {
        for (const auto &e : g[v]) {
            if (e.to() == v || e.to() == root) continue;
            from.emplace_back(v), to.emplace_back(e.to()), ids.emplace_back(e.id());
            val.emplace_back(e.weight());
        }
    }
    int m = from.size();

    // 遅延加算付きの左偏ヒープ。add[i] は i の子孫にまだ足していない値
    std::vector<T> add(m, T());
    std::vector<int> lch(m, -1), rch(m, -1), rank(m, 1);
    auto rank_of = [&](int a) { return a == -1 ? 0 : rank[a]; };
    auto apply = [&](int a, T x) { val[a] += x, add[a] += x; };
    auto push = [&](int a) {
        if (add[a] == T()) return;
        if (lch[a] != -1) apply(lch[a], add[a]);
        if (rch[a] != -1) apply(rch[a], add[a]);
        add[a] = T();
    };
    // 右の背骨の長さが $O(\log E)$ なので、再帰の深さも $O(\log E)$
    auto merge = [&](auto self, int a, int b) -> int {
        if (a == -1) return b;
        if (b == -1) return a;
        if (val[b] < val[a]) std::swap(a, b);
        push(a);
        rch[a] = self(self, rch[a], b);
        if (rank_of(lch[a]) < rank_of(rch[a])) std::swap(lch[a], rch[a]);
        rank[a] = rank_of(rch[a]) + 1;
        return a;
    };
    std::vector<int> heap(n, -1);
    for (int i = 0; i < m; ++i) heap[to[i]] = merge(merge, heap[to[i]], i);

    // 縮約を巻き戻せる union-find（併合は大きさ順、経路圧縮なし）
    std::vector<int> uf(n, -1);
    std::vector<std::pair<int, int>> history;
    auto find = [&](int x) {
        while (uf[x] >= 0) x = uf[x];
        return x;
    };
    auto unite = [&](int a, int b) {
        a = find(a), b = find(b);
        if (a == b) return false;
        if (uf[a] > uf[b]) std::swap(a, b);
        history.emplace_back(b, uf[b]);
        uf[a] += uf[b], uf[b] = a;
        return true;
    };
    auto rollback = [&](int t) {
        while ((int)history.size() > t) {
            auto [b, size_b] = history.back();
            history.pop_back();
            uf[uf[b]] -= size_b, uf[b] = size_b;
        }
    };

    struct contraction {
        int vertex, time, first, last;  // 縮約した頂点・縮約前の history の長さ・閉路の辺の範囲
    };
    std::vector<contraction> contractions;
    std::vector<int> cycle_edges;  // 縮約した閉路の辺。contractions の [first, last) が指す
    T cost = T();
    std::vector<int> seen(n, -1), path(n), chosen(n), in(n, -1);
    seen[root] = root;
    for (int s = 0; s < n; ++s) {
        // s から入辺を遡り、根か探索済みの頂点に着くまで最小の入辺を選ぶ
        int u = s, len = 0;
        while (seen[u] < 0) {
            if (heap[u] == -1) return std::nullopt;
            int e = heap[u];
            T w = val[e];
            cost += w;
            // 以後この頂点に入る辺は、選んだ辺との差の分だけ重みを持つ
            apply(e, -w);
            push(e);
            heap[u] = merge(merge, lch[e], rch[e]);
            chosen[len] = e, path[len++] = u, seen[u] = s;
            u = find(from[e]);
            if (seen[u] == s) {
                // 閉路を 1 頂点に縮約し、入辺のヒープを併合する
                int cyc = -1, last = len, time = history.size(), w2;
                do {
                    w2 = path[--len];
                    cyc = merge(merge, cyc, heap[w2]);
                } while (unite(u, w2));
                u = find(u);
                heap[u] = cyc, seen[u] = -1;
                contractions.push_back({u, time, (int)cycle_edges.size(), 0});
                cycle_edges.insert(cycle_edges.end(), chosen.begin() + len, chosen.begin() + last);
                contractions.back().last = cycle_edges.size();
            }
        }
        for (int i = 0; i < len; ++i) in[find(to[chosen[i]])] = chosen[i];
    }

    // 新しい縮約から順に展開する。閉路の辺をすべて採用したあと、外から入る辺で 1 本を置き換える
    for (auto it = contractions.rbegin(); it != contractions.rend(); ++it) {
        rollback(it->time);
        int in_edge = in[it->vertex];
        for (int i = it->first; i < it->last; ++i) in[find(to[cycle_edges[i]])] = cycle_edges[i];
        in[find(to[in_edge])] = in_edge;
    }

    Arborescence<T> res{cost, std::vector<int>(n, -1), std::vector<int>(n, -1)};
    for (int v = 0; v < n; ++v) {
        if (v == root) continue;
        res.parent[v] = from[in[v]];
        res.parent_edge[v] = ids[in[v]];
    }
    return res;
}
