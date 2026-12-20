#pragma once
#include <concepts>

/// @file
/// @brief 群の要件と、加法・乗法の書き方によらない群演算
/// @details `int` や modint のように `+` と単項 `-` を持つ型は加法群、行列のように `*` と `.inv()` を持つ型は
///          乗法群として扱う。`group_identity`・`group_op`・`group_inv` はどちらの書き方でも同じ名前で使える。

/// @brief 加法的に書かれた可換群か（合成 `+`・逆元 単項 `-`・単位元 `T(0)`）
/// @details `int` や modint など `+`/`-` を持つ型はこちらで扱う。modint のように `*`/`inv()` も持つ環型も
///          加法群として扱う（単位元は `T(0)`）。
/// @complexity コンパイル時の型制約のため実行時コストなし
template <class T>
concept additive_group = requires(const T &a) {
    T(0);
    { a + a } -> std::convertible_to<T>;
    { -a } -> std::convertible_to<T>;
};

/// @brief 乗法的に書かれた群か（合成 `*`・逆元 `.inv()`・単位元 `T()`）
/// @details 非可換群（行列など）もこちらで扱う。`+`/`-` を持つ加法群は `additive_group` を
///          優先するため除外する（環型を誤って乗法群と判定しないため）。
/// @complexity コンパイル時の型制約のため実行時コストなし
template <class T>
concept multiplicative_group = !additive_group<T> && requires(const T &a) {
    T();
    { a * a } -> std::convertible_to<T>;
    { a.inv() } -> std::convertible_to<T>;
};

/// @brief 環の型 `T` の乗法を群演算とするラッパ
/// @details modint のように `+`・`-` を持つ型は `additive_group` と判定されるので、乗法群として使いたいときに包む。
///          既定構築は乗法単位元 `T(1)`。`T` は `*` と `inv()` を持つこと（0 は逆元を持たないので値に含めない）。
/// @tparam T 包む型
/// @complexity 各演算は `T` の演算 1 回
template <class T>
struct MultiplicativeGroup {
    /// @brief 包んでいる値
    /// @complexity メンバ変数で実行時計算量はない
    T val;

    /// @brief 値 `_val` を包む
    /// @complexity $O(1)$
    constexpr MultiplicativeGroup(const T &_val = T(1)) : val(_val) {}

    /// @brief 積を返す
    /// @complexity `T` の乗算 1 回
    constexpr MultiplicativeGroup operator*(const MultiplicativeGroup &rhs) const { return val * rhs.val; }
    /// @brief 逆元を返す
    /// @complexity `T::inv()` 1 回
    constexpr MultiplicativeGroup inv() const { return val.inv(); }
    /// @brief 値が等しいかを返す
    /// @complexity $O(1)$
    friend constexpr bool operator==(const MultiplicativeGroup &, const MultiplicativeGroup &) = default;
};

/// @brief 加法群か乗法群か
/// @complexity コンパイル時の型制約のため実行時コストなし
template <class T>
concept group_type = multiplicative_group<T> || additive_group<T>;

/// @brief 群 T の単位元
/// @complexity $O(1)$
template <multiplicative_group T>
T group_identity() {
    return T();
}
/// @brief 群 T の単位元
/// @complexity $O(1)$
template <additive_group T>
T group_identity() {
    return T(0);
}

/// @brief 群 T の二項演算 a・b
/// @complexity `T` の乗算 1 回
template <multiplicative_group T>
T group_op(const T &a, const T &b) {
    return a * b;
}
/// @brief 群 T の二項演算 a・b
/// @complexity `T` の加算 1 回
template <additive_group T>
T group_op(const T &a, const T &b) {
    return a + b;
}

/// @brief 群 `T` の逆元 $a^{-1}$
/// @complexity `T::inv()` 1 回
template <multiplicative_group T>
T group_inv(const T &a) {
    return a.inv();
}
/// @brief 群 `T` の逆元 $a^{-1}$
/// @complexity `T` の単項マイナス 1 回
template <additive_group T>
T group_inv(const T &a) {
    return -a;
}
