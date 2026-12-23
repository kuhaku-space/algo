#pragma once
#include <algorithm>
#include <iostream>
#include <iterator>
#include <vector>
#include "geometry/geometry.hpp"

/// @brief 二次元点集合の凸包を構築する
/// @details monotone chain により、辞書順最小の点から反時計回りに凸包上の点を返す。
/// 辺上にある点（内角 $180^\circ$ の点）も含め、重複した点は 1 つにまとめる。
/// 全点が一直線上にあるときは、異なる点を辞書順に並べて返す。
/// @tparam T 座標の型
/// @param ps 点集合
/// @return 凸包上の点列
/// @complexity 点数を $n$ として $O(n\log n)$
template <class T>
Points<T> convex_hull(Points<T> ps) {
    std::sort(std::begin(ps), std::end(ps));
    ps.erase(std::unique(std::begin(ps), std::end(ps)), std::end(ps));
    int n = ps.size(), k = 0;
    if (n <= 2) return ps;
    // 全点が一直線上だと上側の走査が下側の点をなぞり返して重複するため、先に返す
    if (std::ranges::all_of(ps, [&](const Point<T> &p) { return cross(ps[n - 1] - ps[0], p - ps[0]) == 0; })) {
        return ps;
    }
    Points<T> res(n << 1);
    for (int i = 0; i < n; ++i) {
        while (k > 1 && cross(ps[i] - res[k - 1], res[k - 2] - res[k - 1]) < 0) --k;
        res[k++] = ps[i];
    }
    for (int i = n - 2, t = k; i >= 0; --i) {
        while (k > t && cross(ps[i] - res[k - 1], res[k - 2] - res[k - 1]) < 0) --k;
        res[k++] = ps[i];
    }
    res.resize(k - 1);
    return res;
}
