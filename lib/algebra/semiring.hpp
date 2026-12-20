#pragma once
#include <algorithm>
#include <concepts>
#include <iostream>
#include <limits>
#include <utility>

/// @file
/// @brief 半環と、その要素を `+`・`*` で演算できる値型
/// @details 要件の concept `semiring_type` と `SemiringValue` はグローバルに、具体的な半環（`semiring::MaxPlus` など）
/// は名前空間 `semiring` に置く。
/// @details `Matrix<SemiringValue<semiring::MaxPlus<long long>>>`
/// のように行列の要素型にすると、和・スカラー倍・行列積・ ベクトルとの積・`pow`・`identity`・`trace`
/// が半環の演算になる。`transposed`・`==`・入出力も使える。 スカラー倍も半環の乗法なので、例えば max-plus
/// では全要素に足す。整数は要素型へ暗黙に変換されるので、 `a * 3` も全要素に 3
/// を足す意味になる。引き算と割り算が無いので、差・符号反転・スカラー除算・行列式・階数・
/// 逆行列・連立一次方程式・特性多項式は使えない (コンパイルエラー)

/// @brief 半環の要件
/// @details 値型 `value_type`、加法単位元 `zero()`、乗法単位元 `one()`、加法 `add()`、乗法 `mul()` を持つこと。
/// `zero()` は乗法の零元（`mul(zero(), x) == zero()`）であること
/// @tparam S 判定対象の型
/// @complexity コンパイル時制約で実行時計算量はない
template <class S>
concept semiring_type = requires(const typename S::value_type &x, const typename S::value_type &y) {
    { S::zero() } -> std::same_as<typename S::value_type>;
    { S::one() } -> std::same_as<typename S::value_type>;
    { S::add(x, y) } -> std::same_as<typename S::value_type>;
    { S::mul(x, y) } -> std::same_as<typename S::value_type>;
};

namespace semiring {

/// @brief 加法を max、乗法を + とする半環
/// @details 加法単位元 ($-\infty$) を `std::numeric_limits<T>::lowest()` で表し、乗法では $-\infty$
/// を吸収する。有限の値どうしの和は `T` に収まる必要がある
/// @tparam T 値の型
/// @complexity 各演算 $O(1)$
template <class T>
struct MaxPlus {
    /// @brief 値型
    /// @complexity 型エイリアスで実行時計算量はない
    using value_type = T;
    /// @brief 加法単位元 $-\infty$ を返す
    /// @complexity $O(1)$
    static constexpr T zero() noexcept { return std::numeric_limits<T>::lowest(); }
    /// @brief 乗法単位元 `0` を返す
    /// @complexity $O(1)$
    static constexpr T one() noexcept { return T(0); }
    /// @brief `max(x, y)` を返す
    /// @complexity $O(1)$
    static constexpr T add(const T &x, const T &y) noexcept { return std::max(x, y); }
    /// @brief `x + y` を返す。どちらかが $-\infty$ なら $-\infty$
    /// @complexity $O(1)$
    static constexpr T mul(const T &x, const T &y) noexcept { return x == zero() || y == zero() ? zero() : x + y; }
};

/// @brief 加法を min、乗法を + とする半環
/// @details 加法単位元 ($+\infty$) を `std::numeric_limits<T>::max()` で表し、乗法では $+\infty$
/// を吸収する。有限の値どうしの和は `T` に収まる必要がある
/// @tparam T 値の型
/// @complexity 各演算 $O(1)$
template <class T>
struct MinPlus {
    /// @brief 値型
    /// @complexity 型エイリアスで実行時計算量はない
    using value_type = T;
    /// @brief 加法単位元 $+\infty$ を返す
    /// @complexity $O(1)$
    static constexpr T zero() noexcept { return std::numeric_limits<T>::max(); }
    /// @brief 乗法単位元 `0` を返す
    /// @complexity $O(1)$
    static constexpr T one() noexcept { return T(0); }
    /// @brief `min(x, y)` を返す
    /// @complexity $O(1)$
    static constexpr T add(const T &x, const T &y) noexcept { return std::min(x, y); }
    /// @brief `x + y` を返す。どちらかが $+\infty$ なら $+\infty$
    /// @complexity $O(1)$
    static constexpr T mul(const T &x, const T &y) noexcept { return x == zero() || y == zero() ? zero() : x + y; }
};

/// @brief 加法を max、乗法を min とする半環
/// @details 加法単位元を `std::numeric_limits<T>::lowest()`、乗法単位元を `std::numeric_limits<T>::max()` で表す。
/// 行列積で、経路上の辺の重みの最小値（ボトルネック）を最大化する値が求まる
/// @tparam T 値の型
/// @complexity 各演算 $O(1)$
template <class T>
struct MaxMin {
    /// @brief 値型
    /// @complexity 型エイリアスで実行時計算量はない
    using value_type = T;
    /// @brief 加法単位元 $-\infty$ を返す
    /// @complexity $O(1)$
    static constexpr T zero() noexcept { return std::numeric_limits<T>::lowest(); }
    /// @brief 乗法単位元 $+\infty$ を返す
    /// @complexity $O(1)$
    static constexpr T one() noexcept { return std::numeric_limits<T>::max(); }
    /// @brief `max(x, y)` を返す
    /// @complexity $O(1)$
    static constexpr T add(const T &x, const T &y) noexcept { return std::max(x, y); }
    /// @brief `min(x, y)` を返す
    /// @complexity $O(1)$
    static constexpr T mul(const T &x, const T &y) noexcept { return std::min(x, y); }
};

/// @brief 加法を min、乗法を max とする半環
/// @details 加法単位元を `std::numeric_limits<T>::max()`、乗法単位元を `std::numeric_limits<T>::lowest()` で表す。
/// 行列積で、経路上の辺の重みの最大値を最小化する値が求まる
/// @tparam T 値の型
/// @complexity 各演算 $O(1)$
template <class T>
struct MinMax {
    /// @brief 値型
    /// @complexity 型エイリアスで実行時計算量はない
    using value_type = T;
    /// @brief 加法単位元 $+\infty$ を返す
    /// @complexity $O(1)$
    static constexpr T zero() noexcept { return std::numeric_limits<T>::max(); }
    /// @brief 乗法単位元 $-\infty$ を返す
    /// @complexity $O(1)$
    static constexpr T one() noexcept { return std::numeric_limits<T>::lowest(); }
    /// @brief `min(x, y)` を返す
    /// @complexity $O(1)$
    static constexpr T add(const T &x, const T &y) noexcept { return std::min(x, y); }
    /// @brief `max(x, y)` を返す
    /// @complexity $O(1)$
    static constexpr T mul(const T &x, const T &y) noexcept { return std::max(x, y); }
};

/// @brief 加法を or、乗法を and とする bool の半環
/// @details 行列積で到達可能性が求まる（`pow(k)` の成分はちょうど $k$ 歩で到達できるか）
/// @complexity 各演算 $O(1)$
struct OrAnd {
    /// @brief 値型
    /// @complexity 型エイリアスで実行時計算量はない
    using value_type = bool;
    /// @brief 加法単位元 `false` を返す
    /// @complexity $O(1)$
    static constexpr bool zero() noexcept { return false; }
    /// @brief 乗法単位元 `true` を返す
    /// @complexity $O(1)$
    static constexpr bool one() noexcept { return true; }
    /// @brief `x || y` を返す
    /// @complexity $O(1)$
    static constexpr bool add(const bool &x, const bool &y) noexcept { return x || y; }
    /// @brief `x && y` を返す
    /// @complexity $O(1)$
    static constexpr bool mul(const bool &x, const bool &y) noexcept { return x && y; }
};

/// @brief 加法を xor、乗法を and とする半環
/// @tparam T 符号なし整数型
/// @complexity 各演算 $O(1)$
template <std::unsigned_integral T>
struct XorAnd {
    /// @brief 値型
    /// @complexity 型エイリアスで実行時計算量はない
    using value_type = T;
    /// @brief 加法単位元 `0` を返す
    /// @complexity $O(1)$
    static constexpr T zero() noexcept { return T(0); }
    /// @brief 乗法単位元（全ビットが 1）を返す
    /// @complexity $O(1)$
    static constexpr T one() noexcept { return ~T(0); }
    /// @brief `x ^ y` を返す
    /// @complexity $O(1)$
    static constexpr T add(const T &x, const T &y) noexcept { return x ^ y; }
    /// @brief `x & y` を返す
    /// @complexity $O(1)$
    static constexpr T mul(const T &x, const T &y) noexcept { return x & y; }
};

}  // namespace semiring

