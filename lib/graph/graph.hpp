#pragma once
#include <algorithm>
#include <cassert>
#include <concepts>
#include <iostream>
#include <iterator>
#include <ranges>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

/// @file
/// @brief グラフ表現 (ListGraph / CsrGraph)
/// @details 重み付き・重みなしグラフを、更新しやすい隣接リストまたは連続領域の CSR として表現する。
///          共通の concept により各グラフアルゴリズムへ渡せる。

/// @brief 重みなし辺を表す空タグ型
/// @details 数値には変換できないので、重みを数値として足し合わせる処理には渡らない。
///          重みなしグラフを受け取るアルゴリズムは、辺の長さを 1 として自前で数える（`shortest_path` の BFS など）。
///          比較演算子は、辺を重みで整列する処理（`minimum_spanning_tree` など）が全辺を等しく扱うためにある。
/// @complexity すべての演算が $O(1)$
struct Unweighted {
    /// @brief 重みなしのタグを構築する
    /// @complexity $O(1)$
    constexpr Unweighted() = default;

    /// @brief 2つの重みなし辺を小なり比較する
    /// @complexity $O(1)$
    friend constexpr bool operator<(Unweighted, Unweighted) { return false; }

    /// @brief 2つの重みなし辺を大なり比較する
    /// @complexity $O(1)$
    friend constexpr bool operator>(Unweighted, Unweighted) { return false; }
};

namespace internal {

/// @brief `ListGraph<T>` / `CsrGraph<T>` の共通部分（CRTP）
/// @details 辺型・辺 ID の採番・標準入力からの辺の読み込みを持つ。
///          派生型は、有向辺を 1 本格納する `store_edge(e, first)`（`first` はその辺 ID の最初の 1 本か）、
///          辺 ID から最初に格納した辺を返す `stored_edge(id)`、格納した全有向辺に関数を適用する
///          `for_each_stored_edge(f)` を持つ。
///          入力の前後に呼ばれる `begin_input(num_edges, edge_count)` / `end_input()` は
///          既定で何もせず、必要な派生型だけが上書きする。
/// @tparam Derived 派生型
/// @tparam T 辺の重みの型。`void` を指定すると重みなしグラフ（辺の重みは `Unweighted`）になる。
/// @tparam Directed `true` なら有向グラフ、`false` なら無向グラフ
template <class Derived, class T, bool Directed>
struct GraphBase {
  private:
    /// 重みの実体型: `void` は `Unweighted` に正規化する
    using weight_type = std::conditional_t<std::is_void_v<T>, Unweighted, T>;

    // add_edge の重みの既定値。Unweighted は整数から作れないので分ける
    static constexpr weight_type unit_weight() {
        if constexpr (std::is_void_v<T>) return Unweighted();
        else return T(1);
    }

    struct Edge {
        constexpr Edge() : _from(), _to(), _id(-1), _weight() {}
        constexpr Edge(int from, int to, weight_type weight, int id = -1)
            : _from(from), _to(to), _id(id), _weight(weight) {}
        constexpr bool operator<(const Edge &rhs) const { return weight() < rhs.weight(); }
        constexpr bool operator>(const Edge &rhs) const { return rhs < *this; }

        constexpr int from() const { return _from; }
        constexpr int to() const { return _to; }
        constexpr int id() const { return _id; }
        constexpr weight_type weight() const { return _weight; }

      private:
        int _from, _to, _id;
        [[no_unique_address]] weight_type _weight;
    };

  public:
    /// @brief このグラフが返す辺型
    /// @complexity 型エイリアスで実行時計算量はない
    using edge_type = Edge;

    /// @brief 有向グラフなら `true`、無向グラフなら `false`
    /// @details 閉路検出などのアルゴリズムは、これを見て有向・無向の処理を選ぶ。
    /// @complexity コンパイル時定数で実行時計算量はない
    static constexpr bool directed = Directed;

    /// @brief 頂点数を返す
    /// @complexity $O(1)$
    constexpr int size() const { return _size; }

