#pragma once
#include <cstdint>
#include <utility>
#include <vector>
#include "internal/internal_math.hpp"

/// @brief 中国剰余定理
/// @details 任意の i において、x % m_i = b_i となる x を求める
/// @return `std::pair<std::int64_t, std::int64_t>` $(r, M)$（$x = r + Mk$、$k$ は整数）
/// @complexity 式の個数を $n$、法の積を $M$ として $O(n\log M)$
template <class T, class U>
std::pair<std::int64_t, std::int64_t> chinese_remainder(const std::vector<T> &b, const std::vector<U> &m) {
    std::int64_t r = 0, M = 1;
    int n = b.size();
    for (int i = 0; i < n; ++i) {
        auto [d, p] = internal::inv_gcd(M, m[i]);
        if ((b[i] - r) % d != 0) return {0, -1};
        std::int64_t u = m[i] / d;
        std::int64_t t = (b[i] - r) / d % u * p % u;
        r = internal::safe_mod(r + M * t, M * u);
        M *= u;
    }
    return {r, M};
}

/// @brief 連立合同式の解を指定した法で求める（Garner 法）
/// @details 任意の i において、x % m_i = b_i となる最小の非負整数 x を mod で割った余りを求める。
///          法の積を作らないので、積が 64 bit に収まらなくてもよい
/// @param b 各法における剰余
/// @param m 互いに素な法
/// @param mod 出力を取る法
/// @return $x \bmod \mathrm{mod}$
/// @complexity 式の個数を $n$ として $O(n^2)$
template <class T>
int chinese_remainder_mod(std::vector<T> b, std::vector<int> m, const int mod) {
    int n = b.size();
    b.emplace_back(0);
    m.emplace_back(mod);

    std::vector<std::int64_t> coffs(n + 1, 1);
    std::vector<std::int64_t> constants(n + 1, 0);
    for (int i = 0; i < n; ++i) {
        int v = (b[i] - constants[i]) * internal::inv_gcd(coffs[i], m[i]).second % m[i];
        if (v < 0) v += m[i];

        for (int j = i + 1; j < n + 1; ++j) {
            (constants[j] += coffs[j] * v) %= m[j];
            (coffs[j] *= m[i]) %= m[j];
        }
    }

    return constants[n];
}

/// @brief 連立合同式の解を指定した法で求める（Garner 法）
/// @tparam mod 出力を取る法
/// @param b 各法における剰余
/// @param m 互いに素な法
/// @return $x \bmod \mathrm{mod}$
/// @complexity 式の個数を $n$ として $O(n^2)$
template <int mod, class T>
int chinese_remainder_mod(std::vector<T> b, std::vector<int> m) {
    return chinese_remainder_mod(std::move(b), std::move(m), mod);
}
