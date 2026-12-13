#pragma once
#include <algorithm>
#include <cstdint>
#include <numeric>
#include <utility>
#include <vector>
#include "data_structure/fenwick_tree.hpp"

/// @brief 転倒数
/// @details 比較には `<` だけを使う。
/// @param v 対象の列
/// @return `i < j` かつ `v[i] > v[j]` となる添字対の個数
/// @complexity 要素数を $n$ として $O(n\log n)$。既に整列済みに近い列ほど速い
template <class T>
std::int64_t inversion_number(const std::vector<T> &v) {
    // 幅を倍にしていくマージソートで、右の山の要素を先に出すたびに左の山の残り個数を足す
    int n = v.size();
    std::vector<T> a(v), buf(v);
    std::int64_t res = 0;
    for (int w = 1; w < n; w <<= 1) {
        for (int l = 0; l < n; l += 2 * w) {
            int m = std::min(l + w, n), r = std::min(l + 2 * w, n);
            if (m == r || !(a[m] < a[m - 1])) {
                // 既に左の山 ≦ 右の山の順に並んでいる
                std::copy(a.begin() + l, a.begin() + r, buf.begin() + l);
                continue;
            }
            if (a[r - 1] < a[l]) {
                // 右の山が全て左の山より小さい
                res += std::int64_t(m - l) * (r - m);
                std::copy(a.begin() + m, a.begin() + r, buf.begin() + l);
                std::copy(a.begin() + l, a.begin() + m, buf.begin() + l + (r - m));
                continue;
            }
            int i = l, j = m, o = l;
            while (i < m && j < r) {
                if (a[j] < a[i]) res += m - i, buf[o++] = a[j++];
                else buf[o++] = a[i++];
            }
            while (i < m) buf[o++] = a[i++];
            while (j < r) buf[o++] = a[j++];
        }
        std::swap(a, buf);
    }
    return res;
}

/// @brief 順列の転倒数
/// @details 座標圧縮を省くので `inversion_number` より定数倍が軽い。
/// @param v 0 以上 n 未満の整数の順列
/// @pre `v` は 0 以上 n 未満の整数の順列
/// @return `i < j` かつ `v[i] > v[j]` となる添字対の個数
/// @complexity 要素数を $n$ として $O(n\log n)$
template <class T>
std::int64_t inversion_number_of_permutation(const std::vector<T> &v) {
    if (v.empty()) return 0;
    int n = v.size();
    FenwickTree<int> ft(n);
    std::int64_t res = 0;
    for (int i = n - 1; i >= 0; --i) {
        res += ft.sum(v[i]);
        ft.add(v[i], 1);
    }
    return res;
}

/// @brief 隣接スワップの最小回数
/// @param a 変換元の列
/// @param b 変換先の列
/// @return 隣接要素の交換で `a` を `b` にする最小回数。多重集合として一致しなければ -1
/// @complexity 要素数を $n$ として $O(n\log n)$
template <class T>
std::int64_t adjacent_swap_distance(const std::vector<T> &a, const std::vector<T> &b) {
    if (a.size() != b.size()) return -1;
    int n = a.size();
    std::vector<int> order_a(n), order_b(n);
    std::iota(order_a.begin(), order_a.end(), 0);
    std::iota(order_b.begin(), order_b.end(), 0);
    std::stable_sort(order_a.begin(), order_a.end(), [&a](int x, int y) { return a[x] < a[y]; });
    std::stable_sort(order_b.begin(), order_b.end(), [&b](int x, int y) { return b[x] < b[y]; });
    std::vector<int> perm(n);
    for (int i = 0; i < n; ++i) {
        if (a[order_a[i]] != b[order_b[i]]) return -1;
        perm[order_a[i]] = order_b[i];
    }
    return inversion_number_of_permutation(perm);
}