    /// @brief 格納された有向辺数（無向辺は 2 本としてカウントされる）
    /// @complexity $O(1)$
    constexpr int edge_count() const { return _edge_count; }

    /// @brief 辺 ID の個数（`add_edge` の呼び出し回数）
    /// @complexity $O(1)$
    constexpr int num_edges() const { return _num_edges; }

    /// @brief ID から辺を取得する（無向辺は from→to 側を返す）
    /// @complexity $O(1)$
    const edge_type &get_edge(int id) const {
        assert(0 <= id && id < _num_edges);
        return derived().stored_edge(id);
    }

    /// @brief 各頂点の出次数の配列を返す
    /// @details 無向辺は両端点の出次数に 1 ずつ数えるので、無向グラフでは次数の配列になる。
    ///          自己ループの無向辺はその頂点に 2 と数える。`CsrGraph<T>` でも `build()` 前に呼べる。
    /// @return 長さ $V$ の配列。$i$ 番目が頂点 $i$ の出次数
    /// @complexity $O(V+E)$
    std::vector<int> out_degrees() const {
        std::vector<int> res(_size);
        derived().for_each_stored_edge([&](const edge_type &e) { ++res[e.from()]; });
        return res;
    }

    /// @brief 各頂点の入次数の配列を返す
    /// @details 無向辺は両端点の入次数に 1 ずつ数えるので、無向グラフでは `out_degrees()` と一致する。
    ///          `CsrGraph<T>` でも `build()` 前に呼べる。
    /// @return 長さ $V$ の配列。$i$ 番目が頂点 $i$ の入次数
    /// @complexity $O(V+E)$
    std::vector<int> in_degrees() const {
        std::vector<int> res(_size);
        derived().for_each_stored_edge([&](const edge_type &e) { ++res[e.to()]; });
        return res;
    }

    /// @brief 辺を追加する。重みは e のものを使い、ID は新たに振り直す。
    /// @complexity 償却 $O(1)$
    void add_edge(const edge_type &e) { add_edge(e.from(), e.to(), e.weight()); }

    /// @brief 辺を追加する。有向グラフなら from→to の 1 本、無向グラフなら往復 2 本を格納する。
    /// @note 無向辺の往復 2 本には同じ ID を振る。「`add_edge` 1 回 = 論理辺 1 個 = ID 1 個」で、
    ///       ID は入力辺番号に一致する。この方式により無向グラフの辺 ID アルゴリズムが正しく成立する:
    ///       - 橋・閉路検出の出力を入力辺番号でそのまま返せる
    ///       - 多重辺は別 ID になるため長さ 2 の閉路として検出される
    ///       - 単一辺の往復は同 ID なので「来た辺そのもの」として親辺除外できる
    /// @complexity 償却 $O(1)$
    void add_edge(int from, int to, weight_type weight = unit_weight()) {
        assert(0 <= from && from < _size);
        assert(0 <= to && to < _size);
        int id = _num_edges++;
        derived().store_edge(edge_type(from, to, weight, id), true);
        if constexpr (Directed) {
            ++_edge_count;
        } else {
            derived().store_edge(edge_type(to, from, weight, id), false);
            _edge_count += 2;
        }
    }

    /// @brief 標準入力から m 本の辺を追加する（有向か無向かはグラフの型に従う）
    /// @details `CsrGraph<T>` では読み込み後に `build()` まで行う。
    /// @complexity $O(m)$（`CsrGraph<T>` は構築を含めて $O(V+m)$）
    void input_edge(int m, int origin = 1) {
        derived().begin_input(m, Directed ? m : 2 * m);
        for (int i = 0; i < m; ++i) {
            int from, to;
            std::cin >> from >> to;
            if constexpr (std::is_void_v<T>) {
                add_edge(from - origin, to - origin);
            } else {
                T weight;
                std::cin >> weight;
                add_edge(from - origin, to - origin, weight);
            }
        }
        derived().end_input();
    }

  protected:
    int _size, _edge_count, _num_edges;

