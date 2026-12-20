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
std::pair<std::int64_t, std::int64_t> chinese_rem(const std::vector<T> &b, const std::vector<U> &m) {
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
