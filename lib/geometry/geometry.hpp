#pragma once
#include <algorithm>
#include <cmath>
#include <concepts>
#include <iostream>
#include <random>
#include <type_traits>
#include <utility>
#include <vector>

/// @brief 幾何の判定に使う許容誤差
/// @details `long double` は $10^{-11}$、そのほかの浮動小数点数型は $10^{-7}$、整数型は $0$（厳密に判定する）。
/// 座標の大きさによらない絶対誤差として使う。`half_plane_intersection` と `min_ball` は
/// 入力の大きさに合わせて別の許容誤差を使う。
/// @complexity 変数テンプレートのため呼び出しコストなし
template <class T>
constexpr T geometry_eps = std::is_same_v<T, long double> ? T(1e-11L)
                           : std::is_floating_point_v<T>  ? T(1e-7)
                                                          : T(0);

/// @brief 座標型 `T` で距離などを表す実数型（浮動小数点数型ならそのまま、整数型なら `double`）
/// @complexity 型エイリアスのため実行時コストなし
template <class T>
using GeometryReal = std::conditional_t<std::is_floating_point_v<T>, T, double>;

/// @brief `a` と `b` の差の絶対値が `geometry_eps` 以下なら true を返す
/// @details 点どうしなら距離で比べる。
/// @complexity $O(1)$
template <class T, class U>
constexpr bool eq(T a, U b) {
    using std::abs;
    auto d = abs(a - b);
    return d <= geometry_eps<decltype(d)>;
}

/// @brief 二次元幾何の点・直線・線分・円と基本演算
/// @details `Point<T>` を中心に内積、外積、位置関係、交点、射影、回転、接線などを提供する。
/// @complexity 基本演算は $O(1)$。`min_ball` は点数を $n$ として期待 $O(n)$
template <class T>
struct Point {
    /// @brief x 座標と y 座標
    /// @complexity $O(1)$ で参照可能
    T x, y;
    /// @brief 原点を作る
    /// @complexity $O(1)$
    constexpr Point() : x(), y() {}
    /// @brief 座標 `(_x, _y)` の点を作る
    /// @complexity $O(1)$
    constexpr Point(T _x, T _y = T()) : x(_x), y(_y) {}

    /// @brief ベクトル `rhs` を加算する
    /// @complexity $O(1)$
    constexpr Point &operator+=(const Point &rhs) {
        this->x += rhs.x, this->y += rhs.y;
        return *this;
    }
    /// @brief ベクトル `rhs` を減算する
    /// @complexity $O(1)$
    constexpr Point &operator-=(const Point &rhs) {
        this->x -= rhs.x, this->y -= rhs.y;
        return *this;
    }
    /// @brief 各座標をスカラー `rhs` 倍する
    /// @complexity $O(1)$
    constexpr Point &operator*=(T rhs) {
        this->x *= rhs, this->y *= rhs;
        return *this;
    }
    /// @brief 各座標をスカラー `rhs` で割る
    /// @complexity $O(1)$
    constexpr Point &operator/=(T rhs) {
        this->x /= rhs, this->y /= rhs;
        return *this;
    }
    /// @brief 自身をそのまま返す
    /// @complexity $O(1)$
    constexpr Point operator+() const { return *this; }
    /// @brief 各座標の符号を反転したベクトルを返す
    /// @complexity $O(1)$
    constexpr Point operator-() const { return Point(-this->x, -this->y); }
    /// @brief ベクトル和を返す
    /// @complexity $O(1)$
    constexpr Point operator+(const Point &rhs) const { return Point(*this) += rhs; }
    /// @brief ベクトル差を返す
    /// @complexity $O(1)$
    constexpr Point operator-(const Point &rhs) const { return Point(*this) -= rhs; }
    /// @brief スカラー倍を返す
    /// @complexity $O(1)$
    constexpr Point operator*(T rhs) const { return Point(*this) *= rhs; }
    /// @brief スカラー除算を返す
    /// @complexity $O(1)$
    constexpr Point operator/(T rhs) const { return Point(*this) /= rhs; }
    /// @brief 座標が完全一致するなら true を返す
    /// @complexity $O(1)$
    constexpr bool operator==(const Point &rhs) const { return this->x == rhs.x && this->y == rhs.y; }
    /// @brief 座標が一致しないなら true を返す
    /// @complexity $O(1)$
    constexpr bool operator!=(const Point &rhs) const { return !(*this == rhs); }
    /// @brief x 座標優先の辞書順比較を行う
    /// @complexity $O(1)$
    constexpr bool operator<(const Point &rhs) const { return this->x != rhs.x ? this->x < rhs.x : this->y < rhs.y; }

