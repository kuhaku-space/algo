#pragma once
#include <array>
#include <cassert>
#include <concepts>
#include <cstddef>
#include <functional>
#include <optional>
#include <type_traits>
#include <utility>
#include "graph/graph.hpp"

/// @file
/// @brief 2 次元グリッドの暗黙グラフ (grid_graph)
/// @details $H \times W$ のグリッドを、マス $(i, j)$ を頂点 $iW + j$ とするグラフとして扱う。
///          辺は持たず、`g[v]` を呼ぶたびに移動方向ごとにコールバックを評価して隣接辺を作る。
///          `graph_type` / `weighted_graph_type` を満たすので、`shortest_path`
///          （重みなしなら BFS、重み付きなら Dijkstra 法）や `bipartite_coloring` など、
///          `size()` と `operator[]` だけで走査するアルゴリズムにそのまま渡せる。
/// @details コールバック `f(i, j, ni, nj)` はマス $(i, j)$ から範囲内のマス $(ni, nj)$ への移動を表し、
///          `bool` を返すと重みなしグラフ（`true` なら辺あり）、`std::optional<T>` を返すと
///          重み $T$ のグラフ（`std::nullopt` なら辺なし）になる。範囲外への移動は呼ばれない。
/// @note 辺を保持しないので、全辺を列挙する `all_edges()` や `edge_count()` は持たない。
///       それらを使うアルゴリズム（`dominator_tree` など）には `to_list_graph()` で詰め替えて渡す。
/// @note 辺 ID は有向辺ごとに `v * K + k`（`k` は方向の添字）で、無向辺の往復は別 ID になる。
///       有向・無向のどちらの型でもない（`directed_graph_type` / `undirected_graph_type` を満たさない）ので、
///       無向グラフ型を要求する `LowLink` には渡せず、`cycle_detection` は有向グラフとして扱う。
/// @code
/// #include <iostream>
/// #include <optional>
/// #include <string>
/// #include <vector>
/// #include "graph/grid_graph.hpp"
/// #include "graph/shortest_path.hpp"
///
/// int main() {
///     std::vector<std::string> s = {"..#", ".#.", "..."};
///     // 重みなし: 壁 '#' 以外へ 4 方向に動ける。shortest_path は BFS になる。
///     GridGraph maze(3, 3, [&](int, int, int ni, int nj) { return s[ni][nj] != '#'; });
///     std::cout << shortest_path(maze, maze.index(0, 0))[maze.index(1, 2)] << '\n';  // 5
///
///     // 重み付き: 入るマスの数字をコストにする。shortest_path は Dijkstra 法になる。
///     std::vector<std::string> a = {"091", "191", "111"};
///     GridGraph g(3, 3, [&](int, int, int ni, int nj) { return std::optional<long long>(a[ni][nj] - '0'); });
///     std::cout << shortest_path(g, g.index(0, 0))[g.index(0, 2)] << '\n';  // 6
/// }
/// @endcode

/// @brief 上・右・下・左の 4 方向（行の増分, 列の増分）
/// @complexity 定数で実行時計算量はない
inline constexpr std::array<std::pair<int, int>, 4> grid_directions4 = {{{-1, 0}, {0, 1}, {1, 0}, {0, -1}}};

/// @brief 上から時計回りの 8 方向（行の増分, 列の増分）
/// @complexity 定数で実行時計算量はない
inline constexpr std::array<std::pair<int, int>, 8> grid_directions8 = {
    {{-1, 0}, {-1, 1}, {0, 1}, {1, 1}, {1, 0}, {1, -1}, {0, -1}, {-1, -1}}};

namespace internal {

template <class R>
struct grid_weight {};

template <>
struct grid_weight<bool> {
    using type = Unweighted;
};

template <class T>
struct grid_weight<std::optional<T>> {
    using type = T;
};

}  // namespace internal

/// @brief グリッドの移動コールバックの要件
/// @details `f(i, j, ni, nj)` を const で呼べて、`bool` か `std::optional<T>` を返すこと。
/// @tparam F 判定対象のコールバック型
/// @complexity コンパイル時制約で実行時計算量はない
template <class F>
concept grid_edge_function = std::invocable<const F &, int, int, int, int> && requires {
    typename internal::grid_weight<std::invoke_result_t<const F &, int, int, int, int>>::type;
};

/// @brief 2 次元グリッドを辺を持たずにグラフとして扱う
/// @tparam F 移動コールバック `f(i, j, ni, nj)` の型。`bool` か `std::optional<T>` を返す。
/// @tparam K 移動方向の数
/// @complexity 構築は $O(K)$、`g[v]` は $O(K)$ 回のコールバック呼び出し、そのほかは $O(1)$
template <grid_edge_function F, std::size_t K = 4>
struct GridGraph {
    /// @brief 辺の重みの型（`f` が `bool` を返すときは `Unweighted`）
    /// @complexity 型エイリアスで実行時計算量はない
    using weight_type = typename internal::grid_weight<std::invoke_result_t<const F &, int, int, int, int>>::type;

    /// @brief 隣接辺の型
    /// @complexity すべての演算が $O(1)$
    struct edge_type {
        /// @brief 未初期化の辺を構築する
        /// @complexity $O(1)$
        edge_type() = default;

        /// @brief 始点・終点・重み・ID を指定して構築する
        /// @complexity $O(1)$
        constexpr edge_type(int from, int to, weight_type weight, int id)
            : _from(from), _to(to), _id(id), _weight(weight) {}