    GraphBase() : _size(), _edge_count(), _num_edges() {}
    explicit GraphBase(int v) : _size(v), _edge_count(), _num_edges() {}

    void begin_input(int, int) {}
    void end_input() {}

  private:
    Derived &derived() { return static_cast<Derived &>(*this); }
    const Derived &derived() const { return static_cast<const Derived &>(*this); }
};

}  // namespace internal

/// @brief 隣接リスト形式の重み付きグラフ
/// @tparam T 辺の重みの型。`void` を指定すると重みなしグラフ（辺の重みは `Unweighted`）になる。
/// @tparam Directed `true`（既定）なら有向グラフ、`false` なら無向グラフ。無向グラフは
///         `UndirectedListGraph<T>` とも書ける。
///
/// 各頂点の隣接辺を可変長 vector で保持する。動的な辺追加に強く、
/// 連続領域に詰める `CsrGraph<T>` と参照系 API は共通。
/// @complexity 構築は $O(V)$、辺追加は償却 $O(1)$、参照は $O(1)$
template <class T, bool Directed = true>
struct ListGraph : internal::GraphBase<ListGraph<T, Directed>, T, Directed> {
  private:
    using Base = internal::GraphBase<ListGraph<T, Directed>, T, Directed>;
    using Base::_size;
    friend Base;

  public:
    using typename Base::edge_type;

    /// @brief 頂点を持たないグラフを構築する
    /// @complexity $O(1)$
    ListGraph() : Base(), edges(), pos() {}

    /// @brief v頂点のグラフを構築する
    /// @complexity $O(V)$
    explicit ListGraph(int v) : Base(v), edges(v), pos() {}

    /// @brief 頂点iの隣接辺列を取得する
    /// @complexity $O(1)$
    const auto &operator[](int i) const {
        assert(0 <= i && i < _size);
        return edges[i];
    }

    /// @brief 頂点ごとの隣接辺列の先頭iteratorを返す
    /// @complexity $O(1)$
    auto begin() const { return edges.begin(); }

    /// @brief 頂点ごとの隣接辺列の終端iteratorを返す
    /// @complexity $O(1)$
    auto end() const { return edges.end(); }

    /// @brief 全辺を平坦に走査する view
    /// @complexity viewの構築は $O(1)$、走査は $O(E)$
    auto all_edges() const { return edges | std::views::join; }

    /// @brief 各頂点の隣接リストにまとめて容量を予約する
    /// @complexity 再確保が起きる場合は現在の次数を $d$ として $O(d)$
    void reserve(int from, int degree) {
        assert(0 <= from && from < _size);
        edges[from].reserve(degree);
    }

  private:
    std::vector<std::vector<edge_type>> edges;
    // 辺 ID ごとに、その ID で最初に格納した辺の位置（始点と隣接リスト上の添字）。
    // 隣接リストは末尾への追加しかしないので位置は変わらず、get_edge はここから引く
    std::vector<std::pair<int, int>> pos;

    void store_edge(const edge_type &e, bool first) {
        if (first) pos.emplace_back(e.from(), (int)edges[e.from()].size());
        edges[e.from()].emplace_back(e);
    }
    const edge_type &stored_edge(int id) const { return edges[pos[id].first][pos[id].second]; }
    template <class F>
    void for_each_stored_edge(F f) const {
        for (const auto &adj : edges) {
            for (const auto &e : adj) f(e);
        }
    }
};

/// @brief CSR（Compressed Sparse Row）形式の重み付きグラフ
/// @tparam T 辺の重みの型。`void` を指定すると重みなしグラフ（辺の重みは `Unweighted`）になる。
/// @tparam Directed `true`（既定）なら有向グラフ、`false` なら無向グラフ。無向グラフは
///         `UndirectedCsrGraph<T>` とも書ける。
///
/// `ListGraph<T>` と同等の参照系 API（`operator[]` での隣接走査、`get_edge`、
/// `edge_count`、`num_edges`、`all_edges`）を提供するが、隣接リストを
/// 1 本の連続領域（CSR）に詰めるためキャッシュ効率と省メモリ性に優れる。
///
/// 辺は `add_edge` で蓄積したあと `build()` で確定させる。
/// `build()` 後は構造が固定され、再度辺を追加するには `build()` をやり直す。
/// `internal::Csr` とは異なり重み・辺 ID を保持する公開グラフ型である。
/// @complexity 構築と辺追加は償却 $O(1)$、`build` は $O(V+E)$、参照は $O(1)$
template <class T, bool Directed = true>
struct CsrGraph : internal::GraphBase<CsrGraph<T, Directed>, T, Directed> {
  private:
    using Base = internal::GraphBase<CsrGraph<T, Directed>, T, Directed>;
    using Base::_size;
    friend Base;