    /// @brief 原点からの距離の二乗を返す
    /// @complexity $O(1)$
    constexpr T norm() const { return this->x * this->x + this->y * this->y; }
    /// @brief 原点からの距離を返す
    /// @complexity $O(1)$
    GeometryReal<T> abs() const { return std::sqrt(static_cast<GeometryReal<T>>(this->norm())); }
    /// @brief `p` との内積を返す
    /// @complexity $O(1)$
    constexpr T dot(const Point<T> &p) const { return this->x * p.x + this->y * p.y; }
    /// @brief `p` との外積を返す
    /// @complexity $O(1)$
    constexpr T cross(const Point<T> &p) const { return this->x * p.y - this->y * p.x; }

    /// @brief 入力ストリームから x 座標と y 座標を読み込む
    /// @complexity $O(1)$
    friend std::istream &operator>>(std::istream &is, Point<T> &rhs) {
        T x, y;
        is >> x >> y;
        rhs = Point<T>(x, y);
        return (is);
    }
    /// @brief x 座標と y 座標を空白区切りで出力する
    /// @complexity $O(1)$
    friend std::ostream &operator<<(std::ostream &os, const Point<T> &rhs) { return os << rhs.x << ' ' << rhs.y; }
};

/// @brief 二次元の点列
/// @complexity 型エイリアスのため実行時コストなし
template <class T>
using Points = std::vector<Point<T>>;

/// @brief 点 `p` の原点からの距離の二乗を返す
/// @complexity $O(1)$
template <class T>
constexpr T norm(Point<T> p) {
    return p.x * p.x + p.y * p.y;
}
/// @brief 点 `p` の原点からの距離を返す
/// @complexity $O(1)$
template <class T>
GeometryReal<T> abs(Point<T> p) {
    return std::sqrt(static_cast<GeometryReal<T>>(norm(p)));
}
/// @brief ベクトル `a`, `b` の内積を返す
/// @complexity $O(1)$
template <class T>
constexpr T dot(Point<T> a, Point<T> b) {
    return a.x * b.x + a.y * b.y;
}
/// @brief ベクトル `a`, `b` の外積を返す
/// @complexity $O(1)$
template <class T>
constexpr T cross(Point<T> a, Point<T> b) {
    return a.x * b.y - a.y * b.x;
}
/// @brief ベクトル `p` を反時計回りに 90 度回転したベクトルを返す
/// @complexity $O(1)$
template <class T>
constexpr Point<T> perp(Point<T> p) {
    return Point<T>(-p.y, p.x);
}

/// @brief 偏角 $(-\pi, \pi]$ による比較器（原点は偏角 $0$ として扱う）
/// @details 整数型では `__int128` を用いて誤差なく比較する。
/// @complexity $O(1)$
struct ArgCmp {
    /// @brief 点 `a` の偏角が点 `b` の偏角より小さければ true を返す
    /// @complexity $O(1)$
    template <class T>
    constexpr bool operator()(const Point<T> &a, const Point<T> &b) const {
        auto half = [](const Point<T> &p) -> int {
            if (p.y < 0) return 0;
            if (p.y == 0 && p.x >= 0) return 1;
            return 2;
        };
        int ha = half(a), hb = half(b);
        if (ha != hb) return ha < hb;
        if (ha == 1) return false;
        if constexpr (std::is_integral_v<T>) {
            return static_cast<__int128>(a.x) * b.y > static_cast<__int128>(a.y) * b.x;
        } else {
            return cross(a, b) > 0;
        }
    }
};

