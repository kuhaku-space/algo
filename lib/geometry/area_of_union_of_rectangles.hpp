#pragma once
#include <algorithm>
#include <cstdint>
#include <type_traits>
#include <utility>
#include <vector>
#include "algebra/monoid.hpp"
#include "data_structure/coordinate_compression.hpp"
#include "data_structure/lazy_segment_tree.hpp"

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

namespace internal {
namespace rect_union {

template <class Len>
struct MinCount {
    int mn;
    Len len;
};

template <class Len>
struct MinCountMonoid {
    using value_type = MinCount<Len>;
    static constexpr value_type id() noexcept { return {1000000000, Len(0)}; }
    static constexpr value_type op(const value_type &l, const value_type &r) noexcept {
        if (l.mn < r.mn) return l;
        if (r.mn < l.mn) return r;
        return {l.mn, l.len + r.len};
    }
};

struct AddMinCount {
    using value_type = int;
    static constexpr int id() noexcept { return 0; }
    static constexpr int op(const int &l, const int &r) noexcept { return l + r; }
    template <class Len>
    static constexpr MinCount<Len> f(const int &d, const MinCount<Len> &x) noexcept {
        return {x.mn + d, x.len};
    }
};

}  // namespace rect_union
}  // namespace internal

/// @brief 長方形集合 `rects` の和集合の面積を返す
/// @complexity 長方形数を $n$ として $O(n\log n)$
template <class T>
auto area_of_union_of_rectangles(const std::vector<Rectangle<T>> &rects) {
    using Area = std::conditional_t<std::is_integral_v<T>, std::int64_t, T>;
    if (rects.empty()) return Area(0);
    std::vector<T> ys;
    ys.reserve(rects.size() * 2);
    struct Event {
        T x;
        int d;
        T yl, yr;
        bool operator<(const Event &rhs) const { return x < rhs.x; }
    };
    std::vector<Event> events;
    events.reserve(rects.size() * 2);
    for (const auto &r : rects) {
        if (r.xl >= r.xr || r.yl >= r.yr) continue;
        ys.push_back(r.yl);
        ys.push_back(r.yr);
        events.push_back({r.xl, 1, r.yl, r.yr});
        events.push_back({r.xr, -1, r.yl, r.yr});
    }
    if (events.empty()) return Area(0);
    CoordinateCompression<T> cy(ys);
    int m = cy.size() - 1;
    if (m <= 0) return Area(0);
    std::vector<internal::rect_union::MinCount<Area>> init(m);
    for (int i = 0; i < m; ++i) init[i] = {0, static_cast<Area>(cy[i + 1] - cy[i])};
    LazySegmentTree<internal::rect_union::MinCountMonoid<Area>, internal::rect_union::AddMinCount> seg(init);
    std::sort(events.begin(), events.end());
    Area total_y = static_cast<Area>(cy.back() - cy.front());
    Area ans = 0;
    T prev_x = events[0].x;
    for (int i = 0, k = events.size(); i < k;) {
        T cur_x = events[i].x;
        if (cur_x != prev_x) {
            auto prod = seg.all_prod();
            Area covered = total_y - (prod.mn == 0 ? prod.len : Area(0));
            ans += covered * static_cast<Area>(cur_x - prev_x);
            prev_x = cur_x;
        }
        while (i < k && events[i].x == cur_x) {
            seg.apply(cy.get(events[i].yl), cy.get(events[i].yr), events[i].d);
            ++i;
        }
    }
    return ans;
}
