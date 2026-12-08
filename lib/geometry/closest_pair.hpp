#pragma once
#include <algorithm>
#include <cassert>
#include <numeric>
#include <type_traits>
#include <utility>
#include <vector>
#include "geometry/geometry.hpp"

/// @file
/// @brief 二次元点集合の最近点対 (Closest Pair of Points)

/// @brief 点集合 `ps` における最近点対の添字ペア `(i, j)`（`i != j`）を返す
/// @pre `ps.size() >= 2`
/// @complexity 点数を $n$ として $O(n\log n)$
template <class T>
std::pair<int, int> closest_pair(const Points<T> &ps) {
    int n = ps.size();
    assert(n >= 2);
    using Dist2 = std::conditional_t<std::is_integral_v<T>, __int128, T>;
    struct Item {
        Point<T> p;
        int id;
    };
    std::vector<Item> a(n), tmp(n);
    for (int i = 0; i < n; ++i) a[i] = {ps[i], i};
    std::sort(a.begin(), a.end(), [](const Item &l, const Item &r) { return l.p < r.p; });

    auto sq = [](Dist2 v) -> Dist2 { return v * v; };
    auto dist2 = [&](const Point<T> &u, const Point<T> &v) -> Dist2 {
        return sq(static_cast<Dist2>(u.x) - v.x) + sq(static_cast<Dist2>(u.y) - v.y);
    };

    Dist2 best = dist2(a[0].p, a[1].p);
    std::pair<int, int> ans = {a[0].id, a[1].id};
    std::vector<Item> strip;

    auto rec = [&](auto &self, int l, int r) -> void {
        if (r - l <= 1) return;
        int m = (l + r) >> 1;
        T xm = a[m].p.x;
        self(self, l, m);
        self(self, m, r);
        std::merge(a.begin() + l, a.begin() + m, a.begin() + m, a.begin() + r, tmp.begin(),
                   [](const Item &u, const Item &v) { return u.p.y < v.p.y; });
        std::copy(tmp.begin(), tmp.begin() + (r - l), a.begin() + l);

        strip.clear();
        for (int i = l; i < r; ++i) {
            if (sq(static_cast<Dist2>(a[i].p.x) - xm) >= best) continue;
            for (int j = (int)strip.size() - 1; j >= 0; --j) {
                if (sq(static_cast<Dist2>(a[i].p.y) - strip[j].p.y) >= best) break;
                Dist2 d = dist2(a[i].p, strip[j].p);
                if (d < best) {
                    best = d;
                    ans = {a[i].id, strip[j].id};
                }
            }
            strip.push_back(a[i]);
        }
    };
    rec(rec, 0, n);
    return ans;
}