/// @brief 有向線分 `a -> b` に対する点 `c` の位置関係を返す
/// @details 反時計回りは 1、時計回りは -1、後方は 2、前方は -2、線分上は 0。
/// @complexity $O(1)$
template <class T>
int ccw(const Point<T> &a, Point<T> b, Point<T> c) {
    constexpr T eps = geometry_eps<T>;
    b -= a, c -= a;
    if (cross(b, c) > eps) return +1;   // "COUNTER_CLOCKWISE"
    if (cross(b, c) < -eps) return -1;  // "CLOCKWISE"
    if (dot(b, c) < 0) return +2;       // "ONLINE_BACK"
    if (norm(b) < norm(c)) return -2;   // "ONLINE_FRONT"
    return 0;                           // "ON_SEGMENT"
}

/// @brief 2 点を通る直線
/// @complexity 各操作は $O(1)$
template <class T>
struct Line {
    /// @brief 直線上の 2 点
    /// @complexity $O(1)$ で参照可能
    Point<T> a, b;

    /// @brief 既定値で直線を作る
    /// @complexity $O(1)$
    constexpr Line() : a(), b() {}
    /// @brief 2 点 `_a`, `_b` を通る直線を作る
    /// @complexity $O(1)$
    constexpr Line(const Point<T> &_a, const Point<T> &_b) : a(_a), b(_b) {}

    /// @brief 点 `p` が直線上にあれば true を返す
    /// @complexity $O(1)$
    constexpr bool in_line(Point<T> p) const { return eq(cross(p - a, p - b), 0); }

    /// @brief 点 `p` の直線への射影を返す
    /// @pre `T` は浮動小数点数型で、`a != b` であること。
    /// @complexity $O(1)$
    constexpr Point<T> proj(const Point<T> &p) const
    requires std::floating_point<T>
    {
        return a + (b - a) * dot(b - a, p - a) / norm(b - a);
    }
    /// @brief 点 `p` を直線に関して反転した点を返す
    /// @pre `T` は浮動小数点数型で、`a != b` であること。
    /// @complexity $O(1)$
    constexpr Point<T> refl(const Point<T> &p) const
    requires std::floating_point<T>
    {
        return this->proj(p) * 2 - p;
    }

    /// @brief 点 `p` と直線の距離を返す
    /// @pre `T` は浮動小数点数型で、`a != b` であること。
    /// @complexity $O(1)$
    T dist(Point<T> p) const
    requires std::floating_point<T>
    {
        return abs(p - this->proj(p));
    }
};

/// @brief 2 点を結ぶ線分
/// @complexity 各操作は $O(1)$
template <class T>
struct Segment {
    /// @brief 線分の両端点
    /// @complexity $O(1)$ で参照可能
    Point<T> a, b;

    /// @brief 既定値で線分を作る
    /// @complexity $O(1)$
    constexpr Segment() : a(), b() {}
    /// @brief 2 点 `_a`, `_b` を結ぶ線分を作る
    /// @complexity $O(1)$
    constexpr Segment(const Point<T> &_a, const Point<T> &_b) : a(_a), b(_b) {}

    /// @brief この線分を含む直線を返す
    /// @complexity $O(1)$
    constexpr Line<T> line() const { return Line<T>(a, b); }
};