  public:
    using typename Base::edge_type;

    /// @brief 頂点 v の隣接辺を走査する軽量 view（CSR の連続領域を指す）
    /// @note `ListGraph<T>::operator[]` が返す `std::vector<edge_type>` と同様に、
    ///       順方向・逆方向の走査と添字アクセスをサポートする。
    /// @complexity すべての操作が $O(1)$
    struct adjacency {
        /// @brief 読み取り専用の順方向イテレータ型
        /// @complexity 型エイリアスで実行時計算量はない
        using const_iterator = typename std::vector<edge_type>::const_iterator;
        /// @brief 読み取り専用の逆方向イテレータ型
        /// @complexity 型エイリアスで実行時計算量はない
        using const_reverse_iterator = typename std::vector<edge_type>::const_reverse_iterator;

        /// @brief 半開区間[first, last)を指すviewを構築する
        /// @complexity $O(1)$
        adjacency(const_iterator first, const_iterator last) : _first(first), _last(last) {}

        /// @brief 先頭iteratorを返す
        /// @complexity $O(1)$
        const_iterator begin() const { return _first; }

        /// @brief 終端iteratorを返す
        /// @complexity $O(1)$
        const_iterator end() const { return _last; }

        /// @brief 逆順の先頭iteratorを返す
        /// @complexity $O(1)$
        const_reverse_iterator rbegin() const { return const_reverse_iterator(_last); }

        /// @brief 逆順の終端iteratorを返す
        /// @complexity $O(1)$
        const_reverse_iterator rend() const { return const_reverse_iterator(_first); }

        /// @brief 辺数を返す
        /// @complexity $O(1)$
        int size() const { return (int)(_last - _first); }

        /// @brief 辺が空か返す
        /// @complexity $O(1)$
        bool empty() const { return _first == _last; }

        /// @brief i番目の辺を返す
        /// @complexity $O(1)$
        const edge_type &operator[](int i) const { return _first[i]; }

      private:
        const_iterator _first, _last;
    };

    /// @brief 頂点を持たないグラフを構築する
    /// @complexity $O(1)$
    CsrGraph() : Base(), _built(false), start(1), elist(), pending(), pos() {}

    /// @brief v頂点のグラフを構築する
    /// @complexity $O(V)$
    explicit CsrGraph(int v) : Base(v), _built(false), start(v + 1), elist(), pending(), pos() {}

    /// @brief 頂点iの隣接辺viewを返す
    /// @complexity $O(1)$
    adjacency operator[](int i) const {
        assert(_built);
        assert(0 <= i && i < _size);
        return adjacency(std::next(elist.begin(), start[i]), std::next(elist.begin(), start[i + 1]));
    }

    /// @brief 全辺を平坦に走査する（CSR の連続領域をそのまま返す）
    /// @complexity $O(1)$
    const std::vector<edge_type> &all_edges() const {
        assert(_built);
        return elist;
    }

    /// @brief 追加予定の辺数を見積もって内部バッファを予約する
    /// @param num_edges `add_edge` の総呼び出し回数（= 辺 ID 数）の見積もり
    /// @param edge_count 有向辺の総数の見積もり（無向辺は 2 と数える）
    ///
    /// 辺数が事前に分かっている場合（`edge_input` 経由など）に呼ぶと、
    /// `add_edge` 中の再確保を避けられる。
    /// @complexity 再確保が起きる場合は現在の辺数を $E$ として $O(E)$
    void reserve_edges(int num_edges, int edge_count) {
        pending.reserve(std::max(0, edge_count - (int)elist.size()));
        pos.reserve(num_edges);
    }

