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
        std::int64_t mi = m[i];
        // T が符号なしでも巻き戻らないよう、先に [0, m_i) へ正規化する
        std::int64_t bi = internal::safe_mod(b[i] % mi, mi);
        auto [d, p] = internal::inv_gcd(M, mi);
        if ((bi - r) % d != 0) return {0, -1};
        std::int64_t u = mi / d;
        std::int64_t t = (bi - r) / d % u * p % u;
        r = internal::safe_mod(r + M * t, M * u);
        M *= u;
    }
    return {r, M};
}

/// @brief 連立合同式の解を指定した法で求める（Garner 法）
/// @details 任意の i において、x % m_i = b_i となる最小の非負整数 x を mod で割った余りを求める。
///          法の積を作らないので、積が 64 bit に収まらなくてもよい
/// @param b 各法における剰余
/// @param m 互いに素な法（各 $2^{31}$ 未満）
/// @param mod 出力を取る法
/// @return $x \bmod \mathrm{mod}$
/// @complexity 式の個数を $n$ として $O(n^2)$
template <class T, class U>
int chinese_remainder_mod(const std::vector<T> &b, const std::vector<U> &m, const int mod) {
    int n = b.size();
    // 末尾に出力の法 mod を足した法の列
    auto modulus = [&](int j) -> std::int64_t { return j < n ? std::int64_t(m[j]) : mod; };

    std::vector<std::int64_t> coffs(n + 1, 1);
    std::vector<std::int64_t> constants(n + 1, 0);
    for (int i = 0; i < n; ++i) {
        std::int64_t mi = m[i];
        // T が符号なしでも巻き戻らないよう、先に [0, m_i) へ正規化する
        std::int64_t bi = internal::safe_mod(b[i] % mi, mi);
        std::int64_t v = internal::safe_mod(bi - constants[i], mi) * internal::inv_gcd(coffs[i], mi).second % mi;

        for (int j = i + 1; j < n + 1; ++j) {
            std::int64_t mj = modulus(j);
            (constants[j] += coffs[j] * v) %= mj;
            (coffs[j] *= mi) %= mj;
        }
    }

    return constants[n];
}

/// @brief 連立合同式の解を指定した法で求める（Garner 法）
/// @tparam mod 出力を取る法
/// @param b 各法における剰余
/// @param m 互いに素な法（各 $2^{31}$ 未満）
/// @return $x \bmod \mathrm{mod}$
/// @complexity 式の個数を $n$ として $O(n^2)$
template <int mod, class T, class U>
int chinese_remainder_mod(const std::vector<T> &b, const std::vector<U> &m) {
    return chinese_remainder_mod(b, m, mod);
}
