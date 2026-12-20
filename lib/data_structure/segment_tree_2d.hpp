#pragma once
#include <array>
#include <bit>
#include <cassert>
#include <cstdint>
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

    // 外側の木のノード。child[0]・child[1]は左右の子の添字で、0は子なし(nodes[0]は空の番兵、nodes[1]が根)。
    // rootはこのノードの行区間を列方向に集めた内側の木の根で、内側の木はすべてpoolに置く
    struct Node {
        int child[2];
        int root;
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

    /// @brief h行w列の空の木を構築する
    /// @complexity $O(1)$
    SegmentTree2D(std::int64_t _h, std::int64_t _w)
        : nodes{{{0, 0}, 0}, {{0, 0}, 0}}, pool(), h(_h), w(_w), hsize(std::bit_ceil(std::uint64_t(_h))),
          wsize(std::bit_ceil(std::uint64_t(_w))) {}

    /// @brief 座標(x,y)の値を返す
    /// @complexity $O(\log h\log w)$
    T at(std::int64_t x, std::int64_t y) const {
        assert(0 <= x && x < h);
        assert(0 <= y && y < w);
        int node = 1;
        for (std::uint64_t bit = hsize >> 1; bit && node; bit >>= 1) node = nodes[node].child[(x & bit) != 0];
        return pool.get(nodes[node].root, wsize, y);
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
        // 1 段ごとに区間が半分になるので経路長は 63 以下
        std::array<int, 64> path;
        std::array<bool, 64> dirs;
        int depth = 0, node = 1;
        for (std::uint64_t bit = hsize >> 1; bit; bit >>= 1) {
            const bool dir = (x & bit) != 0;
            path[depth] = node, dirs[depth++] = dir;
            if (!nodes[node].child[dir]) {
                // push_backでnodesが再確保されうるので、Nodeへの参照を跨いで持たない
                const int c = int(nodes.size());
                nodes.push_back({{0, 0}, 0});
                nodes[node].child[dir] = c;
            }
            node = nodes[node].child[dir];
        }
        // 経路上の子の列 y の値は直前に書いた val なので、兄弟だけ読めばよい。
        // 兄弟の読み出しは互いに独立なので、書き込みより先にまとめて行う(メモリアクセスが重なって速い)
        std::array<T, 64> siblings;
        for (int d = 0; d < depth; ++d) {
            const int sibling = nodes[path[d]].child[!dirs[d]];
            siblings[d] = sibling ? pool.get(nodes[sibling].root, wsize, y) : M::id();
        }
        pool.set(nodes[node].root, wsize, y, val);
        while (depth--) {
            val = dirs[depth] ? M::op(siblings[depth], val) : M::op(val, siblings[depth]);
            pool.set(nodes[path[depth]].root, wsize, y, val);
        }
    }

    /// @brief 座標(x,y)を単位元へ戻す
    /// @complexity $O(\log h\log w)$
    void reset(std::int64_t x, std::int64_t y) { set(x, y, M::id()); }

    /// @brief 全要素の積を返す
    /// @complexity $O(1)$
    T all_prod() const { return pool.all_prod(nodes[1].root); }

    /// @brief 行[xl,xr)・列[yl,yr)の矩形積を返す
    /// @complexity $O(\log h\log w)$
    T prod(std::int64_t xl, std::int64_t xr, std::int64_t yl, std::int64_t yr) const {
        assert(0 <= xl && xl <= xr && xr <= h);
        assert(0 <= yl && yl <= yr && yr <= w);
        if (xl == xr || yl == yr) return M::id();
        const std::uint64_t a = xl, b = xr;
        T res = M::id();
        // 外側のノードiの行区間がすべて含まれるとき、その列[yl,yr)の積を右から掛ける
        auto take = [&](int i) {
            if (const int r = nodes[i].root; r) res = M::op(res, pool.prod(r, wsize, yl, yr));
        };
        // ノードの行区間を[l, l+len)とし、[a,b)が片方の子に収まる間は下る
        std::uint64_t l = 0, len = hsize;
        int node = 1;
        while (node) {
            if (a <= l && l + len <= b) {
                take(node);
                break;
            }
            len >>= 1;
            const std::uint64_t m = l + len;
            const auto &child = nodes[node].child;
            if (b <= m) {
                node = child[0];
            } else if (m <= a) {
                node = child[1], l = m;
            } else {
                // 左の子で[a,m)を、右の子で[m,b)を、境界に沿って1本ずつ下って求める。
                // 左の境界では深いほど左なので、取った右の子は後で逆順に掛ける
                std::array<int, 64> right;
                int cnt = 0;
                std::uint64_t ll = l, ww = len;
                for (int i = child[0]; i;) {
                    if (a <= ll) {
                        take(i);
                        break;
                    }
                    ww >>= 1;
                    if (a < ll + ww) right[cnt++] = nodes[i].child[1], i = nodes[i].child[0];
                    else i = nodes[i].child[1], ll += ww;
                }
                while (cnt) take(right[--cnt]);
                ll = m, ww = len;
                for (int i = child[1]; i;) {
                    if (ll + ww <= b) {
                        take(i);
                        break;
                    }
                    ww >>= 1;
                    if (ll + ww < b) take(nodes[i].child[0]), i = nodes[i].child[1], ll += ww;
                    else i = nodes[i].child[0];
                }
                break;
            }
        }
        return res;
    }

  private:
    std::vector<Node> nodes;
    internal::DynamicSegmentTreePool<M> pool;
    std::int64_t h, w;
    // 行・列の領域を2冪に切り上げた長さ
    std::uint64_t hsize, wsize;
};
