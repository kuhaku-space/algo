#pragma once
#include <concepts>
#include <cstdint>
#include <type_traits>
#include <utility>
#include <vector>
#include "internal/internal_math.hpp"

/// @brief 中国剰余定理
/// @details 任意の i において、x % m_i = b_i となる x を求める
/// @return `std::pair<std::int64_t, std::int64_t>` $(r, M)$（$x = r + Mk$、$k$ は整数）
/// @complexity 式の個数を $n$、法の積を $M$ として $O(n\log M)$
template <std::integral T, std::integral U>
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
///          法の積を作らないので、積が 64 bit に収まらなくてもよい。
///          mod が 32 bit 以下の型なら 64 bit 整数で、64 bit の型なら `__int128` で掛け算する
/// @tparam M 出力を取る法の型
/// @param b 各法における剰余
/// @param m 互いに素な法（M が 32 bit 以下なら各 $2^{31}$ 未満、64 bit なら各 $2^{63}$ 未満）
/// @param mod 出力を取る法（$2^{63}$ 未満）
/// @return $x \bmod \mathrm{mod}$
/// @complexity 式の個数を $n$ として $O(n^2)$
template <std::integral T, std::integral U, std::integral M>
M chinese_remainder_mod(const std::vector<T> &b, const std::vector<U> &m, const M mod) {
    // 法未満の 2 数の積が収まる型
    using wide_type = std::conditional_t<(sizeof(M) <= 4), std::int64_t, __int128>;
    int n = b.size();
    // 末尾に出力の法 mod を足した法の列
    auto modulus = [&](int j) -> wide_type { return j < n ? wide_type(m[j]) : wide_type(mod); };

    std::vector<wide_type> coffs(n + 1, 1);
    std::vector<wide_type> constants(n + 1, 0);
    for (int i = 0; i < n; ++i) {
        std::int64_t mi = m[i];
        // T が符号なしでも巻き戻らないよう、先に [0, m_i) へ正規化する
        std::int64_t bi = internal::safe_mod(b[i] % mi, mi);
        wide_type v = wide_type(internal::safe_mod(bi - std::int64_t(constants[i]), mi)) *
                      internal::inv_gcd(std::int64_t(coffs[i]), mi).second % mi;

        for (int j = i + 1; j < n + 1; ++j) {
            wide_type mj = modulus(j);
            constants[j] = (constants[j] + coffs[j] * v) % mj;
            coffs[j] = coffs[j] * mi % mj;
        }
    }

    return M(constants[n]);
}

/// @brief 連立合同式の解を指定した法で求める（Garner 法）
/// @tparam mod 出力を取る法（32 bit か 64 bit の整数）
/// @param b 各法における剰余
/// @param m 互いに素な法（mod が 32 bit 以下なら各 $2^{31}$ 未満、64 bit なら各 $2^{63}$ 未満）
/// @return $x \bmod \mathrm{mod}$
/// @complexity 式の個数を $n$ として $O(n^2)$
template <std::integral auto mod, std::integral T, std::integral U>
auto chinese_remainder_mod(const std::vector<T> &b, const std::vector<U> &m) {
    return chinese_remainder_mod(b, m, mod);
}
