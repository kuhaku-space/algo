#pragma once
#include <array>
#include <bit>
#include <cassert>
#include <cstdint>
#include <utility>
#include <vector>
#include "algebra/monoid.hpp"

/// @file
/// @brief 動的セグメント木 (DynamicSegmentTree)
/// @details 添字領域 $[0, n)$ のうち値を設定した位置だけノードを作るセグメント木。$n$ が大きくても
///          座標圧縮なしで点更新と区間積を扱える。
/// @note 非 const の `operator[]` は `Reference` プロキシを返す。`seg[i] = seg[j]` は参照の
///       張り替えではなく値の代入（`std::vector<bool>::reference` と同じ）。
/// @note `seg[k] += x` は `set(k, get(k) + x)` と同じで、`M::op` ではなく `T` の `+` を使う。
/// @note `Reference` は `chmax` / `chmin` を hidden friend に持つので `chmax(seg[k], val)` と書ける。
///       比較には `operator<` のみを使い、値が変わらないときは `set` を呼ばない。
/// @code
/// #include <iostream>
/// #include "data_structure/dynamic_segment_tree.hpp"
///
/// int main() {
///     DynamicSegmentTree<monoid::Add<long long>> seg(1'000'000'001);
///     seg[3] += 2;
///     seg[1'000'000'000] += 5;
///     seg[3] += 1;
///     std::cout << seg.prod(0, 10) << '\n';  // 3
///     std::cout << seg.all_prod() << '\n';   // 8
///
///     DynamicSegmentTree<monoid::Max<long long>> mx(1'000'000'000);
///     chmax(mx[7], 4);                      // v[7] = max(v[7], 4)
///     std::cout << mx.all_prod() << '\n';
/// }
/// @endcode

namespace internal {

// 動的セグメント木のノードを複数の木で共有する置き場。木は根の添字で表し、0は空の木。
// 各ノードは添字indexの1要素を持ち、木はindexについての二分探索木になる。子の添字0は子なしで、
// data[0]は積が単位元の番兵。sizeは木の領域長を2冪に切り上げたもので、区間[l,l+w)の中点で
// 分けることは添字のビットを上から見ることに当たる
template <monoid_type M>
struct DynamicSegmentTreePool {
    using T = typename M::value_type;

    struct Node {
        std::uint64_t index;
        int child[2];
        T value, product;

        Node(std::uint64_t _index, T _value) : index(_index), child{0, 0}, value(_value), product(std::move(_value)) {}
    };

    std::vector<Node> data;

    DynamicSegmentTreePool() : data() { data.emplace_back(0, M::id()); }

    T get(int root, std::uint64_t size, std::uint64_t key) const {
        std::uint64_t bit = size >> 1;
        for (int idx = root; idx; bit >>= 1) {
            const Node &node = data[idx];
            if (node.index == key) return node.value;
            idx = node.child[(key & bit) != 0];
        }
        return M::id();
    }

    // rootが0なら新しい根を書き込む
    void set(int &root, std::uint64_t size, std::uint64_t key, T val) {
        if (!root) {
            root = int(data.size());
            data.emplace_back(key, std::move(val));
            return;
        }
        // 深さは領域長2^63でも64以下
        std::array<int, 64> path;
        int depth = 0, idx = root;
        for (std::uint64_t bit = size >> 1;; bit >>= 1) {
            path[depth++] = idx;
            Node &node = data[idx];
            if (node.index == key) {
                node.value = std::move(val);
                break;
            }
            const bool dir = (key & bit) != 0;
            // 左へ下るなら大きい方、右へ下るなら小さい方をこのノードに残し、もう一方を子へ送る
            if ((node.index < key) != dir) std::swap(key, node.index), std::swap(val, node.value);
            if (!node.child[dir]) {
                node.child[dir] = int(data.size());
                data.emplace_back(key, std::move(val));
                break;
            }
            idx = node.child[dir];
        }
        while (depth) {
            Node &node = data[path[--depth]];
            node.product = M::op(M::op(data[node.child[0]].product, node.value), data[node.child[1]].product);
        }
    }

    const T &all_prod(int root) const { return data[root].product; }

