#pragma once
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <iterator>
#include <utility>
#include <vector>
#include "data_structure/dynamic_segment_tree.hpp"

/// @file
/// @brief 二次元セグメント木 (SegmentTree2D)
/// @details $h \times w$ の格子のうち値を設定した位置だけノードを作り、点更新と矩形積を $O(\log h \log w)$ で処理する。
/// @note 非 const の `operator()(x, y)` は `Reference` プロキシを返し、`st(x, y) = v`・`st(x, y) += v`・
///       `chmax(st(x, y), v)` と書ける。`+=` は `set(x, y, get(x, y) + v)` と同じで、`M::op` ではなく値の型の `+`
///       を使う。
/// @code
/// #include <iostream>
/// #include "data_structure/segment_tree_2d.hpp"
///
/// int main() {
///     SegmentTree2D<monoid::Add<long long>> st(1'000'000'000, 1'000'000'000);
///     st(1, 2) += 5;
///     st(999'999'999, 4) = 7;
///     st(1, 2) += 1;
///     std::cout << st.prod(0, 2, 0, 5) << '\n';  // 6
///     std::cout << st.all_prod() << '\n';        // 13
/// }
/// @endcode

/// @brief 二次元セグメント木
/// @complexity 点更新・矩形積は $O(\log h\log w)$
template <monoid_type M>
struct SegmentTree2D {
  private:
    using T = typename M::value_type;
    using VT = T;

    struct Node {
        using pointer = Node *;
        pointer left, right;
        DynamicSegmentTree<M> segtree;

        Node(std::int64_t w) : left(nullptr), right(nullptr), segtree(w) {}
    };

  public:
    /// @brief 座標(x,y)の要素として振る舞うproxy。値への変換・代入・`+=`・`chmax` / `chmin` ができる
    /// @complexity 各操作は $O(\log h\log w)$
    struct Reference {
      private:
        SegmentTree2D<M> &self;
        std::int64_t x, y;

      public:
        Reference(SegmentTree2D<M> &self, std::int64_t x, std::int64_t y) : self(self), x(x), y(y) {}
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

    /// @brief 内部ノードへのpointer型
    /// @complexity 型エイリアスで実行時計算量はない
    using node_ptr = typename Node::pointer;

    /// @brief h行w列の空の木を構築する
    /// @complexity $O(1)$
    SegmentTree2D(std::int64_t _h, std::int64_t _w) : root(new Node(_w)), h(_h), w(_w) {}

    /// @brief 座標(x,y)の値を返す
    /// @complexity $O(\log h\log w)$
    T at(std::int64_t x, std::int64_t y) const {
        node_ptr node = root;
        std::int64_t l = 0, r = h;
        while (r - l > 1) {
            if (!node) return M::id();
            std::int64_t m = (l + r) >> 1;
            if (x < m) r = m, node = node->left;
            else l = m, node = node->right;
        }
        return node ? node->segtree.get(y) : M::id();
    }

    /// @brief 座標(x,y)を参照・代入できるproxyを返す
    /// @complexity $O(1)$
    Reference operator()(std::int64_t x, std::int64_t y) {
        assert(0 <= x && x < h);
        assert(0 <= y && y < w);
        return Reference(*this, x, y);
    }

    /// @brief 座標(x,y)の値を返す
    /// @complexity $O(\log h\log w)$
    T operator()(std::int64_t x, std::int64_t y) const { return at(x, y); }

    /// @brief 座標(x,y)の値を返す
    /// @complexity $O(\log h\log w)$
    T get(std::int64_t x, std::int64_t y) const { return at(x, y); }

    /// @brief 座標(x,y)をvalへ変更する
    /// @complexity $O(\log h\log w)$
    void set(std::int64_t x, std::int64_t y, T val) {
        assert(0 <= x && x < h);
        assert(0 <= y && y < w);
        // 1 段ごとに区間が半分になるので経路長は 64 以下
        node_ptr node = root, nodes[64];
        int depth = 0;
        std::int64_t l = 0, r = h;
        while (r - l > 1) {
            std::int64_t m = (l + r) >> 1;
            nodes[depth++] = node;
            if (x < m) {
                if (!node->left) node->left = new Node(w);
                r = m, node = node->left;
            } else {
                if (!node->right) node->right = new Node(w);
                l = m, node = node->right;
            }
        }
        node->segtree.set(y, val);

        // 経路上の子の列 y の値は直前に書いた val なので、兄弟だけ読めばよい
        while (depth) {
            node_ptr child = node;
            node = nodes[--depth];
            if (child == node->left) val = M::op(val, node->right ? node->right->segtree.get(y) : M::id());
            else val = M::op(node->left ? node->left->segtree.get(y) : M::id(), val);
            node->segtree.set(y, val);
        }
    }

    /// @brief 座標(x,y)を単位元へ戻す
    /// @complexity $O(\log h\log w)$
    void reset(std::int64_t x, std::int64_t y) { set(x, y, M::id()); }

    /// @brief 全要素の積を返す
    /// @complexity $O(1)$
    T all_prod() const { return root ? root->segtree.all_prod() : M::id(); }

    /// @brief 行[xl,xr)・列[yl,yr)の矩形積を返す
    /// @complexity $O(\log h\log w)$
    T prod(std::int64_t xl, std::int64_t xr, std::int64_t yl, std::int64_t yr) const {
        assert(0 <= xl && xl <= xr && xr <= h);
        assert(0 <= yl && yl <= yr && yr <= w);
        return prod(xl, xr, yl, yr, root, 0, h);
    }

  private:
    node_ptr root;
    std::int64_t h, w;

    T prod(std::int64_t xl, std::int64_t xr, std::int64_t yl, std::int64_t yr, node_ptr node, std::int64_t l,
           std::int64_t r) const {
        if (!node || r <= xl || xr <= l) return M::id();
        if (xl <= l && r <= xr) return node->segtree.prod(yl, yr);
        std::int64_t m = (l + r) >> 1;
        return M::op(prod(xl, xr, yl, yr, node->left, l, m), prod(xl, xr, yl, yr, node->right, m, r));
    }
};
