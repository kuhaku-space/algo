#pragma once
#include <algorithm>
#include <cstdint>
#include <vector>
#include "data_structure/coordinate_compression.hpp"
#include "data_structure/fenwick_tree.hpp"
#include "geometry/geometry.hpp"

/// @file
/// @brief 軸平行線分集合の交差判定・交点数え上げ (Manhattan Geometry)

/// @brief 軸に平行な線分集合 `segs` の交差の個数を返す
/// @pre 各線分は $x$ 軸または $y$ 軸に平行であること。
/// @complexity 線分数を $n$ として $O(n\log n)$
template <class T>
std::int64_t count_manhattan_intersections(const std::vector<Segment<T>> &segs) {
    enum { add, query, del };  // 同じ y では追加・問い合わせ・削除の順に処理する
    struct Event {
        T y;
        int type;
        T xl, xr;
        bool operator<(const Event &rhs) const { return y != rhs.y ? y < rhs.y : type < rhs.type; }
    };
    std::vector<T> xs;
    xs.reserve(segs.size() * 2);
    std::vector<Event> events;
    events.reserve(segs.size() * 2);
    for (const auto &s : segs) {
        T x1 = std::min(s.a.x, s.b.x), x2 = std::max(s.a.x, s.b.x);
        T y1 = std::min(s.a.y, s.b.y), y2 = std::max(s.a.y, s.b.y);
        xs.push_back(x1);
        xs.push_back(x2);
        if (y1 == y2) {
            events.push_back({y1, query, x1, x2});
        } else {
            events.push_back({y1, add, x1, x1});
            events.push_back({y2, del, x1, x1});
        }
    }
    CoordinateCompression<T> cc(xs);
    std::sort(events.begin(), events.end());
    FenwickTree<int> bit(cc.size());
    std::int64_t ans = 0;
    for (const auto &e : events) {
        if (e.type == add) {
            bit.add(cc.get(e.xl), 1);
        } else if (e.type == del) {
            bit.add(cc.get(e.xl), -1);
        } else {
            ans += bit.sum(cc.get(e.xl), cc.get(e.xr) + 1);
        }
    }
    return ans;
}
