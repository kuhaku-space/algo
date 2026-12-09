#pragma once
#include <algorithm>
#include <cmath>
#include <concepts>
#include <deque>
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
/// @details 連続する 3 頂点の回転方向に時計回りと反時計回りの両方が現れないときに true を返す（内角 $180^\circ$
/// や退化多角形も許容する）。
/// @complexity 頂点数を $n$ として $O(n)$
template <class T>
bool is_convex(const Polygon<T> &poly) {
    int n = poly.size();
    if (n < 3) return false;
    bool has_ccw = false, has_cw = false;
    for (int i = 0; i < n; ++i) {
        int d = ccw(poly[i], poly[(i + 1) % n], poly[(i + 2) % n]);
        if (d == 1) has_ccw = true;
        else if (d == -1) has_cw = true;
        if (has_ccw && has_cw) return false;
    }
    return true;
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
/// @pre `T` は浮動小数点数型で、`poly` は反時計回りの凸多角形、`l.a != l.b` であること。
/// @complexity 頂点数を $n$ として $O(n)$
template <std::floating_point T>
Polygon<T> convex_cut(const Polygon<T> &poly, const Line<T> &l) {
    constexpr T eps = geometry_eps<T>;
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

/// @brief 点 `p` が凸多角形 `poly` に含まれるかを二分探索で判定する
/// @pre `poly` は反時計回りの凸多角形であること。
/// @return 内部なら `2`、辺上なら `1`、外部なら `0`
/// @complexity 頂点数を $n$ として $O(\log n)$
template <class T>
int convex_contains(const Polygon<T> &poly, const Point<T> &p) {
    constexpr T eps = geometry_eps<T>;
    int n = poly.size();
    if (n == 0) return 0;
    if (n == 1) return eq(poly[0], p) ? 1 : 0;
    if (n == 2) return intersect(Segment<T>(poly[0], poly[1]), p) ? 1 : 0;
    const Point<T> &o = poly[0];
    Point<T> v1 = poly[1] - o, vn = poly[n - 1] - o, vp = p - o;
    T c1 = cross(v1, vp), cn = cross(vn, vp);
    if (c1 < -eps || cn > eps) return 0;
    // 頂点 poly[m] が o から見て v と同じ向きの半直線上にあるか
    auto on_ray = [&](const Point<T> &v, int m) {
        Point<T> w = poly[m] - o;
        return std::abs(cross(v, w)) <= eps && dot(v, w) > 0;
    };
    // 辺 o -> poly[1] を含む直線は支持直線なので、その上の点は境界上か外部にある。
    // poly[0] の内角が 180° のときは辺 poly[n-1] -> o も同じ直線に乗るので、向きで区別する。
    if (std::abs(c1) <= eps && dot(v1, vp) >= 0) {
        // 半直線 o -> poly[1] 上に並ぶ頂点の最後を探す
        int lo = 1, hi = n;
        while (hi - lo > 1) {
            int m = (lo + hi) >> 1;
            if (on_ray(v1, m)) lo = m;
            else hi = m;
        }
        return intersect(Segment<T>(o, poly[lo]), p) ? 1 : 0;
    }
    if (std::abs(cn) <= eps && dot(vn, vp) >= 0) {
        // 半直線 o -> poly[n-1] 上に並ぶ頂点の最初を探す
        int lo = 0, hi = n - 1;
        while (hi - lo > 1) {
            int m = (lo + hi) >> 1;
            if (on_ray(vn, m)) hi = m;
            else lo = m;
        }
        return intersect(Segment<T>(o, poly[hi]), p) ? 1 : 0;
    }
    if (std::abs(c1) <= eps || std::abs(cn) <= eps) return 0;
    int l = 1, r = n - 1;
    while (r - l > 1) {
        int m = (l + r) >> 1;
        if (cross(poly[m] - o, vp) >= 0) l = m;
        else r = m;
    }
    T c = cross(poly[l + 1] - poly[l], p - poly[l]);
    if (c < -eps) return 0;
    if (std::abs(c) <= eps) return 1;
    return 2;
}

/// @brief 半平面集合 `lines`（各有向直線の左側）の共通部分となる凸多角形を返す
/// @details 頂点は反時計回りに並ぶ。共通部分が空または非有界なら空の `Polygon` を返す。
/// 共通部分が面積 0 に退化したときは、空か面積 0 の点列を返す。
/// @pre `T` は浮動小数点数型であること。
/// @complexity 半平面数を $n$ として $O(n\log n)$
template <std::floating_point T>
Polygon<T> half_plane_intersection(std::vector<Line<T>> lines) {
    constexpr T eps = std::is_same_v<T, long double> ? T(1e-12L) : T(1e-10);
    std::sort(lines.begin(), lines.end(), [](const Line<T> &lhs, const Line<T> &rhs) {
        Point<T> d1 = lhs.b - lhs.a, d2 = rhs.b - rhs.a;
        if (ArgCmp{}(d1, d2)) return true;
        if (ArgCmp{}(d2, d1)) return false;
        return cross(d1, rhs.a - lhs.a) > 0;
    });
    std::vector<Line<T>> uniq;
    uniq.reserve(lines.size());
    for (const auto &l : lines) {
        Point<T> d = l.b - l.a;
        if (uniq.empty()) {
            uniq.push_back(l);
            continue;
        }
        Point<T> pd = uniq.back().b - uniq.back().a;
        if (std::abs(cross(pd, d)) <= eps * abs(pd) * abs(d) && dot(pd, d) > 0) {
            if (cross(pd, l.a - uniq.back().a) > 0) uniq.back() = l;
        } else {
            uniq.push_back(l);
        }
    }
    auto on_right = [&](const Line<T> &l, const Point<T> &p) {
        return cross(l.b - l.a, p - l.a) < -eps * abs(l.b - l.a);
    };
    // a の方向から b の方向へ反時計回りに測った角度が (0, π) に入るなら true
    auto turns_left = [&](const Line<T> &a, const Line<T> &b) {
        Point<T> da = a.b - a.a, db = b.b - b.a;
        return cross(da, db) > eps * abs(da) * abs(db);
    };
    auto inter = [](const Line<T> &a, const Line<T> &b) {
        T d = cross(b.b - b.a, b.b - a.a);
        T e = cross(b.b - b.a, a.b - a.a);
        return a.a + (a.b - a.a) * d / e;
    };
    // 偏角順に隣り合う方向の間に π 以上の隙間があると、共通部分は空か非有界になる
    int k = uniq.size();
    if (k < 3) return {};
    for (int i = 0; i < k; ++i) {
        if (!turns_left(uniq[i], uniq[(i + 1) % k])) return {};
    }
    // 以降、deque 内で隣り合う直線は常に turns_left を満たすので交点が定まる
    std::deque<Line<T>> dq;
    for (const auto &l : uniq) {
        while (dq.size() >= 2 && on_right(l, inter(dq[dq.size() - 2], dq.back()))) dq.pop_back();
        while (dq.size() >= 2 && on_right(l, inter(dq[0], dq[1]))) dq.pop_front();
        if (!dq.empty() && !turns_left(dq.back(), l)) return {};
        dq.push_back(l);
    }
    while (dq.size() >= 3 && on_right(dq[0], inter(dq[dq.size() - 2], dq.back()))) dq.pop_back();
    while (dq.size() >= 3 && on_right(dq.back(), inter(dq[0], dq[1]))) dq.pop_front();
    int m = dq.size();
    if (m < 3 || !turns_left(dq.back(), dq[0])) return {};
    Polygon<T> res;
    res.reserve(m);
    for (int i = 0; i < m; ++i) res.push_back(inter(dq[i], dq[(i + 1) % m]));
    return res;
}
