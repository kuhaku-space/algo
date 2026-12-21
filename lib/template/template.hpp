#pragma once
#include <bits/stdc++.h>
template <class T, class U>
constexpr bool chmax(T &a, const U &b) {
    return a < (T)b ? a = (T)b, true : false;
}
template <class T, class U>
constexpr bool chmin(T &a, const U &b) {
    return (T)b < a ? a = (T)b, true : false;
}
// 2 つ足しても溢れない大きな値。inf<int> は 1073741823、inf<std::int64_t> は 4611686018427387903。
template <class T>
constexpr T inf = std::numeric_limits<T>::max() / 2;
constexpr std::int64_t INF = inf<std::int64_t>;
constexpr int Inf = inf<int>;
