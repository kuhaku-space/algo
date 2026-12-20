#pragma once
#include <algorithm>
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

/// @brief 動的セグメント木
/// @complexity 点更新・区間積は領域長を $n$ として $O(\log n)$
template <monoid_type M>
struct DynamicSegmentTree {
  private:
    using T = typename M::value_type;

    struct Node {
        std::int64_t index;
        int left, right;
        T value, product;

        constexpr Node() = default;
        constexpr Node(std::int64_t _index, T _value)
            : index(_index), left(-1), right(-1), value(_value), product(_value) {}
    };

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
    DynamicSegmentTree(std::int64_t _n) : data(), n(_n) {}

    /// @brief k番目の値を返す
    /// @complexity $O(\log n)$
    T operator[](std::int64_t k) const {
        assert(0 <= k && k < n);
        if (data.empty()) return M::id();
        int idx = 0;
        std::int64_t l = 0, r = n;
        while (idx != -1) {
            if (k == data[idx].index) return data[idx].value;
            std::int64_t m = (l + r) >> 1;
            if (k < m) r = m, idx = data[idx].left;
            else l = m, idx = data[idx].right;
        }
        return M::id();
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
        if (data.empty()) {
            data.emplace_back(k, val);
            return;
        }
        int idx = 0;
        std::vector<int> nodes;
        std::int64_t l = 0, r = n;
        while (true) {
            nodes.emplace_back(idx);
            if (k == data[idx].index) {
                data[idx].value = val;
                break;
            }
            std::int64_t m = (l + r) >> 1;
            if (k < m) {
                if (data[idx].index < k) std::swap(k, data[idx].index), std::swap(val, data[idx].value);
                if (data[idx].left == -1) {
                    data[idx].left = data.size();
                    data.emplace_back(k, val);
                    break;
                }
                r = m, idx = data[idx].left;
            } else {
                if (k < data[idx].index) std::swap(k, data[idx].index), std::swap(val, data[idx].value);
                if (data[idx].right == -1) {
                    data[idx].right = data.size();
                    data.emplace_back(k, val);
                    break;
                }
                l = m, idx = data[idx].right;
            }
        }

        std::reverse(nodes.begin(), nodes.end());
        for (auto idx : nodes) {
            data[idx].product =
                M::op(M::op(data[idx].left != -1 ? data[data[idx].left].product : M::id(), data[idx].value),
                      data[idx].right != -1 ? data[data[idx].right].product : M::id());
        }
    }

    /// @brief k番目を単位元へ戻す
    /// @complexity $O(\log n)$
    void reset(std::int64_t k) { set(k, M::id()); }

    /// @brief 全要素の積を返す
    /// @complexity $O(1)$
    T all_prod() const { return !data.empty() ? data.front().product : M::id(); }

    /// @brief 半開区間[a,b)の積を返す
    /// @complexity $O(\log n)$
    T prod(std::int64_t a, std::int64_t b) const {
        assert(0 <= a && a <= n);
        assert(0 <= b && b <= n);
        if (data.empty()) return M::id();
        return prod(a, b, 0, 0, n);
    }

  private:
    std::vector<Node> data;
    std::int64_t n;

    T prod(std::int64_t a, std::int64_t b, int idx, std::int64_t l, std::int64_t r) const {
        if (idx == -1 || r <= a || b <= l) return M::id();
        if (a <= l && r <= b) return data[idx].product;

        return M::op(M::op(prod(a, b, data[idx].left, l, (l + r) >> 1),
                           a <= data[idx].index && data[idx].index < b ? data[idx].value : M::id()),
                     prod(a, b, data[idx].right, (l + r) >> 1, r));
    }
};
