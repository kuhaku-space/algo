#pragma once
#include <cassert>
#include <cstdint>
#include <utility>
#include <vector>
#include "algebra/monoid.hpp"

/// @file
/// @brief マージ可能セグメント木 (MergeableSegmentTree)
/// @details 同じ添字領域 $[0, n)$ を持つ複数の動的セグメント木を管理する。点更新・区間積に加え、
///          2 本の木を添字ごとのモノイド積で併合できる。
/// @note モノイドの可換性は不要。区間積は添字の昇順、併合時の各要素は併合先・併合元の順で積を取る。
/// @note 併合元は空になり、再利用できる。永続化や遅延伝播は行わない。
/// @code
/// #include <cassert>
/// #include <iostream>
/// #include "data_structure/mergeable_segment_tree.hpp"
/// #include "data_structure/union_find.hpp"
///
/// int main() {
///     // 各連結成分について色ごとの頂点数を管理する
///     UnionFind uf(3);
///     MergeableSegmentTree<monoid::Add<int>> seg(3, 3);
///     seg.set(0, 1, 1);
///     seg.set(1, 1, 1);
///     seg.set(2, 2, 1);
///     uf.unite(0, 1, [&](int r, int c) { seg.merge(r, c); });
///     std::cout << seg.get(uf.root(0), 1) << '\n';  // 2
///     uf.unite(1, 2, [&](int r, int c) { seg.merge(r, c); });
///     std::cout << seg.prod(uf.root(0), 1, 3) << '\n';  // 3
///     int empty = uf.root(0) == 0 ? 1 : 0;
///     assert(seg.all_prod(empty) == 0);
///     seg.set(empty, 2, 4);
///     assert(seg.get(uf.root(0), 2) == 1);
/// }
/// @endcode

/// @brief マージ可能セグメント木
/// @details ノードを共有の配列に確保し、子を添字で管理する。異なる木の間で生きているノードは共有しない。
///          併合のたびに全体で生きているノード数が訪問した共通ノード数だけ減少するので、
///          $q$ 回の点更新と $k$ 回の併合の合計時間は償却 $O(q\log(n+1)+k)$ となる。
/// @complexity 木の本数を $m$、点更新の総回数を $q$ として構築 $O(m)$、空間 $O(m+q\log(n+1))$
///             （併合で不要になったノードも解放せず、確保済み領域に残す）
template <monoid_type M>
struct MergeableSegmentTree {
  private:
    using T = typename M::value_type;

  public:
    /// @brief 添字領域 $[0,n)$ を持つ空の木を m 本構築する
    /// @pre $m,n\geq 0$
    /// @complexity $O(m)$
    MergeableSegmentTree(int m, std::int64_t _n) : n(_n), data(1, Node{M::id()}) {
        assert(m >= 0 && n >= 0);
        roots.resize(m);
    }

    /// @brief i 番目の木の k 番目の値を返す
    /// @pre $0\leq i<m$、$0\leq k<n$
    /// @complexity $O(\log(n+1))$
    T get(int i, std::int64_t k) const {
        check_tree(i);
        assert(0 <= k && k < n);
        std::int64_t l = 0, r = n;
        int u = roots[i];
        while (u && r - l > 1) {
            std::int64_t mid = l + (r - l) / 2;
            if (k < mid) u = data[u].child[0], r = mid;
            else u = data[u].child[1], l = mid;
        }
        return data[u].value;
    }

    /// @brief i 番目の木の k 番目の値を val に変更する
    /// @pre $0\leq i<m$、$0\leq k<n$
    /// @complexity 償却 $O(\log(n+1))$
    void set(int i, std::int64_t k, T val) {
        check_tree(i);
        assert(0 <= k && k < n);
        roots[i] = set(roots[i], 0, n, k, std::move(val));
    }

    /// @brief i 番目の木の k 番目の値を単位元へ戻す
    /// @details ノードは削除しない。
    /// @pre $0\leq i<m$、$0\leq k<n$
    /// @complexity 償却 $O(\log(n+1))$
    void reset(int i, std::int64_t k) { set(i, k, M::id()); }

    /// @brief i 番目の木の全要素の積を返す
    /// @pre $0\leq i<m$
    /// @complexity $O(1)$
    T all_prod(int i) const {
        check_tree(i);
        return data[roots[i]].value;
    }

    /// @brief i 番目の木の半開区間 $[a,b)$ の積を返す
    /// @details $a\geq b$ なら単位元を返す。
    /// @pre $0\leq i<m$、$0\leq a,b\leq n$
    /// @complexity $O(1+\log(n+1))$
    T prod(int i, std::int64_t a, std::int64_t b) const {
        check_tree(i);
        assert(0 <= a && a <= n);
        assert(0 <= b && b <= n);
        if (a >= b) return M::id();
        return prod(roots[i], 0, n, a, b);
    }

    /// @brief j 番目の木を i 番目の木へ併合する
    /// @details 各位置 `k` の値を `M::op(get(i, k), get(j, k))` に変更し、`j` 番目の木を空にする。
    ///          i と j が同じなら何もしない。新しいノードは確保しない。
    /// @pre $0\leq i,j<m$
    /// @complexity 2 本の木の共通ノード数を $c$ として $O(1+c)$
    void merge(int i, int j) {
        check_tree(i);
        check_tree(j);
        if (i == j) return;
        roots[i] = merge(roots[i], roots[j], 0, n);
        roots[j] = 0;
    }

  private:
    struct Node {
        T value;
        int child[2] = {0, 0};
    };

    std::int64_t n;
    std::vector<Node> data;
    std::vector<int> roots;

    void check_tree(int i) const { assert(0 <= i && i < (int)roots.size()); }

    void update(int u) { data[u].value = M::op(data[data[u].child[0]].value, data[data[u].child[1]].value); }

    int set(int u, std::int64_t l, std::int64_t r, std::int64_t k, T val) {
        if (!u) {
            u = int(data.size());
            data.push_back(Node{M::id()});
        }
        if (r - l == 1) {
            data[u].value = std::move(val);
            return u;
        }
        std::int64_t mid = l + (r - l) / 2;
        int dir = k >= mid;
        // 再帰中に data が再確保されてもよいよう、ノードの参照を保持しない
        int v = set(data[u].child[dir], dir ? mid : l, dir ? r : mid, k, std::move(val));
        data[u].child[dir] = v;
        update(u);
        return u;
    }

    T prod(int u, std::int64_t l, std::int64_t r, std::int64_t a, std::int64_t b) const {
        if (!u || b <= l || r <= a) return M::id();
        if (a <= l && r <= b) return data[u].value;
        std::int64_t mid = l + (r - l) / 2;
        return M::op(prod(data[u].child[0], l, mid, a, b), prod(data[u].child[1], mid, r, a, b));
    }

    int merge(int u, int v, std::int64_t l, std::int64_t r) {
        if (!u || !v) return u ? u : v;
        if (r - l == 1) {
            data[u].value = M::op(data[u].value, data[v].value);
            return u;
        }
        std::int64_t mid = l + (r - l) / 2;
        data[u].child[0] = merge(data[u].child[0], data[v].child[0], l, mid);
        data[u].child[1] = merge(data[u].child[1], data[v].child[1], mid, r);
        update(u);
        return u;
    }
};