/// @brief 2 直線 `a`, `b` が平行なら true を返す
/// @complexity $O(1)$
template <class T>
bool parallel(const Line<T> &a, const Line<T> &b) {
    return eq(cross(a.b - a.a, b.b - b.a), 0.0);
}
/// @brief 2 直線 `a`, `b` が直交するなら true を返す
/// @complexity $O(1)$
template <class T>
bool orthogonal(const Line<T> &a, const Line<T> &b) {
    return eq(dot(a.a - a.b, b.a - b.b), 0.0);
}
/// @brief 点 `p` が線分 `s` 上にあれば true を返す
/// @complexity $O(1)$
template <class T>
bool intersect(const Segment<T> &s, const Point<T> &p) {
    return ccw(s.a, s.b, p) == 0;
}
/// @brief 線分 `a`, `b` が交差するなら true を返す
/// @details 端点が一致して点になった線分も扱う。
/// @complexity $O(1)$
template <class T>
bool intersect(const Segment<T> &a, const Segment<T> &b) {
    if (a.a == a.b) return intersect(b, a.a);
    if (b.a == b.b) return intersect(a, b.a);
    return ccw(a.a, a.b, b.a) * ccw(a.a, a.b, b.b) <= 0 && ccw(b.a, b.b, a.a) * ccw(b.a, b.b, a.b) <= 0;
}
/// @brief 2 直線 `a`, `b` の交点を返す
/// @pre `T` は浮動小数点数型で、`a` と `b` が平行でないこと。
/// @complexity $O(1)$
template <std::floating_point T>
Point<T> cross_point(const Line<T> &a, const Line<T> &b) {
    T d = cross(b.b - b.a, b.b - a.a);
    T e = cross(b.b - b.a, a.b - a.a);
    return a.a + (a.b - a.a) * d / e;
}
/// @brief 2 線分 `a`, `b` の交点を返す
/// @details 平行に重なるときは、共通部分の端点を 1 つ返す。
/// @pre `T` は浮動小数点数型で、`intersect(a, b)` が true であること。
/// @complexity $O(1)$
template <std::floating_point T>
Point<T> cross_point(const Segment<T> &a, const Segment<T> &b) {
    if (a.a == a.b) return a.a;
    if (b.a == b.b) return b.a;
    if (parallel(a.line(), b.line())) {
        if (intersect(b, a.a)) return a.a;
        if (intersect(b, a.b)) return a.b;
        return b.a;
    }
    return cross_point(a.line(), b.line());
}

/// @brief 2 点 `a`, `b` 間のユークリッド距離を返す
/// @complexity $O(1)$
template <class T>
GeometryReal<T> distance(const Point<T> &a, const Point<T> &b) {
    return abs(a - b);
}
/// @brief 直線 `l` と点 `p` の距離を返す
/// @pre `T` は浮動小数点数型で、`l.a != l.b` であること。
/// @complexity $O(1)$
template <std::floating_point T>
T distance(const Line<T> &l, const Point<T> &p) {
    return l.dist(p);
}
/// @brief 線分 `s` と点 `p` の距離を返す
/// @pre `T` は浮動小数点数型であること。
/// @complexity $O(1)$
template <std::floating_point T>
T distance(const Segment<T> &s, const Point<T> &p) {
    if (dot(s.b - s.a, p - s.a) < 0) return abs(p - s.a);
    if (dot(s.a - s.b, p - s.b) < 0) return abs(p - s.b);
    if (eq(s.a, s.b)) return abs(p - s.a);
    return s.line().dist(p);
}
/// @brief 2 線分 `a`, `b` 間の距離を返す
/// @pre `T` は浮動小数点数型であること。
/// @complexity $O(1)$
template <std::floating_point T>
T distance(const Segment<T> &a, const Segment<T> &b) {
    if (intersect(a, b)) return T(0);
    return std::min({distance(a, b.a), distance(a, b.b), distance(b, a.a), distance(b, a.b)});
}

