#pragma once
#include <algorithm>
#include <cassert>
#include <deque>
#include <functional>
#include <limits>
#include <queue>
#include <utility>
#include <vector>
#include "graph/graph.hpp"

/// @file
/// @brief 単一始点最短路 (shortest_path)
/// @details グラフの重みに応じた単一始点最短路を提供する。非負重みには Dijkstra 法、負辺を含む場合は
///          Bellman-Ford 法または SPFA、重みなしグラフには BFS を使用する。重みが 0 か 1 だけなら
///          `shortest_path_01`（0-1 BFS）で $O(V+E)$ にできる。
/// @details `ListGraph<T>` と `CsrGraph<T>` の両方に対応する。
/// @note Dijkstra 版では全辺の重みが非負でなければならない。この条件は実行時には検査しない。
/// @note 距離の加算が型の範囲を超えないようにする。必要なら問題の上限より十分大きく、
///       加算してもオーバーフローしない `inf` を渡す。
/// @note `shortest_path_negative` は始点から到達可能な負閉路と、そこから到達できる頂点を `ninf` にする。
///       到達不能な負閉路は結果に影響しない。
/// @note `shortest_path_spfa` は実用上速い場合があるが、最悪計算量の保証は Bellman-Ford と同じ。
/// @note `binary_heap` や `fibonacci_heap` のように `update` を持つヒープをテンプレート引数に
///       渡すと decrease-key 方式を使用する。
/// @note 経路が要るときは `shortest_path_tree` を使う。距離に加えて最短路木を返し、
///       `path(t)` で始点から `t` への頂点列を復元できる。負辺があるときは
///       `shortest_path_negative_tree` / `shortest_path_spfa_tree` を使う。
/// @code
/// #include <iostream>
/// #include "graph/shortest_path.hpp"
///
/// int main() {
///     ListGraph<long long> graph(4);
///     graph.add_edge(0, 1, 2);
///     graph.add_edge(1, 2, 3);
///     graph.add_edge(0, 2, 10);
///
///     for (long long d : shortest_path(graph, 0)) std::cout << d << ' ';
///     std::cout << '\n';
///
///     auto tree = shortest_path_tree(graph, 0);
///     for (int v : tree.path(2)) std::cout << v << ' ';  // 0 1 2
///     std::cout << '\n';
///     std::cout << tree.path(3).empty() << '\n';  // 到達できないので空
/// }
/// @endcode

/// @brief shortest_path の既定ヒープ（std::priority_queue ベースの最小ヒープ）
/// @details 順序基準 `Key`（距離）・付随データ `Value`（頂点）を受け取り、`Key` 最小を
///          ルートにする。`binary_heap` / `fibonacci_heap` と同じ template-template 形式
///          （`Heap<Key, Value, Comp>`）で渡せるよう薄く包む。decrease-key は持たない。
/// @complexity 各更新は $O(\log n)$、`empty` と `top` は $O(1)$
template <class Key, class Value, class Comp = std::less<>>
struct dijkstra_priority_queue {
    /// @brief ヒープに格納する順序基準と付随データの組
    /// @complexity 型エイリアスで実行時計算量はない
    using node = std::pair<Key, Value>;
    /// @brief 要素を保持する優先度付きキュー
    /// @complexity `top` は $O(1)$、更新は $O(\log n)$
    std::priority_queue<node, std::vector<node>, std::greater<>> que;

    /// @brief 空か返す
    /// @complexity $O(1)$
    bool empty() const { return que.empty(); }

    /// @brief keyとvalueを追加する
    /// @complexity $O(\log n)$
    void push(Key key, Value value) { que.emplace(key, value); }

    /// @brief 最小keyの要素を返す
    /// @complexity $O(1)$
    std::pair<Key, Value> top() const { return que.top(); }

    /// @brief 最小keyの要素を削除する
    /// @complexity $O(\log n)$
    void pop() { que.pop(); }
};

/// @brief decrease-key（`update`）を持つヒープか
/// @details `binary_heap` / `fibonacci_heap` は満たし、`dijkstra_priority_queue` は満たさない。
/// @complexity コンパイル時制約で実行時計算量はない
template <class Heap, class Key, class Value>
concept decrease_key_heap = requires(Heap &h, Key key, Value value) {
    requires requires(decltype(h.push(key, value)) handle) { h.update(handle, key); };
};

