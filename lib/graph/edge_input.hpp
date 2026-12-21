#pragma once
#include <iostream>
#include <type_traits>
#include <vector>
#include "graph/graph.hpp"

/// @brief 辺の列を読み込んで保持する入力中間型
/// @tparam T 辺の重みの型。`void` で重みなし（入力から重みを読まない）。
///
/// 標準入力から `(from, to[, weight])` を origin 補正して読み込み、
/// グラフ表現に依存しない生の辺データとして保持する。
/// `build(graph)` で `add_edge` を持つ任意のグラフ型に流し込める。
/// @complexity 辺数を $E$ として入力・構築は $O(E)$
template <class T>
struct EdgeInput {
    /// 重みの実体型: `void` は空タグ Unweighted に正規化する
    /// @complexity コンパイル時定数で実行時計算量はない
    static constexpr bool weighted = !std::is_void_v<T>;

    /// @brief 重みの実体型
    /// @complexity 型エイリアスで実行時計算量はない
    using weight_type = std::conditional_t<weighted, T, Unweighted>;

    /// @brief 入力した1本の辺
    /// @complexity データ型で実行時計算量はない
    struct RawEdge {
        /// @brief 辺の始点と終点
        /// @complexity $O(1)$ で参照可能
        int from, to;
        /// @brief 辺の重み
        /// @complexity $O(1)$ で参照可能
        [[no_unique_address]] weight_type weight;
    };

    /// @brief 空の辺列を構築する
    /// @complexity $O(1)$
    EdgeInput() = default;

    /// @brief 標準入力から m 本の辺を読み込む（頂点番号は origin から）
    /// @complexity $O(m)$
    explicit EdgeInput(int m, int origin = 1) { input(m, origin); }

    /// @brief 標準入力から m 本の辺を追加で読み込む
    /// @complexity $O(m)$
    void input(int m, int origin = 1) {
        edges.reserve(edges.size() + m);
        for (int i = 0; i < m; ++i) {
            int from, to;
            std::cin >> from >> to;
            if constexpr (weighted) {
                T weight;
                std::cin >> weight;
                edges.emplace_back(from - origin, to - origin, weight);
            } else {
                edges.emplace_back(from - origin, to - origin, weight_type());
            }
        }
    }

    /// @brief 1 本の辺を追加する
    /// @complexity 償却 $O(1)$
    void emplace(int from, int to, weight_type weight = weight_type()) { edges.emplace_back(from, to, weight); }

    /// @brief 保持する辺数を返す
    /// @complexity $O(1)$
    int size() const { return (int)edges.size(); }

    /// @brief i番目の辺を返す
    /// @complexity $O(1)$
    const RawEdge &operator[](int i) const { return edges[i]; }

    /// @brief 先頭iteratorを返す
    /// @complexity $O(1)$
    auto begin() const { return edges.begin(); }

    /// @brief 終端iteratorを返す
    /// @complexity $O(1)$
    auto end() const { return edges.end(); }

    /// @brief graph に辺を流し込む（`add_edge` を呼ぶ）
    /// @note 有向か無向かは graph の型で決まる。重みは graph の重み型へ変換して渡す。
    ///       graph が重みなし（`unweighted_graph_type`）なら重みを捨て、
    ///       入力が重みなしなら重みを渡さない（`ListGraph` / `CsrGraph` では重み 1 になる）。
    /// @complexity $O(E)$
    template <class G>
    void build(G &g) const {
        for (const auto &e : edges) {
            if constexpr (weighted && !unweighted_graph_type<G>) g.add_edge(e.from, e.to, e.weight);
            else g.add_edge(e.from, e.to);
        }
    }

    /// @brief n 頂点の有向グラフを構築して返す（重みの型は T のまま）
    /// @tparam GraphT 構築するグラフ型テンプレート（`CsrGraph`（既定）/ `ListGraph`）
    /// @complexity $O(V+E)$
    template <template <class, bool> class GraphT = CsrGraph>
    GraphT<T, true> to_directed(int n) const {
        return to_graph<GraphT<T, true>>(n);
    }

    /// @brief n 頂点の有向グラフを、重みの型を U にして構築して返す
    /// @tparam U 構築するグラフの重みの型。`void` で重みなし。重みの扱いは `build()` に従う。
    /// @tparam GraphT 構築するグラフ型テンプレート（`CsrGraph`（既定）/ `ListGraph`）
    ///
    /// `CsrGraph` の場合は辺数を予約してから `build()` まで行う。
    /// @complexity $O(V+E)$
    template <class U, template <class, bool> class GraphT = CsrGraph>
    GraphT<U, true> to_directed(int n) const {
        return to_graph<GraphT<U, true>>(n);
    }

    /// @brief n 頂点の無向グラフを構築して返す（重みの型は T のまま）
    /// @tparam GraphT 構築するグラフ型テンプレート（`CsrGraph`（既定）/ `ListGraph`）
    /// @complexity $O(V+E)$
    template <template <class, bool> class GraphT = CsrGraph>
    GraphT<T, false> to_undirected(int n) const {
        return to_graph<GraphT<T, false>>(n);
    }

    /// @brief n 頂点の無向グラフを、重みの型を U にして構築して返す
    /// @tparam U 構築するグラフの重みの型。`void` で重みなし。重みの扱いは `build()` に従う。
    /// @tparam GraphT 構築するグラフ型テンプレート（`CsrGraph`（既定）/ `ListGraph`）
    ///
    /// `CsrGraph` の場合は辺数を予約してから `build()` まで行う。
    /// @complexity $O(V+E)$
    template <class U, template <class, bool> class GraphT = CsrGraph>
    GraphT<U, false> to_undirected(int n) const {
        return to_graph<GraphT<U, false>>(n);
    }

  private:
    std::vector<RawEdge> edges;

    template <class G>
    G to_graph(int n) const {
        G g(n);
        constexpr bool csr = requires { g.reserve_edges(0, 0); };
        if constexpr (csr) g.reserve_edges(size(), G::directed ? size() : 2 * size());
        build(g);
        if constexpr (csr) g.build();
        return g;
    }
};