/// @brief 半環 `S` の要素を `+`・`*` で演算できる値型
/// @details 既定構築すると加法単位元になる。`Matrix` は `one()` を単位行列の対角成分に使う
/// @tparam S 半環
/// @complexity 各演算は `S` の演算 1 回
template <semiring_type S>
struct SemiringValue {
    /// @brief 値型
    /// @complexity 型エイリアスで実行時計算量はない
    using value_type = typename S::value_type;

    /// @brief 加法単位元を作る
    /// @complexity $O(1)$
    constexpr SemiringValue() : x(S::zero()) {}
    /// @brief 値 `_x` を持つ要素を作る
    /// @complexity $O(1)$
    constexpr SemiringValue(const value_type &_x) : x(_x) {}

    /// @brief 加法単位元を返す
    /// @complexity $O(1)$
    static constexpr SemiringValue zero() { return SemiringValue(S::zero()); }
    /// @brief 乗法単位元を返す
    /// @complexity $O(1)$
    static constexpr SemiringValue one() { return SemiringValue(S::one()); }
    /// @brief 値を返す
    /// @complexity $O(1)$
    constexpr const value_type &val() const { return x; }

    /// @brief 半環の加法で `rhs` を足す
    /// @complexity $O(1)$
    constexpr SemiringValue &operator+=(const SemiringValue &rhs) {
        x = S::add(x, rhs.x);
        return *this;
    }
    /// @brief 半環の乗法で `rhs` を掛ける
    /// @complexity $O(1)$
    constexpr SemiringValue &operator*=(const SemiringValue &rhs) {
        x = S::mul(x, rhs.x);
        return *this;
    }
    /// @brief 半環の加法の結果を返す
    /// @complexity $O(1)$
    friend constexpr SemiringValue operator+(SemiringValue lhs, const SemiringValue &rhs) { return lhs += rhs; }
    /// @brief 半環の乗法の結果を返す
    /// @complexity $O(1)$
    friend constexpr SemiringValue operator*(SemiringValue lhs, const SemiringValue &rhs) { return lhs *= rhs; }
    /// @brief 値が等しいかを返す
    /// @complexity $O(1)$
    friend constexpr bool operator==(const SemiringValue &, const SemiringValue &) = default;

    /// @brief 値を入力ストリームから読む
    /// @complexity $O(1)$
    friend std::istream &operator>>(std::istream &is, SemiringValue &rhs) { return is >> rhs.x; }
    /// @brief 値を出力ストリームへ書き込む
    /// @complexity $O(1)$
    friend std::ostream &operator<<(std::ostream &os, const SemiringValue &rhs) { return os << rhs.x; }

  private:
    value_type x;
};