/// @brief 単一始点最短路木（経路復元用）
/// @details `shortest_path_tree` などが返す。最短路を持つ各頂点について、最短路の直前の頂点と辺を持つ。
///          到達できない頂点と、負閉路から到達できて最短路が定まらない頂点は最短路を持たない。
/// @tparam T 距離の型
/// @complexity 構築は $O(V)$、`path` と `edge_path` は経路長 $k$ に対して $O(k)$
template <class T>
struct ShortestPathTree {
    /// @brief 始点
    /// @complexity $O(1)$ で参照できる
    int source;
    /// @brief 始点からの距離。到達できない頂点は `inf`、負閉路から到達できる頂点は `ninf`
    /// @complexity $O(1)$ で参照できる
    std::vector<T> dist;
    /// @brief 最短路で直前の頂点。始点と、最短路を持たない頂点は $-1$
    /// @complexity $O(1)$ で参照できる
    std::vector<int> parent;
    /// @brief 最短路で直前に通った辺の ID。始点と、最短路を持たない頂点は $-1$
    /// @complexity $O(1)$ で参照できる
    std::vector<int> parent_edge;

    /// @brief 始点から頂点 t への最短路があるか返す
    /// @details 到達できない頂点と、負閉路から到達できる頂点では `false`。
    /// @complexity $O(1)$
    bool has_path(int t) const {
        // 始点の距離が 0 でないのは、始点が負閉路上にあるときだけ
        return parent[t] != -1 || (t == source && dist[t] == T());
    }

    /// @brief 始点から頂点 t への最短路の頂点列（両端を含む）を返す
    /// @return 最短路がなければ空。`t` が始点なら始点だけの列
    /// @complexity 経路の頂点数を $k$ として $O(k)$
    std::vector<int> path(int t) const {
        if (!has_path(t)) return {};
        std::vector<int> res{t};
        while (t != source) res.emplace_back(t = parent[t]);
        std::reverse(res.begin(), res.end());
        return res;
    }

    /// @brief 始点から頂点 t への最短路で通る辺 ID の列を返す
    /// @return 最短路がないか `t` が始点なら空
    /// @complexity 経路の辺数を $k$ として $O(k)$
    std::vector<int> edge_path(int t) const {
        std::vector<int> res;
        if (!has_path(t)) return res;
        for (; t != source; t = parent[t]) res.emplace_back(parent_edge[t]);
        std::reverse(res.begin(), res.end());
        return res;
    }
};