    /// @brief 蓄積した辺を CSR の連続領域に詰めて参照系 API を有効化する
    /// @details 呼ぶたびに、詰めてある辺とその後に追加した辺を合わせて詰め直すので、
    ///          辺を足したあとに何度呼んでもよい。同じ始点の辺は追加順に並ぶ。
    ///          詰め終えた辺は CSR の領域だけに持ち、追加順の控えは残さない。
    /// @complexity $O(V+E)$
    void build() {
        std::fill(start.begin(), start.end(), 0);
        for (auto &e : elist) ++start[e.from() + 1];
        for (auto &e : pending) ++start[e.from() + 1];
        for (int i = 0; i < _size; ++i) start[i + 1] += start[i];
        // 詰めてある辺の後ろに追加分を置けば、同じ始点の中で追加順が保たれる。
        // pos は「elist ++ pending」上の位置なので、各辺の新しい位置へ移す。
        auto counter = start;
        std::vector<edge_type> next(elist.size() + pending.size());
        std::vector<int> next_pos(pos.size());
        int j = 0;
        auto place = [&](const edge_type &e) {
            int k = counter[e.from()]++;
            if (pos[e.id()] == j) next_pos[e.id()] = k;
            next[k] = e;
            ++j;
        };
        for (auto &e : elist) place(e);
        for (auto &e : pending) place(e);
        elist.swap(next);
        pos.swap(next_pos);
        std::vector<edge_type>().swap(pending);  // 追加分の領域を解放する
        _built = true;
    }

  private:
    bool _built;
    std::vector<int> start;          // CSR の境界（start[v]..start[v+1]）
    std::vector<edge_type> elist;    // CSR 本体（from 昇順に詰めた有向辺）
    std::vector<edge_type> pending;  // 最後の build 以降に追加した有向辺（追加順）
    // 辺 ID ごとに、その ID で最初に格納した辺の「elist ++ pending」上の位置。
    // 辺そのものを ID 順に持つより省メモリで、get_edge はここから引く
    std::vector<int> pos;

    void store_edge(const edge_type &e, bool first) {
        if (first) pos.emplace_back((int)(elist.size() + pending.size()));
        pending.emplace_back(e);
        _built = false;
    }
    const edge_type &stored_edge(int id) const {
        int k = pos[id];
        return k < (int)elist.size() ? elist[k] : pending[k - elist.size()];
    }
    template <class F>
    void for_each_stored_edge(F f) const {
        for (const auto &e : elist) f(e);
        for (const auto &e : pending) f(e);
    }
    void begin_input(int num_edges, int edge_count) { reserve_edges(num_edges, edge_count); }
    void end_input() { build(); }
};

/// @brief 隣接リスト形式の無向グラフ
/// @details `add_edge` が往復 2 本に同じ ID を振る。`ListGraph<T, false>` の別名。
/// @tparam T 辺の重みの型。`void` を指定すると重みなしグラフになる。
/// @complexity 型エイリアスで実行時計算量はない
template <class T>
using UndirectedListGraph = ListGraph<T, false>;

/// @brief CSR 形式の無向グラフ
/// @details `add_edge` が往復 2 本に同じ ID を振る。`CsrGraph<T, false>` の別名。
/// @tparam T 辺の重みの型。`void` を指定すると重みなしグラフになる。
/// @complexity 型エイリアスで実行時計算量はない
template <class T>
using UndirectedCsrGraph = CsrGraph<T, false>;

// ---- グラフの concept（ListGraph<T> / CsrGraph<T> を共通の契約で扱う） ----

