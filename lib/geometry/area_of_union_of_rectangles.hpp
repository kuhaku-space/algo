#pragma once
#include <bit>
#include <cstdint>
#include <type_traits>
#include <vector>
#include "data_structure/coordinate_compression.hpp"

/// @file
/// @brief 軸平行長方形の和集合の面積 (Area of Union of Rectangles)

/// @brief 軸に平行な閉長方形 $[x_l, x_r] \times [y_l, y_r]$
/// @complexity 各構築・参照は $O(1)$
template <class T>
struct Rectangle {
    /// @brief 左端・下端・右端・上端の座標
    /// @complexity $O(1)$ で参照可能
    T xl, yl, xr, yr;

    /// @brief 既定値で長方形を作る
    /// @complexity $O(1)$
    constexpr Rectangle() : xl(), yl(), xr(), yr() {}
    /// @brief 座標 `(_xl, _yl, _xr, _yr)` の長方形を作る
    /// @complexity $O(1)$
    constexpr Rectangle(T _xl, T _yl, T _xr, T _yr) : xl(_xl), yl(_yl), xr(_xr), yr(_yr) {}
};

/// @brief 長方形集合 `rects` の和集合の面積を返す
/// @complexity 長方形数を $n$ として $O(n\log n)$
template <class T>
auto area_of_union_of_rectangles(const std::vector<Rectangle<T>> &rects) {
    using Area = std::conditional_t<std::is_integral_v<T>, std::int64_t, T>;
    // ys[2k]・ys[2k+1] は k 番目の長方形の下端・上端。xs の添字も同じ並びで、偶数が左端（追加）、奇数が右端（削除）
    std::vector<T> xs, ys;
    xs.reserve(rects.size() * 2);
    ys.reserve(rects.size() * 2);
    for (const auto &r : rects) {
        if (r.xl >= r.xr || r.yl >= r.yr) continue;
        xs.push_back(r.xl);
        xs.push_back(r.xr);
        ys.push_back(r.yl);
        ys.push_back(r.yr);
    }
    if (xs.empty()) return Area(0);

    const int k = xs.size();
    std::vector<int> rank(k);
    std::vector<T> cy;  // y 座標を昇順に重複なく並べたもの
    for (const auto &[y, i] : internal::sort_with_index(ys)) {
        if (cy.empty() || cy.back() < y) cy.push_back(y);
        rank[i] = int(cy.size()) - 1;
    }

    // 長方形は追加したときと同じ区間で削除するので、覆う回数をノードに置いたまま子へ伝播しなくてよい
    struct Node {
        int cnt = 0;       // このノードの区間全体を覆う回数（祖先に置いた分は含まない）
        Area width = 0;    // 区間の幅
        Area covered = 0;  // 子孫までで覆われている幅
    };
    const int m = int(cy.size()) - 1, size = std::bit_ceil<unsigned>(m);
    std::vector<Node> seg(2 * size);
    for (int i = 0; i < m; ++i) seg[size + i].width = static_cast<Area>(cy[i + 1] - cy[i]);
    for (int i = size - 1; i >= 1; --i) seg[i].width = seg[2 * i].width + seg[2 * i + 1].width;
    auto update = [&](int i) {
        Node &node = seg[i];
        if (node.cnt > 0) node.covered = node.width;
        else node.covered = i < size ? seg[2 * i].covered + seg[2 * i + 1].covered : Area(0);
    };
    auto apply = [&](int l, int r, int d) {
        l += size, r += size;
        int a = l, b = r - 1;  // 両端の葉。祖先は区間の端の経路にしかない
        for (; l < r; l >>= 1, r >>= 1) {
            if (l & 1) seg[l].cnt += d, update(l), ++l;
            if (r & 1) --r, seg[r].cnt += d, update(r);
        }
        for (a >>= 1, b >>= 1; a != b; a >>= 1, b >>= 1) update(a), update(b);
        for (; a; a >>= 1) update(a);
    };

    Area ans = 0;
    T prev_x = T();
    for (const auto &[x, i] : internal::sort_with_index(xs)) {
        // 最初は covered が 0 なので prev_x の値によらない
        if (seg[1].covered != Area(0)) ans += seg[1].covered * static_cast<Area>(x - prev_x);
        prev_x = x;
        apply(rank[i & ~1], rank[i | 1], i & 1 ? -1 : 1);
    }
    return ans;
}