namespace internal {

// ダイクストラ法。dists[to] を更新するたびに on_update(to, from, 辺 ID) を呼ぶ。
template <template <class...> class Heap, class G, class T, class F>
std::vector<T> dijkstra(const G &g, int s, T inf, F &&on_update) {
    int n = g.size();
    // key = 距離（順序基準）、value = 頂点（付随データ）。greater<> で距離最小をルートにする。
    using heap_type = Heap<T, int, std::greater<>>;
    std::vector<T> dists(n, inf);
    heap_type heap;
    dists[s] = T();

    if constexpr (decrease_key_heap<heap_type, T, int>) {
        // decrease-key 方式: 頂点ごとにハンドルを保持する。
        using node_ptr = decltype(heap.push(T(), 0));
        std::vector<node_ptr> handle(n, node_ptr{});
        handle[s] = heap.push(T(), s);
        while (!heap.empty()) {
            auto [d, v] = heap.top();
            heap.pop();
            handle[v] = node_ptr{};  // 確定済みの印（再度ヒープに入れない）
            for (const auto &e : g[v]) {
                int to = e.to();
                if (dists[to] <= d + e.weight()) continue;
                dists[to] = d + e.weight();
                on_update(to, v, e.id());
                if (handle[to]) heap.update(handle[to], dists[to]);
                else handle[to] = heap.push(dists[to], to);
            }
        }
    } else {
        // lazy-deletion 方式: 緩和のたびに push し、取り出し時に stale をスキップする。
        heap.push(T(), s);
        while (!heap.empty()) {
            auto [d, v] = heap.top();
            heap.pop();
            if (dists[v] < d) continue;
            for (const auto &e : g[v]) {
                int to = e.to();
                if (d + e.weight() < dists[to]) {
                    dists[to] = d + e.weight();
                    on_update(to, v, e.id());
                    heap.push(dists[to], to);
                }
            }
        }
    }
    return dists;
}

// 重みなしグラフの BFS。dists[to] を更新するたびに on_update(to, from, 辺 ID) を呼ぶ。
template <class G, class F>
std::vector<int> bfs(const G &g, int s, int inf, F &&on_update) {
    std::vector<int> dists(g.size(), inf);
    std::queue<int> que;
    dists[s] = 0;
    que.emplace(s);
    while (!que.empty()) {
        auto v = que.front();
        que.pop();
        for (const auto &e : g[v]) {
            if (dists[v] + 1 < dists[e.to()]) {
                dists[e.to()] = dists[v] + 1;
                on_update(e.to(), v, e.id());
                que.emplace(e.to());
            }
        }
    }
    return dists;
}

// 0-1 BFS。重み 0 の辺の先は deque の前、重み 1 の辺の先は後ろに積むと、deque の距離が前から
// 単調になり、最初に取り出したときに距離が確定する。dists[to] を更新するたびに on_update(to, from, 辺 ID) を呼ぶ。
template <class G, class T, class F>
std::vector<T> zero_one_bfs(const G &g, int s, T inf, F &&on_update) {
    int n = g.size();
    std::vector<T> dists(n, inf);
    std::vector<bool> done(n, false);
    std::deque<int> que;
    dists[s] = T();
    que.emplace_back(s);
    while (!que.empty()) {
        int v = que.front();
        que.pop_front();
        if (done[v]) continue;
        done[v] = true;
        for (const auto &e : g[v]) {
            T w = e.weight();
            assert(w == T(0) || w == T(1));
            int to = e.to();
            if (dists[v] + w < dists[to]) {
                dists[to] = dists[v] + w;
                on_update(to, v, e.id());
                if (w == T(0)) que.emplace_front(to);
                else que.emplace_back(to);
            }
        }
    }
    return dists;
}

// ベルマンフォード法。dists[to] を有限の値に更新するたびに on_update(to, from, 辺 ID) を呼ぶ。
template <class G, class T, class F>
std::vector<T> bellman_ford(const G &g, int s, T inf, T ninf, F &&on_update) {
    int n = g.size();
    std::vector<T> dists(n, inf);
    dists[s] = T();
    // 前半 n-1 回で最短距離を確定、後半 n-1 回で負閉路の影響を ninf として伝播する。
    bool updated = true;
    for (int count = 0; updated && count < 2 * n - 1; ++count) {
        updated = false;
        for (int i = 0; i < n; ++i) {
            if (dists[i] == inf) continue;
            for (const auto &e : g[i]) {
                if (dists[i] == ninf || dists[i] + e.weight() < dists[e.to()]) {
                    if (dists[e.to()] == ninf) continue;
                    updated = true;
                    // n 回目以降の更新は負閉路に由来するので ninf にする。
                    if (count >= n - 1) {
                        dists[e.to()] = ninf;
                    } else {
                        dists[e.to()] = dists[i] + e.weight();
                        on_update(e.to(), i, e.id());
                    }
                }
            }
        }
    }
    return dists;
}

// SPFA。負閉路を検出したら空を返す。dists[to] を更新するたびに on_update(to, from, 辺 ID) を呼ぶ。
template <class G, class T, class F>
std::vector<T> spfa(const G &g, int s, T inf, F &&on_update) {
    int n = g.size();
    std::vector<T> dists(n, inf);
    std::vector<bool> pending(n, false);
    std::vector<int> times(n, 0);
    std::queue<int> que;
    dists[s] = T();
    pending[s] = true;
    ++times[s];
    que.emplace(s);
    while (!que.empty()) {
        int p = que.front();
        que.pop();
        pending[p] = false;
        for (const auto &e : g[p]) {
            if (!(dists[p] + e.weight() < dists[e.to()])) continue;
            dists[e.to()] = dists[p] + e.weight();
            on_update(e.to(), p, e.id());
            if (!pending[e.to()]) {
                if (++times[e.to()] >= n) return std::vector<T>();
                pending[e.to()] = true;
                que.emplace(e.to());
            }
        }
    }
    return dists;
}

// 最短路木を作り、dists を求める関数 solve に、親を記録するコールバックを渡す
template <class T, class Solve>
ShortestPathTree<T> make_shortest_path_tree(int n, int s, Solve &&solve) {
    ShortestPathTree<T> res{s, {}, std::vector<int>(n, -1), std::vector<int>(n, -1)};
    res.dist = solve([&](int to, int from, int id) {
        res.parent[to] = from;
        res.parent_edge[to] = id;
    });
    return res;
}

}  // namespace internal

