#pragma once
#include <concepts>

/// @file
/// @brief 加法単位元・乗法単位元の作り方
/// @details 群・モノイド・行列は単位元をここで作る。加法単位元は `T()`、乗法単位元は `T::identity()`・`T::one()`
///          の順にあればそれ、どちらも無ければ `T(1)` とする。
/// @code
/// #include <iostream>
/// #include "algebra/identity.hpp"
/// #include "linear_algebra/static_matrix.hpp"
///
/// int main() {
///     std::cout << additive_identity<int>() << ' ' << multiplicative_identity<int>() << '\n';
///     auto e = multiplicative_identity<StaticMatrix<int, 2, 2>>();
///     std::cout << e[0][0] << ' ' << e[0][1] << ' ' << e[1][0] << ' ' << e[1][1] << '\n';
/// }
/// @endcode

/// @brief 加法単位元を作れるか（`T()` で構築できるか）
/// @tparam T 判定対象の型
/// @complexity コンパイル時制約で実行時計算量はない
template <class T>
concept has_additive_identity = requires { T(); };

/// @brief 加法単位元 `T()` を返す
/// @tparam T 値の型
/// @complexity `T()` の構築 1 回
template <has_additive_identity T>
constexpr T additive_identity() {
    return T();
}

/// @brief 乗法単位元を作れるか（`T::identity()`・`T::one()`・`T(1)` のいずれかがあるか）
/// @tparam T 判定対象の型
/// @complexity コンパイル時制約で実行時計算量はない
template <class T>
concept has_multiplicative_identity = requires {
    { T::identity() } -> std::convertible_to<T>;
} || requires {
    { T::one() } -> std::convertible_to<T>;
} || requires { T(1); };

/// @brief 乗法単位元を返す
/// @details `T::identity()`・`T::one()` の順にあればそれを、どちらも無ければ `T(1)` を返す。
/// @warning `Matrix` のように `T(1)` が単位元以外を作る型（1 行 1 列の零行列）では正しくない。
/// @tparam T 値の型
/// @complexity `T::identity()`・`T::one()`・`T(1)` のうち使うもの 1 回
template <has_multiplicative_identity T>
constexpr T multiplicative_identity() {
    if constexpr (requires {
                      { T::identity() } -> std::convertible_to<T>;
                  })
        return T::identity();
    else if constexpr (requires {
                           { T::one() } -> std::convertible_to<T>;
                       })
        return T::one();
    else return T(1);
}