/// @brief グラフの辺の要件
/// @details 終点 `to()`・辺 ID `id()` を持つこと（`from()` / `weight()` は任意）。
///          `ListGraph<T>` / `CsrGraph<T>` の `edge_type` がこれを満たす。
/// @tparam E 判定対象の辺型
/// @complexity コンパイル時制約で実行時計算量はない
template <class E>
concept graph_edge = requires(const E &e) {
    { e.to() } -> std::convertible_to<int>;
    { e.id() } -> std::convertible_to<int>;
};

/// @brief 重み付きグラフの辺の要件
/// @details `graph_edge` に加えて重み `weight()` を持つこと。
/// @tparam E 判定対象の辺型
/// @complexity コンパイル時制約で実行時計算量はない
template <class E>
concept weighted_graph_edge = graph_edge<E> && requires(const E &e) { e.weight(); };

/// @brief グラフの要件
/// @details 頂点数 `size()` と、頂点 `v` の隣接辺を走査できる `operator[](int)` を持つこと。
///          `g[v]` は `graph_edge` を要素とする range（隣接リスト or CSR の view）。
///          隣接リスト版 `ListGraph<T>` と CSR 版 `CsrGraph<T>` の両方がこれを満たすので、
///          グラフアルゴリズムを `graph_type G` でテンプレート化すればどちらでも受け取れる。
/// @tparam G 判定対象のグラフ型
/// @complexity コンパイル時制約で実行時計算量はない
template <class G>
concept graph_type = requires(const G &g, int v) {
    { g.size() } -> std::convertible_to<int>;
    { g[v] } -> std::ranges::range;
    requires graph_edge<std::ranges::range_value_t<decltype(g[v])>>;
};

/// @brief 重み付きグラフの要件
/// @details `graph_type` に加えて、隣接辺が `weighted_graph_edge`（重み付き）であること。
///          辺重みを参照するアルゴリズム（shortest_path / minimum_spanning_tree 等）で使う。
/// @tparam G 判定対象のグラフ型
/// @complexity コンパイル時制約で実行時計算量はない
template <class G>
concept weighted_graph_type =
    graph_type<G> && weighted_graph_edge<std::ranges::range_value_t<decltype(std::declval<const G &>()[0])>>;

/// @brief グラフ型 G の辺型（`G::edge_type` に依らず隣接 range から取り出す）
/// @complexity 型エイリアスで実行時計算量はない
template <graph_type G>
using graph_edge_t = std::ranges::range_value_t<decltype(std::declval<const G &>()[0])>;

/// @brief 重み付きグラフ型 G の辺重みの型
/// @complexity 型エイリアスで実行時計算量はない
template <weighted_graph_type G>
using graph_weight_t = decltype(std::declval<graph_edge_t<G>>().weight());

/// @brief 重みなしグラフの要件
/// @details `weighted_graph_type` のうち、辺重みが `Unweighted` のもの。
/// @tparam G 判定対象のグラフ型
/// @complexity コンパイル時制約で実行時計算量はない
template <class G>
concept unweighted_graph_type =
    weighted_graph_type<G> && std::is_same_v<std::remove_cvref_t<graph_weight_t<G>>, Unweighted>;

/// @brief 実重み付きグラフの要件
/// @details `weighted_graph_type` のうち、辺重みが `Unweighted` でない（=実際の重みを持つ）もの。
///          `unweighted_graph_type` と排他なので、両者でオーバーロードを分けられる
///          （重みなし → BFS、実重み → ダイクストラ法 など）。
/// @tparam G 判定対象のグラフ型
/// @complexity コンパイル時制約で実行時計算量はない
template <class G>
concept properly_weighted_graph_type = weighted_graph_type<G> && !unweighted_graph_type<G>;

/// @brief 型で有向グラフと宣言されたグラフの要件
/// @details `static constexpr bool directed` が `true` のもの（`ListGraph<T>` / `CsrGraph<T>`）。
///          `GridGraph` のように向きを宣言しない型はこれも `undirected_graph_type` も満たさない。
/// @tparam G 判定対象のグラフ型
/// @complexity コンパイル時制約で実行時計算量はない
template <class G>
concept directed_graph_type = graph_type<G> && requires {
    { G::directed } -> std::convertible_to<bool>;
} && G::directed;