/// @brief 単一始点最短路（実重み付きグラフはダイクストラ法）
/// @tparam Heap 使用するヒープ。既定は `std::priority_queue` ベースの最小ヒープ。
///         `binary_heap` / `fibonacci_heap` を渡すと decrease-key 方式に切り替わる。
///         いずれも `Heap<Key, Value, Comp>`（Key=順序基準, Value=付随データ）形式で
///         `push(key, value)` / `top() -> pair<key, value>` / `pop` / `empty` を持つこと。
/// @tparam G 実重み付きグラフ型（`ListGraph<T>` / `CsrGraph<T>`、T は非 void）
/// @note 重みなしグラフ（`*_graph<void>`）は下の BFS 版が選ばれる。
/// @note `update` を持つヒープでは頂点ごとにハンドルを保持して decrease-key し、
///       ヒープ内要素を高々 V 個に保つ。持たないヒープでは緩和のたびに push して
///       取り出し時に stale をスキップする lazy-deletion 方式になる。
/// @complexity 二分ヒープでは $O((V+E)\log V)$
template <template <class...> class Heap = dijkstra_priority_queue, properly_weighted_graph_type G,
          class T = graph_weight_t<G>>
std::vector<T> shortest_path(const G &g, int s = 0, T inf = std::numeric_limits<T>::max()) {
    return internal::dijkstra<Heap>(g, s, inf, [](int, int, int) {});
}

/// @brief 単一始点最短路木（実重み付きグラフはダイクストラ法）
/// @details `shortest_path` と同じ距離に加えて、各頂点の最短路で直前の頂点と辺を記録する。
///          `Heap` と `G` の要件は `shortest_path` と同じ。
/// @return 始点 `s` からの最短路木。経路は `path(t)` / `edge_path(t)` で取り出す
/// @complexity 二分ヒープでは $O((V+E)\log V)$
template <template <class...> class Heap = dijkstra_priority_queue, properly_weighted_graph_type G,
          class T = graph_weight_t<G>>
ShortestPathTree<T> shortest_path_tree(const G &g, int s = 0, T inf = std::numeric_limits<T>::max()) {
    return internal::make_shortest_path_tree<T>(
        g.size(), s, [&](auto &&on_update) { return internal::dijkstra<Heap>(g, s, inf, on_update); });
}

/// @brief 単一始点最短路（負辺ありはベルマンフォード法）
/// @note 負閉路から到達できる頂点の距離は `ninf`（既定で `lowest()`）になる。
/// @tparam G 実重み付きグラフ型（`ListGraph<T>` / `CsrGraph<T>`、T は非 void）
/// @complexity $O(VE)$
template <properly_weighted_graph_type G, class T = graph_weight_t<G>>
std::vector<T> shortest_path_negative(const G &g, int s = 0, T inf = std::numeric_limits<T>::max(),
                                      T ninf = std::numeric_limits<T>::lowest()) {
    return internal::bellman_ford(g, s, inf, ninf, [](int, int, int) {});
}

/// @brief 単一始点最短路木（負辺ありはベルマンフォード法）
/// @details `shortest_path_negative` と同じ距離に加えて、各頂点の最短路で直前の頂点と辺を記録する。
///          負閉路から到達できる頂点（距離が `ninf`）は最短路を持たず、`has_path` が `false` になる。
/// @tparam G 実重み付きグラフ型（`ListGraph<T>` / `CsrGraph<T>`、T は非 void）
/// @return 始点 `s` からの最短路木。経路は `path(t)` / `edge_path(t)` で取り出す
/// @complexity $O(VE)$
template <properly_weighted_graph_type G, class T = graph_weight_t<G>>
ShortestPathTree<T> shortest_path_negative_tree(const G &g, int s = 0, T inf = std::numeric_limits<T>::max(),
                                                T ninf = std::numeric_limits<T>::lowest()) {
    auto res = internal::make_shortest_path_tree<T>(
        g.size(), s, [&](auto &&on_update) { return internal::bellman_ford(g, s, inf, ninf, on_update); });
    // 負閉路の影響を受けた頂点に残る親は最短路を表さないので消す
    for (int v = 0; v < g.size(); ++v) {
        if (res.dist[v] == ninf) res.parent[v] = res.parent_edge[v] = -1;
    }
    return res;
}

/// @brief 単一始点最短路（負辺ありは SPFA）
/// @note 負閉路を検出した場合は空の `vector` を返す。
/// @see https://hogloid.hatenablog.com/entry/20120409/1333973448
/// @see https://ei1333.github.io/luzhiled/snippets/graph/shortest-path-faster-algorithm.html
/// @tparam G 実重み付きグラフ型（`ListGraph<T>` / `CsrGraph<T>`、T は非 void）
/// @complexity 平均 $O(E)$、最悪 $O(VE)$
template <properly_weighted_graph_type G, class T = graph_weight_t<G>>
std::vector<T> shortest_path_spfa(const G &g, int s = 0, T inf = std::numeric_limits<T>::max()) {
    return internal::spfa(g, s, inf, [](int, int, int) {});
}