/// @brief 2 点 `p1`, `p2` の垂直二等分線を返す
/// @pre `T` は浮動小数点数型で、`p1 != p2` であること。
/// @complexity $O(1)$
template <std::floating_point T>
Line<T> perpendicular_bisector(Point<T> p1, Point<T> p2) {
    Point<T> m = (p1 + p2) / T(2);
    return Line<T>(m, m + perp(p2 - p1));
}

/// @brief 点 `p` を通り直線 `l` に垂直な直線を返す
/// @details `p` が `l` 上にあってもよい。
/// @pre `l.a != l.b`
/// @complexity $O(1)$
template <class T>
Line<T> perpendicular_line(const Line<T> &l, const Point<T> &p) {
    return Line<T>(p, p + perp(l.b - l.a));
}

/// @brief 点 `p` を `center` の周りに `theta` ラジアン回転する
/// @pre `T` は浮動小数点数型であること。
/// @complexity $O(1)$
template <std::floating_point T>
Point<T> rotate(const Point<T> &p, const Point<T> &center, const double theta) {
    const Point<T> d = p - center;
    T c = std::cos(theta), s = std::sin(theta);
    return center + Point<T>(d.x * c - d.y * s, d.x * s + d.y * c);
}

/// @brief 3 点 `p1`, `p2`, `p3` が作る三角形の面積を返す
/// @complexity $O(1)$
template <class T>
GeometryReal<T> triangle_area(Point<T> p1, Point<T> p2, Point<T> p3) {
    return std::abs(static_cast<GeometryReal<T>>(cross(p1 - p3, p2 - p3))) / 2;
}

/// @brief 二次元の円
/// @complexity 構築とフィールド参照は $O(1)$
template <class T>
struct Circle {
    /// @brief 円の中心
    /// @complexity $O(1)$ で参照可能
    Point<T> p;
    /// @brief 円の半径
    /// @complexity $O(1)$ で参照可能
    T r;

    /// @brief 既定値で円を作る
    /// @complexity $O(1)$
    constexpr Circle() : p(), r() {}
    /// @brief 中心 `_p`、半径 `_r` の円を作る
    /// @complexity $O(1)$
    constexpr Circle(Point<T> _p, T _r) : p(_p), r(_r) {}
};

/// @brief 2 円の共通接線の本数を返す（2 円の位置関係を表す）
/// @details 内包は 0、内接は 1、2 交点は 2、外接は 3、離れていれば 4。
/// @complexity $O(1)$
template <class T>
int count_common_tangents(Circle<T> c1, Circle<T> c2) {
    if (c1.r < c2.r) std::swap(c1, c2);
    GeometryReal<T> d = abs(c1.p - c2.p);
    if (eq(c1.r + c2.r, d)) return 3;
    if (c1.r + c2.r < d) return 4;
    if (eq(c1.r - c2.r, d)) return 1;
    if (c1.r - c2.r < d) return 2;
    return 0;
}

/// @brief 2 円が 1 点以上で交わるなら true を返す
/// @complexity $O(1)$
template <class T>
bool intersect(Circle<T> c1, Circle<T> c2) {
    int tmp = count_common_tangents(c1, c2);
    return tmp >= 1 && tmp <= 3;
}
/// @brief 円 `c` と直線 `l` が 1 点以上で交わるなら true を返す
/// @pre `T` は浮動小数点数型で、`l.a != l.b` であること。
/// @complexity $O(1)$
template <std::floating_point T>
bool intersect(const Circle<T> &c, const Line<T> &l) {
    T d = distance(l, c.p);
    return d < c.r || eq(d, c.r);
}

/// @brief 円 `c` と直線 `l` の交点を返す
/// @pre `T` は浮動小数点数型で、`l.a != l.b` であること。
/// @complexity $O(1)$
template <std::floating_point T>
Points<T> cross_point(const Circle<T> &c, const Line<T> &l) {
    Point<T> pr = l.proj(c.p);
    T d = abs(pr - c.p);
    if (eq(d, c.r)) return {pr};
    if (d > c.r) return {};
    Point<T> e = (l.b - l.a) / abs(l.b - l.a);
    T len = std::sqrt(std::max<T>(0, c.r * c.r - d * d));
    return {pr - e * len, pr + e * len};
}

