#pragma once
#include <algorithm>
#include <cmath>
#include <concepts>
#include <random>
#include <type_traits>
#include <vector>

/// @file
/// @brief 三次元の点・球と最小包含球

/// @brief 三次元の点（ベクトル）
/// @complexity 各演算は $O(1)$
template <class T>
struct Point3 {
    /// @brief x・y・z 座標
    /// @complexity $O(1)$ で参照可能
    T x, y, z;
    /// @brief 原点を作る
    /// @complexity $O(1)$
    constexpr Point3() : x(), y(), z() {}
    /// @brief 座標 `(_x, _y, _z)` の点を作る
    /// @complexity $O(1)$
    constexpr Point3(T _x, T _y, T _z) : x(_x), y(_y), z(_z) {}

    /// @brief ベクトル和を返す
    /// @complexity $O(1)$
    constexpr Point3 operator+(const Point3 &rhs) const { return Point3(x + rhs.x, y + rhs.y, z + rhs.z); }
    /// @brief ベクトル差を返す
    /// @complexity $O(1)$
    constexpr Point3 operator-(const Point3 &rhs) const { return Point3(x - rhs.x, y - rhs.y, z - rhs.z); }
    /// @brief スカラー倍を返す
    /// @complexity $O(1)$
    constexpr Point3 operator*(T rhs) const { return Point3(x * rhs, y * rhs, z * rhs); }
    /// @brief スカラー除算を返す
    /// @complexity $O(1)$
    constexpr Point3 operator/(T rhs) const { return Point3(x / rhs, y / rhs, z / rhs); }
    /// @brief 座標が完全一致するなら true を返す
    /// @complexity $O(1)$
    constexpr bool operator==(const Point3 &rhs) const = default;
};

/// @brief ベクトル `a`, `b` の内積を返す
/// @complexity $O(1)$
template <class T>
constexpr T dot(const Point3<T> &a, const Point3<T> &b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}
/// @brief ベクトル `a`, `b` の外積を返す
/// @complexity $O(1)$
template <class T>
constexpr Point3<T> cross(const Point3<T> &a, const Point3<T> &b) {
    return Point3<T>(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x);
}
/// @brief 点 `p` の原点からの距離の二乗を返す
/// @complexity $O(1)$
template <class T>
constexpr T norm(const Point3<T> &p) {
    return dot(p, p);
}
/// @brief 点 `p` の原点からの距離を返す
/// @complexity $O(1)$
template <std::floating_point T>
T abs(const Point3<T> &p) {
    return std::sqrt(norm(p));
}

/// @brief 三次元の球
/// @complexity 構築とフィールド参照は $O(1)$
template <class T>
struct Sphere {
    /// @brief 球の中心
    /// @complexity $O(1)$ で参照可能
    Point3<T> p;
    /// @brief 球の半径
    /// @complexity $O(1)$ で参照可能
    T r;
    /// @brief 中心 `_p`、半径 `_r` の球を作る
    /// @complexity $O(1)$
    constexpr Sphere(Point3<T> _p, T _r) : p(_p), r(_r) {}
};

/// @brief 点集合 `ps` の最小包含球を Welzl の乱択アルゴリズムで求める
/// @details `ps` が空なら原点を中心とする半径 $0$ の球を返す。
/// @pre `T` は浮動小数点数型であること。
/// @complexity 点数を $n$ として期待 $O(n)$
template <std::floating_point T>
Sphere<T> min_ball(std::vector<Point3<T>> ps) {
    using P = Point3<T>;
    if (ps.empty()) return Sphere<T>(P(), T(0));
    std::mt19937_64 rng(0x9e3779b97f4a7c15ULL);
    std::shuffle(ps.begin(), ps.end(), rng);
    constexpr T eps = std::is_same_v<T, long double> ? T(1e-11L) : T(1e-9);
    auto in_ball = [&](const Sphere<T> &s, const P &p) { return abs(p - s.p) <= s.r * (1 + eps) + eps; };
    auto make2 = [](const P &a, const P &b) {
        P c = (a + b) / T(2);
        return Sphere<T>(c, abs(a - c));
    };
    // 3 点を通り、中心がその平面上にある球。3 点がほぼ一直線上なら最も離れた 2 点の球にする
    auto make3 = [&](const P &a, const P &b, const P &c) {
        P u = b - a, v = c - a, w = cross(u, v);
        T w2 = norm(w);
        if (w2 <= eps * eps * norm(u) * norm(v)) {
            T ab = norm(u), ac = norm(v), bc = norm(c - b);
            if (ab >= ac && ab >= bc) return make2(a, b);
            if (ac >= bc) return make2(a, c);
            return make2(b, c);
        }
        P o = a + cross(v * norm(u) - u * norm(v), w) / (2 * w2);
        return Sphere<T>(o, abs(a - o));
    };
    // 4 点を通る球。4 点がほぼ同一平面上なら、3 点の球のうち 4 点すべてを含む最小のものにする
    auto make4 = [&](const P &a, const P &b, const P &c, const P &d) {
        P u = b - a, v = c - a, t = d - a;
        T det = dot(u, cross(v, t));
        T scale = std::sqrt(norm(u) * norm(v) * norm(t));
        if (std::abs(det) <= eps * scale) {
            const P q[4] = {a, b, c, d};
            Sphere<T> best(P(), T(-1));
            for (int skip = 0; skip < 4; ++skip) {
                P r[3];
                for (int i = 0, k = 0; i < 4; ++i) {
                    if (i != skip) r[k++] = q[i];
                }
                Sphere<T> s = make3(r[0], r[1], r[2]);
                if (in_ball(s, q[skip]) && (best.r < 0 || s.r < best.r)) best = s;
            }
            if (best.r >= 0) return best;
            return make3(a, b, c);
        }
        P o = a + (cross(v, t) * norm(u) + cross(t, u) * norm(v) + cross(u, v) * norm(t)) / (2 * det);
        return Sphere<T>(o, abs(a - o));
    };
    Sphere<T> s(ps[0], T(0));
    int n = ps.size();
    for (int i = 1; i < n; ++i) {
        if (in_ball(s, ps[i])) continue;
        s = Sphere<T>(ps[i], T(0));
        for (int j = 0; j < i; ++j) {
            if (in_ball(s, ps[j])) continue;
            s = make2(ps[i], ps[j]);
            for (int k = 0; k < j; ++k) {
                if (in_ball(s, ps[k])) continue;
                s = make3(ps[i], ps[j], ps[k]);
                for (int l = 0; l < k; ++l) {
                    if (in_ball(s, ps[l])) continue;
                    s = make4(ps[i], ps[j], ps[k], ps[l]);
                }
            }
        }
    }
    return s;
}