/// @brief 単一始点最短路木（負辺ありは SPFA）
/// @details `shortest_path_spfa` と同じ距離に加えて、各頂点の最短路で直前の頂点と辺を記録する。
/// @tparam G 実重み付きグラフ型（`ListGraph<T>` / `CsrGraph<T>`、T は非 void）
/// @return 始点 `s` からの最短路木。負閉路を検出した場合は `dist`・`parent`・`parent_edge` が空の木を返し、
///         そのときは `has_path`・`path`・`edge_path` を呼ばない
/// @complexity 平均 $O(E)$、最悪 $O(VE)$
template <properly_weighted_graph_type G, class T = graph_weight_t<G>>
ShortestPathTree<T> shortest_path_spfa_tree(const G &g, int s = 0, T inf = std::numeric_limits<T>::max()) {
    auto res = internal::make_shortest_path_tree<T>(
        g.size(), s, [&](auto &&on_update) { return internal::spfa(g, s, inf, on_update); });
    if (res.dist.empty()) res.parent.clear(), res.parent_edge.clear();
    return res;
}

/// @brief 単一始点最短路（重みが 0 か 1 だけのグラフは 0-1 BFS）
/// @tparam G 実重み付きグラフ型（`ListGraph<T>` / `CsrGraph<T>`、T は非 void）
/// @pre 全辺の重みが 0 か 1。`assert` で確かめる
/// @complexity $O(V+E)$
template <properly_weighted_graph_type G, class T = graph_weight_t<G>>
std::vector<T> shortest_path_01(const G &g, int s = 0, T inf = std::numeric_limits<T>::max()) {
    return internal::zero_one_bfs(g, s, inf, [](int, int, int) {});
}

/// @brief 単一始点最短路木（重みが 0 か 1 だけのグラフは 0-1 BFS）
/// @details `shortest_path_01` と同じ距離に加えて、各頂点の最短路で直前の頂点と辺を記録する。
/// @tparam G 実重み付きグラフ型（`ListGraph<T>` / `CsrGraph<T>`、T は非 void）
/// @pre 全辺の重みが 0 か 1。`assert` で確かめる
/// @return 始点 `s` からの最短路木。経路は `path(t)` / `edge_path(t)` で取り出す
/// @complexity $O(V+E)$
template <properly_weighted_graph_type G, class T = graph_weight_t<G>>
ShortestPathTree<T> shortest_path_01_tree(const G &g, int s = 0, T inf = std::numeric_limits<T>::max()) {
    return internal::make_shortest_path_tree<T>(
        g.size(), s, [&](auto &&on_update) { return internal::zero_one_bfs(g, s, inf, on_update); });
}

/// @brief 単一始点最短路（重みなしグラフは BFS で $O(V+E)$）
/// @tparam G 重みなしグラフ型（`ListGraph<void>` / `CsrGraph<void>` のいずれでも可）
/// @note 重みが $1$ 固定なので `priority_queue` 不要。`unweighted_graph_type` と
///       `properly_weighted_graph_type` は排他なので、重みなしグラフではこちらが選ばれる。
/// @complexity $O(V+E)$
template <unweighted_graph_type G>
std::vector<int> shortest_path(const G &g, int s = 0, int inf = std::numeric_limits<int>::max()) {
    return internal::bfs(g, s, inf, [](int, int, int) {});
}

/// @brief 単一始点最短路木（重みなしグラフは BFS で $O(V+E)$）
/// @details 重みなしグラフでの `shortest_path` と同じ距離に加えて、各頂点の最短路で直前の頂点と辺を記録する。
/// @tparam G 重みなしグラフ型（`ListGraph<void>` / `CsrGraph<void>` のいずれでも可）
/// @return 始点 `s` からの最短路木。経路は `path(t)` / `edge_path(t)` で取り出す
/// @complexity $O(V+E)$
template <unweighted_graph_type G>
ShortestPathTree<int> shortest_path_tree(const G &g, int s = 0, int inf = std::numeric_limits<int>::max()) {
    return internal::make_shortest_path_tree<int>(
        g.size(), s, [&](auto &&on_update) { return internal::bfs(g, s, inf, on_update); });
}