/// @brief 型で無向グラフと宣言されたグラフの要件
/// @details `static constexpr bool directed` が `false` のもの（`UndirectedListGraph<T>` /
///          `UndirectedCsrGraph<T>`）。無向辺の往復 2 本が同じ辺 ID を持つ。
/// @tparam G 判定対象のグラフ型
/// @complexity コンパイル時制約で実行時計算量はない
template <class G>
concept undirected_graph_type = graph_type<G> && requires {
    { G::directed } -> std::convertible_to<bool>;
} && !G::directed;

namespace internal {

template <graph_type G>
struct graph_weight_arg {
    using type = void;
};

template <properly_weighted_graph_type G>
struct graph_weight_arg<G> {
    using type = std::remove_cvref_t<graph_weight_t<G>>;
};

}  // namespace internal

/// @brief グラフ型 G と同じ重みを持つ `ListGraph` / `CsrGraph` のテンプレート引数
/// @details 実重み付きなら重みの型、重みなし（`Unweighted`）や重みを持たないグラフなら `void`。
///          `graph_weight_t<G>` をそのまま渡すと重みなしで `ListGraph<Unweighted>` になってしまうので、
///          G から新しいグラフを作るときはこちらを使う。
/// @complexity 型エイリアスで実行時計算量はない
template <graph_type G>
using graph_weight_arg_t = typename internal::graph_weight_arg<G>::type;

namespace internal {

// g[v] を 1 回だけ評価して保持する。反復 DFS の各フレームに持たせ、隣接を辿るたびに
// g[v] を作り直さないようにする（GridGraph の g[v] はコールバックを K 回呼ぶ）。
// g[v] が参照を返すグラフ（ListGraph）は参照を、値を返すグラフ（CsrGraph・GridGraph）は値を持つ。
template <class G>
struct adjacency_ref {
    using reference = decltype(std::declval<const G &>()[0]);
    using value_type = std::remove_cvref_t<reference>;
    static constexpr bool by_reference = std::is_lvalue_reference_v<reference>;

    adjacency_ref(const G &g, int v) : adj(make(g, v)) {}

    const value_type &get() const {
        if constexpr (by_reference) return *adj;
        else return adj;
    }

  private:
    std::conditional_t<by_reference, const value_type *, value_type> adj;

    static auto make(const G &g, int v) {
        if constexpr (by_reference) return &g[v];
        else return g[v];
    }
};

// 辺 ID ごとの始点・終点・重み。found[i] が偽の ID は格納されていない。
// グラフから辺 ID 順に新しいグラフを作る処理（subdivide_edges・contract）が使う。
template <graph_type G>
struct edges_by_id {
    using weight_arg = graph_weight_arg_t<G>;
    std::vector<int> from, to;
    std::vector<char> found;
    [[no_unique_address]] std::conditional_t<std::is_void_v<weight_arg>, std::monostate, std::vector<weight_arg>>
        weight;

    explicit edges_by_id(const G &g) {
        int n = g.size();
        // 無向辺は往復 2 本のうち最初に見つけた向きで記録する
        for (int v = 0; v < n; ++v) {
            for (auto &e : g[v]) {
                int id = e.id();
                if (id >= (int)found.size()) {
                    from.resize(id + 1), to.resize(id + 1), found.resize(id + 1);
                    if constexpr (!std::is_void_v<weight_arg>) weight.resize(id + 1);
                }
                if (found[id]) continue;
                found[id] = true;
                from[id] = v, to[id] = e.to();
                if constexpr (!std::is_void_v<weight_arg>) weight[id] = e.weight();
            }
        }
        // 走査順だと逆向きに見つかることがあるので、追加時の向きが分かればそれに揃える
        if constexpr (requires { g.get_edge(0).from(); }) {
            for (int i = 0; i < size(); ++i) {
                if (found[i]) from[i] = g.get_edge(i).from(), to[i] = g.get_edge(i).to();
            }
        }
    }

    // 辺 ID の最大値 + 1
    int size() const { return found.size(); }
};

}  // namespace internal