    // a < b を仮定する
    T prod(int root, std::uint64_t size, std::uint64_t a, std::uint64_t b) const {
        // 答えは sml * smr。ノードの区間を[l, l+w)とし、[a,b)が片方の子に収まる間は下る
        T sml = M::id(), smr = M::id();
        std::uint64_t l = 0, w = size;
        int idx = root;
        while (idx) {
            const Node &node = data[idx];
            if (a <= l && l + w <= b) return M::op(M::op(sml, node.product), smr);
            w >>= 1;
            const std::uint64_t m = l + w;
            const bool in = a <= node.index && node.index < b;
            if (b <= m) {
                // node.indexは左の子のどの添字より大きい
                if (in) smr = M::op(node.value, smr);
                idx = node.child[0];
            } else if (m <= a) {
                if (in) sml = M::op(sml, node.value);
                idx = node.child[1], l = m;
            } else {
                // 左の子で[a,m)を、右の子で[m,b)を、境界に沿って1本ずつ下って求める
                T mid = M::id();
                std::uint64_t ll = l, ww = w;
                for (int i = node.child[0]; i;) {
                    const Node &nd = data[i];
                    if (a <= ll) {
                        sml = M::op(sml, nd.product);
                        break;
                    }
                    ww >>= 1;
                    if (a < ll + ww) {
                        const T &right = data[nd.child[1]].product;
                        mid = M::op(a <= nd.index ? M::op(nd.value, right) : right, mid);
                        i = nd.child[0];
                    } else {
                        if (a <= nd.index) sml = M::op(sml, nd.value);
                        i = nd.child[1], ll += ww;
                    }
                }
                sml = M::op(sml, mid);
                if (in) sml = M::op(sml, node.value);
                ll = m, ww = w;
                for (int i = node.child[1]; i;) {
                    const Node &nd = data[i];
                    if (ll + ww <= b) {
                        sml = M::op(sml, nd.product);
                        break;
                    }
                    ww >>= 1;
                    if (ll + ww < b) {
                        sml = M::op(sml, data[nd.child[0]].product);
                        if (nd.index < b) sml = M::op(sml, nd.value);
                        i = nd.child[1], ll += ww;
                    } else {
                        if (nd.index < b) smr = M::op(nd.value, smr);
                        i = nd.child[0];
                    }
                }
                break;
            }
        }
        return M::op(sml, smr);
    }
};

}  // namespace internal

/// @brief 動的セグメント木
/// @complexity 点更新・区間積は領域長を $n$ として $O(\log n)$
template <monoid_type M>
struct DynamicSegmentTree {
  private:
    using T = typename M::value_type;

  public:
    /// @brief k番目の要素として振る舞うproxy。値への変換・代入・`+=`・`chmax` / `chmin` ができる
    /// @complexity 各操作 $O(\log n)$
    struct Reference {
      private:
        DynamicSegmentTree<M> &self;
        std::int64_t k;

      public:
        Reference(DynamicSegmentTree<M> &self, std::int64_t k) : self(self), k(k) {}
        Reference(const Reference &) = default;
        // 参照の張り替えではなく値の代入(std::vector<bool>::referenceと同じ)
        Reference &operator=(const Reference &x) { return *this = T(x); }
        Reference &operator=(T x) {
            self.set(k, std::move(x));
            return *this;
        }
        // M::opではなくTの+で加える
        Reference &operator+=(const T &x) {
            self.set(k, self.get(k) + x);
            return *this;
        }
        operator T() const { return self.get(k); }
        // chmax(seg[k], x) / chmin(seg[k], x) をADLで解決する
        // (proxyは右辺値なのでchmax(T &, const U &)には束縛できない)
        friend bool chmax(Reference ref, const T &x) {
            if (!(ref.self.get(ref.k) < x)) return false;
            ref.self.set(ref.k, x);
            return true;
        }
        friend bool chmin(Reference ref, const T &x) {
            if (!(x < ref.self.get(ref.k))) return false;
            ref.self.set(ref.k, x);
            return true;
        }
    };

    /// @brief 添字領域[0,n)の空の木を構築する
    /// @complexity $O(1)$
    DynamicSegmentTree(std::int64_t _n) : pool(), root(0), n(_n), size(std::bit_ceil(std::uint64_t(_n))) {}

    /// @brief k番目の値を返す
    /// @complexity $O(\log n)$
    T operator[](std::int64_t k) const {
        assert(0 <= k && k < n);
        return pool.get(root, size, k);
    }

    /// @brief k番目を参照・代入できるproxyを返す
    /// @complexity 取得は $O(1)$、値の読み書きは $O(\log n)$
    Reference operator[](std::int64_t k) {
        assert(0 <= k && k < n);
        return Reference(*this, k);
    }

    /// @brief k番目の値を返す
    /// @complexity $O(\log n)$
    T at(std::int64_t k) const { return operator[](k); }

    /// @brief k番目の値を返す
    /// @complexity $O(\log n)$
    T get(std::int64_t k) const { return operator[](k); }

    /// @brief k番目をvalへ変更する
    /// @complexity $O(\log n)$
    void set(std::int64_t k, T val) {
        assert(0 <= k && k < n);
        pool.set(root, size, k, std::move(val));
    }

    /// @brief k番目を単位元へ戻す
    /// @complexity $O(\log n)$
    void reset(std::int64_t k) { set(k, M::id()); }

    /// @brief 全要素の積を返す
    /// @complexity $O(1)$
    T all_prod() const { return pool.all_prod(root); }

    /// @brief 半開区間[a,b)の積を返す
    /// @complexity $O(\log n)$
    T prod(std::int64_t a, std::int64_t b) const {
        assert(0 <= a && a <= n);
        assert(0 <= b && b <= n);
        if (a >= b) return M::id();
        return pool.prod(root, size, a, b);
    }

  private:
    internal::DynamicSegmentTreePool<M> pool;
    int root;
    std::int64_t n;
    std::uint64_t size;
};
