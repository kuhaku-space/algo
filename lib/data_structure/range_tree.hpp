#pragma once
#include <algorithm>
#include <cassert>
#include <iterator>
#include <utility>
#include "data_structure/segment_tree.hpp"

/// @file
/// @brief 領域木 (RangeTree)
/// @details `build` 前に登録した点だけを持ち、点更新と矩形積を $O(\log^2 n)$ で処理する。
/// @note 非 const の `operator()(x, y)` は `Reference` プロキシを返し、`rt(x, y) = v`・`rt(x, y) += v`・
///       `chmax(rt(x, y), v)` と書ける。`+=` は `set(x, y, get(x, y) + v)` と同じで、`M::op` ではなく値の型の `+`
///       を使う。
/// @note 書き込みは登録点に限る（未登録点への書き込みは `assert` で落ちる）。読み出しは未登録点なら単位元を返す。
/// @code
/// #include <iostream>
/// #include "data_structure/range_tree.hpp"
///
/// int main() {
///     RangeTree<monoid::Add<long long>> rt;
///     rt.add(1, 2);
///     rt.add(3, 4);
///     rt.build();
///     rt(1, 2) += 5;
///     rt(3, 4) = 7;
///     rt(1, 2) += 1;
///     std::cout << rt.prod(0, 0, 2, 5) << '\n';  // 6
///     std::cout << rt.prod(0, 0, 5, 5) << '\n';  // 13
/// }
/// @endcode

/// @brief 領域木
/// @see https://hitonanode.github.io/cplib-cpp/segmenttree/rangetree.hpp.html
template <class M, class T = int>
struct RangeTree {
  private:
    using point_type = std::pair<T, T>;
    using value_type = typename M::value_type;
    using VT = value_type;

  public:
    /// @brief 座標(x,y)の要素として振る舞うproxy。値への変換・代入・`+=`・`chmax` / `chmin` ができる
    /// @complexity 各操作は $O(\log^2 n)$（値の読み出しだけなら $O(\log n)$）
    struct Reference {
      private:
        RangeTree<M, T> &self;
        T x, y;

      public:
        Reference(RangeTree<M, T> &self, T x, T y) : self(self), x(x), y(y) {}
        Reference(const Reference &) = default;
        // 参照の張り替えではなく値の代入(std::vector<bool>::referenceと同じ)
        Reference &operator=(const Reference &v) { return *this = VT(v); }
        Reference &operator=(VT v) {
            self.set(x, y, std::move(v));
            return *this;
        }
        // M::opではなく値の型の+で加える
        Reference &operator+=(const VT &v) {
            self.set(x, y, self.get(x, y) + v);
            return *this;
        }
        operator VT() const { return self.get(x, y); }
        // chmax(t(x, y), v) / chmin(t(x, y), v) をADLで解決する
        // (proxyは右辺値なのでchmax(T &, const U &)には束縛できない)
        friend bool chmax(Reference ref, const VT &v) {
            if (!(ref.self.get(ref.x, ref.y) < v)) return false;
            ref.self.set(ref.x, ref.y, v);
            return true;
        }
        friend bool chmin(Reference ref, const VT &v) {
            if (!(v < ref.self.get(ref.x, ref.y))) return false;
            ref.self.set(ref.x, ref.y, v);
            return true;
        }
    };

    /// @brief 空の領域木を構築する
    /// @complexity $O(1)$
    RangeTree() = default;

    /// @brief build前に使用する座標を登録する
    /// @complexity 償却 $O(1)$
    void add(T x, T y) noexcept { pts.emplace_back(x, y); }

    /// @brief 登録した座標から領域木を構築する
    /// @complexity 登録点数を $n$ として時間・空間ともに $O(n\log n)$
    void build() {
        std::sort(pts.begin(), pts.end());
        pts.erase(std::unique(pts.begin(), pts.end()), pts.end());
        size = pts.size();

        range2yxs.resize(size * 2);
        for (int i = 0; i < size; i++) range2yxs[size + i] = {{pts[i].second, pts[i].first}};
        for (int i = size - 1; i > 0; i--) {
            auto &lch = range2yxs[i * 2];
            auto &rch = range2yxs[i * 2 + 1];
            std::merge(lch.begin(), lch.end(), rch.begin(), rch.end(), std::back_inserter(range2yxs[i]));
            range2yxs[i].erase(std::unique(range2yxs[i].begin(), range2yxs[i].end()), range2yxs[i].end());
        }
        for (const auto &v : range2yxs) segtrees.emplace_back(v.size());
    }

    /// @brief 登録点の値を設定する
    /// @complexity $O(\log^2 n)$
    void set(T x, T y, value_type val) {
        int i = std::distance(pts.begin(), std::lower_bound(pts.begin(), pts.end(), point_type{x, y}));
        assert(i < size && pts[i] == std::make_pair(x, y));
        for (i += size; i; i >>= 1) set(i, {x, y}, val);
    }

    /// @brief 登録点(x,y)を参照・代入できるproxyを返す
    /// @complexity $O(1)$
    Reference operator()(T x, T y) { return Reference(*this, x, y); }

    /// @brief 点(x,y)の値を返し、未登録なら単位元を返す
    /// @complexity $O(\log n)$
    value_type operator()(T x, T y) const { return get(x, y); }

    /// @brief 半開矩形 $[x_l,x_r)\times[y_l,y_r)$ のモノイド積を返す
    /// @complexity $O(\log^2 n)$
    value_type prod(T xl, T yl, T xr, T yr) const {
        auto comp = [](const point_type &l, const point_type &r) { return l.first < r.first; };
        int l = size + std::distance(pts.begin(), std::lower_bound(pts.begin(), pts.end(), point_type{xl, yr}, comp));
        int r = size + std::distance(pts.begin(), std::lower_bound(pts.begin(), pts.end(), point_type{xr, yr}, comp));
        value_type res = M::id();
        while (l < r) {
            if (l & 1) res = M::op(res, prod(l++, yl, yr));
            if (r & 1) res = M::op(res, prod(--r, yl, yr));
            l >>= 1, r >>= 1;
        }
        return res;
    }
    /// @brief 登録点の値を返し、未登録なら単位元を返す
    /// @complexity $O(\log n)$
    value_type get(T x, T y) const {
        int i = std::distance(pts.begin(), std::lower_bound(pts.begin(), pts.end(), point_type{x, y}));
        return i < size && pts[i] == std::make_pair(x, y) ? segtrees[size + i].get(0) : M::id();
    }

  private:
    int size;
    std::vector<point_type> pts;
    std::vector<std::vector<point_type>> range2yxs;
    std::vector<SegmentTree<M>> segtrees;

    void set(int v, point_type p, value_type val) {
        auto i = std::distance(range2yxs[v].begin(), std::lower_bound(range2yxs[v].begin(), range2yxs[v].end(),
                                                                      point_type{p.second, p.first}));
        segtrees[v].set(i, val);
    }

    value_type prod(int v, T yl, T yr) const {
        auto comp = [&](const point_type &l, const point_type &r) { return l.first < r.first; };
        auto il = std::distance(range2yxs[v].begin(),
                                std::lower_bound(range2yxs[v].begin(), range2yxs[v].end(), point_type{yl, yl}, comp));
        auto ir = std::distance(range2yxs[v].begin(),
                                std::lower_bound(range2yxs[v].begin(), range2yxs[v].end(), point_type{yr, yr}, comp));
        return segtrees[v].prod(il, ir);
    }
};