/// @brief 2 円の交点を返す
/// @pre `T` は浮動小数点数型であること。
/// @complexity $O(1)$
template <std::floating_point T>
Points<T> cross_point(const Circle<T> c1, const Circle<T> c2) {
    T d = abs(c1.p - c2.p);
    int tmp = count_common_tangents(c1, c2);
    Points<T> res;
    if (tmp == 3) res.push_back((c1.p * c2.r + c2.p * c1.r) / d);
    if (tmp == 1) {
        if (!eq(d, 0)) {
            if (c1.r >= c2.r) res.push_back(c1.p + (c2.p - c1.p) * (c1.r / d));
            else res.push_back(c2.p + (c1.p - c2.p) * (c2.r / d));
        }
    }
    if (tmp == 2) {
        T cos_a = std::clamp<T>((c1.r * c1.r + d * d - c2.r * c2.r) / (2 * c1.r * d), -1, 1);
        T a = std::acos(cos_a);
        T t = std::atan2(c2.p.y - c1.p.y, c2.p.x - c1.p.x);
        res.emplace_back(c1.p + Point<T>(std::cos(t + a) * c1.r, std::sin(t + a) * c1.r));
        res.emplace_back(c1.p + Point<T>(std::cos(t - a) * c1.r, std::sin(t - a) * c1.r));
    }
    return res;
}

/// @brief 3 点 `a`, `b`, `c` が作る三角形の内接円を返す
/// @pre `T` は浮動小数点数型で、3 点が同一直線上にないこと。
/// @complexity $O(1)$
template <std::floating_point T>
Circle<T> incircle(Point<T> a, Point<T> b, Point<T> c) {
    T la = abs(b - c), lb = abs(c - a), lc = abs(a - b);
    T s = la + lb + lc;
    Point<T> p = (a * la + b * lb + c * lc) / s;
    T r = std::abs(cross(b - a, c - a)) / s;
    return Circle<T>(p, r);
}

/// @brief 3 点 `a`, `b`, `c` が作る三角形の外接円を返す
/// @pre `T` は浮動小数点数型で、3 点が同一直線上にないこと。
/// @complexity $O(1)$
template <std::floating_point T>
Circle<T> circumcircle(Point<T> a, Point<T> b, Point<T> c) {
    using LD = std::conditional_t<(sizeof(T) > sizeof(long double)), T, long double>;
    LD ux = static_cast<LD>(b.x) - a.x, uy = static_cast<LD>(b.y) - a.y;
    LD vx = static_cast<LD>(c.x) - a.x, vy = static_cast<LD>(c.y) - a.y;
    LD u2 = ux * ux + uy * uy;
    LD v2 = vx * vx + vy * vy;
    LD d = 2 * (ux * vy - uy * vx);
    LD dx = (vy * u2 - uy * v2) / d;
    LD dy = (ux * v2 - vx * u2) / d;
    Point<T> p(static_cast<T>(a.x + dx), static_cast<T>(a.y + dy));
    return Circle<T>(p, static_cast<T>(std::hypot(dx, dy)));
}

/// @brief 点 `p` から円 `c` へ引いた接線の接点を返す
/// @pre `T` は浮動小数点数型であること。
/// @complexity $O(1)$
template <std::floating_point T>
Points<T> tangent(const Circle<T> &c, const Point<T> &p) {
    Point<T> v = p - c.p;
    T d2 = norm(v), r2 = c.r * c.r;
    if (eq(std::sqrt(d2), c.r)) return {p};
    if (d2 < r2) return {};
    T t = r2 / d2;
    T h = c.r * std::sqrt(std::max<T>(0, d2 - r2)) / d2;
    return {c.p + v * t + perp(v) * h, c.p + v * t - perp(v) * h};
}