        /// @brief 重みで小なり比較する
        /// @complexity $O(1)$
        constexpr bool operator<(const edge_type &rhs) const { return weight() < rhs.weight(); }

        /// @brief 重みで大なり比較する
        /// @complexity $O(1)$
        constexpr bool operator>(const edge_type &rhs) const { return rhs < *this; }

        /// @brief 始点の頂点番号を返す
        /// @complexity $O(1)$
        constexpr int from() const { return _from; }

        /// @brief 終点の頂点番号を返す
        /// @complexity $O(1)$
        constexpr int to() const { return _to; }

        /// @brief 辺 ID（`from * K + 方向の添字`）を返す
        /// @complexity $O(1)$
        constexpr int id() const { return _id; }

        /// @brief 重みを返す
        /// @complexity $O(1)$
        constexpr weight_type weight() const { return _weight; }

      private:
        int _from, _to, _id;
        [[no_unique_address]] weight_type _weight;
    };

    /// @brief 1 頂点の隣接辺を値で持つ固定長の列
    /// @details `g[v]` が返す一時オブジェクト。範囲 for で走査できる。
    /// @complexity すべての操作が $O(1)$
    struct adjacency {
        /// @brief 先頭を指すポインタを返す
        /// @complexity $O(1)$
        const edge_type *begin() const { return edges.data(); }

        /// @brief 終端を指すポインタを返す
        /// @complexity $O(1)$
        const edge_type *end() const { return edges.data() + _size; }

        /// @brief 辺数を返す
        /// @complexity $O(1)$
        int size() const { return _size; }

        /// @brief 辺が空か返す
        /// @complexity $O(1)$
        bool empty() const { return _size == 0; }

        /// @brief i 番目の辺を返す
        /// @complexity $O(1)$
        const edge_type &operator[](int i) const {
            assert(0 <= i && i < _size);
            return edges[i];
        }

      private:
        friend GridGraph;
        std::array<edge_type, K> edges;
        int _size = 0;
    };

    /// @brief 上下左右の 4 方向に動く $h \times w$ のグリッドを構築する
    /// @complexity $O(1)$
    GridGraph(int h, int w, F f)
    requires(K == 4)
        : GridGraph(h, w, grid_directions4, std::move(f)) {}

    /// @brief 移動方向の列 `dirs`（行の増分, 列の増分）を指定して $h \times w$ のグリッドを構築する
    /// @complexity $O(K)$
    GridGraph(int h, int w, const std::array<std::pair<int, int>, K> &dirs, F f)
        : _height(h), _width(w), dirs(dirs), f(std::move(f)) {
        assert(0 <= h && 0 <= w);
    }

    /// @brief 頂点数 $HW$ を返す
    /// @complexity $O(1)$
    int size() const { return _height * _width; }

    /// @brief 行数を返す
    /// @complexity $O(1)$
    int height() const { return _height; }

    /// @brief 列数を返す
    /// @complexity $O(1)$
    int width() const { return _width; }

    /// @brief マス $(i, j)$ がグリッド内か返す
    /// @complexity $O(1)$
    bool contains(int i, int j) const { return 0 <= i && i < _height && 0 <= j && j < _width; }

    /// @brief マス $(i, j)$ の頂点番号 $iW + j$ を返す
    /// @complexity $O(1)$
    int index(int i, int j) const {
        assert(contains(i, j));
        return i * _width + j;
    }

    /// @brief 頂点 v のマス $(i, j)$ を返す
    /// @complexity $O(1)$
    std::pair<int, int> position(int v) const {
        assert(0 <= v && v < size());
        return {v / _width, v % _width};
    }

    /// @brief 頂点 v から出る辺を、方向の順にコールバックを評価して作る
    /// @complexity $O(K)$ 回のコールバック呼び出し
    adjacency operator[](int v) const {
        auto [i, j] = position(v);
        adjacency adj;
        for (int k = 0; k < (int)K; ++k) {
            int ni = i + dirs[k].first, nj = j + dirs[k].second;
            if (!contains(ni, nj)) continue;
            int to = ni * _width + nj, id = v * (int)K + k;
            auto r = std::invoke(f, i, j, ni, nj);
            if constexpr (std::is_same_v<weight_type, Unweighted>) {
                if (r) adj.edges[adj._size++] = edge_type(v, to, Unweighted(), id);
            } else {
                if (r) adj.edges[adj._size++] = edge_type(v, to, *r, id);
            }
        }
        return adj;
    }

    /// @brief 全辺を有向辺として持つ `ListGraph` に詰め替える
    /// @details 重みなしなら `ListGraph<void>`、重み付きなら `ListGraph<weight_type>` を返す。
    ///          全辺を使うアルゴリズム（`dominator_tree` など）に渡すときに使う。
    /// @note 辺 ID は詰め替え後のグラフで追加順に振り直され、無向辺の往復も別 ID になる。
    /// @complexity $O(HWK)$ 回のコールバック呼び出し
    auto to_list_graph() const {
        using result_type = ListGraph<std::conditional_t<std::is_same_v<weight_type, Unweighted>, void, weight_type>>;
        result_type g(size());
        for (int v = 0; v < size(); ++v) {
            for (auto &e : (*this)[v]) g.add_edge(e.from(), e.to(), e.weight());
        }
        return g;
    }

  private:
    int _height, _width;
    std::array<std::pair<int, int>, K> dirs;
    F f;
};
