#pragma once
#include <algorithm>
#include <cmath>
#include <type_traits>
#include <utility>
#include <vector>
#include "geometry/geometry.hpp"

/// @file
/// @brief 二次元多角形の演算（面積・凸性判定・点包含・直径・凸包切断）

/// @brief 二次元多角形（頂点列）
/// @complexity 型エイリアスのため実行時コストなし
template <class T>
using Polygon = std::vector<Point<T>>;

/// @brief 多角形 `poly` の符号付き面積の 2 倍を返す
/// @details 反時計回りで正、時計回りで負になる。
/// @complexity 頂点数を $n$ として $O(n)$
template <class T>
T signed_area2(const Polygon<T> &poly) {
    int n = poly.size();
    T res = 0;
    for (int i = 0; i < n; ++i) res += cross(poly[i], poly[(i + 1) % n]);
    return res;
}

/// @brief 多角形 `poly` の面積の 2 倍を返す
/// @complexity 頂点数を $n$ として $O(n)$
template <class T>
T area2(const Polygon<T> &poly) {
    return std::abs(signed_area2(poly));
}

/// @brief 多角形 `poly` の面積を返す
/// @complexity 頂点数を $n$ として $O(n)$
template <class T>
auto area(const Polygon<T> &poly) {
    using R = std::conditional_t<std::is_floating_point_v<T>, T, double>;
    return static_cast<R>(area2(poly)) / 2;
}

/// @brief 多角形 `poly` が凸多角形なら true を返す
/// @details 内角が $180^\circ$ の頂点は許容し、折り返しは非凸とみなす。
/// @complexity 頂点数を $n$ として $O(n)$
template <class T>
bool is_convex(const Polygon<T> &poly) {
    int n = poly.size();
    if (n < 3) return false;
    bool has_ccw = false, has_cw = false;
    for (int i = 0; i < n; ++i) {
        int d = ccw(poly[i], poly[(i + 1) % n], poly[(i + 2) % n]);
        if (d == 0 || d == 2) return false;
        if (d == 1) has_ccw = true;
        else if (d == -1) has_cw = true;
    }
    return has_ccw != has_cw;
}

/// @brief 点 `p` が多角形 `poly` に含まれるかを判定する
/// @return 内部なら `2`、辺上なら `1`、外部なら `0`
/// @complexity 頂点数を $n$ として $O(n)$
template <class T>
int contains(const Polygon<T> &poly, const Point<T> &p) {
    int n = poly.size();
    bool in = false;
    for (int i = 0; i < n; ++i) {
        Point<T> a = poly[i], b = poly[(i + 1) % n];
        if (ccw(a, b, p) == 0) return 1;
        Point<T> u = a - p, v = b - p;
        if (u.y > v.y) std::swap(u, v);
        if (u.y <= 0 && 0 < v.y && cross(u, v) > 0) in = !in;
    }
    return in ? 2 : 0;
}

/// @brief 凸多角形 `poly` の直径（最遠頂点対の距離）を返す
/// @pre `poly` は反時計回りの凸多角形であること。
/// @complexity 頂点数を $n$ として $O(n)$
template <class T>
auto convex_diameter(const Polygon<T> &poly) {
    using R = std::conditional_t<std::is_floating_point_v<T>, T, double>;
    int n = poly.size();
    if (n <= 1) return static_cast<R>(0);
    if (n == 2) return static_cast<R>(abs(poly[0] - poly[1]));
    int is = 0, js = 0;
    for (int i = 1; i < n; ++i) {
        if (poly[i] < poly[is]) is = i;
        if (poly[js] < poly[i]) js = i;
    }
    int i = is, j = js;
    T res = 0;
    do {
        res = std::max(res, norm(poly[i] - poly[j]));
        int ni = (i + 1) % n, nj = (j + 1) % n;
        if (cross(poly[ni] - poly[i], poly[nj] - poly[j]) >= 0) j = nj;
        else i = ni;
    } while (i != is || j != js);
    return std::sqrt(static_cast<R>(res));
}

/// @brief 凸多角形 `poly` を直線 `l` の左側で切断した多角形を返す
/// @pre `poly` は反時計回りの凸多角形で、`l.a != l.b` であること。
/// @complexity 頂点数を $n$ として $O(n)$
template <class T>
Polygon<T> convex_cut(const Polygon<T> &poly, const Line<T> &l) {
    constexpr double eps = 1e-7;
    int n = poly.size();
    Polygon<T> res;
    for (int i = 0; i < n; ++i) {
        const Point<T> &u = poly[i], &v = poly[(i + 1) % n];
        T c1 = cross(l.b - l.a, u - l.a);
        T c2 = cross(l.b - l.a, v - l.a);
        if (c1 >= -eps) res.push_back(u);
        if ((c1 > eps && c2 < -eps) || (c1 < -eps && c2 > eps)) res.push_back(cross_point(l, Line<T>(u, v)));
    }
    return res;
}