/// @brief 2 円 `c1`, `c2` の共通接線を返す
/// @details 各直線の始点 `a` は円 `c1` 上の接点とする。
/// @pre `T` は浮動小数点数型であること。
/// @complexity $O(1)$
template <std::floating_point T>
std::vector<Line<T>> common_tangent(Circle<T> c1, Circle<T> c2) {
    std::vector<Line<T>> res;
    T d = abs(c1.p - c2.p);
    if (eq(d, 0)) return res;
    Point<T> e = (c2.p - c1.p) / d;
    auto add = [&](const Point<T> &n) {
        Point<T> p = c1.p + n * c1.r;
        res.emplace_back(p, p + perp(n));
    };
    if (eq(std::abs(c1.r - c2.r), d)) {
        add(c1.r >= c2.r ? e : -e);
    } else if (std::abs(c1.r - c2.r) < d) {
        T cos_a = std::clamp<T>((c1.r - c2.r) / d, -1, 1);
        T sin_a = std::sqrt(std::max<T>(0, 1 - cos_a * cos_a));
        add(e * cos_a + perp(e) * sin_a);
        add(e * cos_a - perp(e) * sin_a);
    }
    if (eq(c1.r + c2.r, d)) {
        add(e);
    } else if (c1.r + c2.r < d) {
        T cos_a = std::clamp<T>((c1.r + c2.r) / d, -1, 1);
        T sin_a = std::sqrt(std::max<T>(0, 1 - cos_a * cos_a));
        add(e * cos_a + perp(e) * sin_a);
        add(e * cos_a - perp(e) * sin_a);
    }
    return res;
}

/// @brief 点集合 `ps` の最小包含円を Welzl の乱択アルゴリズムで求める
/// @pre `T` は浮動小数点数型であること。
/// @complexity 点数を $n$ として期待 $O(n)$
template <std::floating_point T>
Circle<T> min_ball(Points<T> ps) {
    if (ps.empty()) return Circle<T>(Point<T>(), T(0));
    std::mt19937_64 rng(0x9e3779b97f4a7c15ULL);
    std::shuffle(ps.begin(), ps.end(), rng);
    constexpr T eps = std::is_same_v<T, long double> ? T(1e-11L) : T(1e-9);
    auto in_circle = [&](const Circle<T> &c, const Point<T> &p) { return abs(p - c.p) <= c.r * (1 + eps) + eps; };
    auto make2 = [](const Point<T> &a, const Point<T> &b) {
        Point<T> p = (a + b) / T(2);
        return Circle<T>(p, abs(a - p));
    };
    auto make3 = [&](const Point<T> &a, const Point<T> &b, const Point<T> &c) {
        T A = norm(b - c), B = norm(c - a), C = norm(a - b);
        T sa = A * (B + C - A), sb = B * (C + A - B), sc = C * (A + B - C);
        T den = sa + sb + sc;
        if (std::abs(den) <= T(1e-18)) {
            if (A >= B && A >= C) return make2(b, c);
            if (B >= C) return make2(c, a);
            return make2(a, b);
        }
        Point<T> p = (a * sa + b * sb + c * sc) / den;
        return Circle<T>(p, abs(p - a));
    };
    Circle<T> c(ps[0], T(0));
    int n = ps.size();
    for (int i = 1; i < n; ++i) {
        if (in_circle(c, ps[i])) continue;
        c = Circle<T>(ps[i], T(0));
        for (int j = 0; j < i; ++j) {
            if (in_circle(c, ps[j])) continue;
            c = make2(ps[i], ps[j]);
            for (int k = 0; k < j; ++k) {
                if (in_circle(c, ps[k])) continue;
                c = make3(ps[i], ps[j], ps[k]);
            }
        }
    }
    return c;
}
