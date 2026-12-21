#pragma once
#include <bits/stdc++.h>
// a より b が大きければ a = b として true を返す。b は a の型に変換してから比べるので chmax(p, {x, y}) とも書ける。
template <class T>
constexpr bool chmax(T &a, const std::type_identity_t<T> &b) {
    return a < b ? a = b, true : false;
}
// a より b が小さければ a = b として true を返す。
template <class T>
constexpr bool chmin(T &a, const std::type_identity_t<T> &b) {
    return b < a ? a = b, true : false;
}
// chmax(a, b, c, ...) は a を b, c, ... の最大値で更新し、更新したら true を返す。chmin も同様。
template <class T, class... Us>
requires(sizeof...(Us) >= 2)
constexpr bool chmax(T &a, const Us &...bs) {
    bool updated = false;
    ((updated |= chmax(a, bs)), ...);
    return updated;
}
template <class T, class... Us>
requires(sizeof...(Us) >= 2)
constexpr bool chmin(T &a, const Us &...bs) {
    bool updated = false;
    ((updated |= chmin(a, bs)), ...);
    return updated;
}
// 2 つ足しても溢れない大きな値。inf<int> は 1073741823、inf<std::int64_t> は 4611686018427387903。
template <class T>
constexpr T inf = std::numeric_limits<T>::max() / 2;
