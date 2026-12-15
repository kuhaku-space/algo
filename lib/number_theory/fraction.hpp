#pragma once
#include <algorithm>
#include <bit>
#include <compare>
#include <concepts>
#include <cstdint>
#include <iostream>
#include <numeric>
#include <string>
#include <type_traits>
#include <utility>
#include "internal/internal_type_traits.hpp"

/// @brief Fraction の要素型に必要な整数演算を表す concept
/// @details 四則演算・剰余・単項 -・全順序を持ち、0/1 を直接初期化できる型。
///          std::int64_t・__int128・BigInt などが該当する。
/// @complexity コンパイル時制約で実行時計算量はない
template <class T>
concept integer_like = std::regular<T> && std::totally_ordered<T> && requires(T a, T b) {
    { a + b } -> std::convertible_to<T>;
    { a - b } -> std::convertible_to<T>;
    { a * b } -> std::convertible_to<T>;
    { a / b } -> std::convertible_to<T>;
    { a % b } -> std::convertible_to<T>;
    { -a } -> std::convertible_to<T>;
    T(0);
    T(1);
};

/// @brief 分数ライブラリ
/// @tparam T 分子・分母を保持する整数型（既定は std::int64_t）。integer_like を満たせば
///           BigInt など任意精度型も指定できる。
template <integer_like T = std::int64_t>
struct Fraction : internal::field_base {
    /// @brief 0を構築する
    /// @complexity $T$ の構築 $O(1)$ 回分
    Fraction() : x(T(0)), y(T(1)) {}

    /// @brief 分子 _x、分母 _y の既約分数を構築する
    /// @complexity $M=\max(|_x|,|_y|)$ として、$T$ 上の gcd 1 回（$O(\log M)$ 反復）
    Fraction(T _x, T _y = T(1)) : x(_x), y(_y) { reduce(); }

    /// @brief rhsを加算して既約化する
    /// @details 分母の gcd で先に割り、中間値を小さく保つ（Knuth の方法）。
    /// @complexity 値の大きさを $M$ として、$T$ 上の gcd $O(1)$ 回（各 $O(\log M)$ 反復）
    Fraction &operator+=(const Fraction &rhs) {
        add(rhs.x, rhs.y);
        return *this;
    }

    /// @brief rhsを減算して既約化する
    /// @complexity 値の大きさを $M$ として、$T$ 上の gcd $O(1)$ 回（各 $O(\log M)$ 反復）
    Fraction &operator-=(const Fraction &rhs) {
        add(-rhs.x, rhs.y);
        return *this;
    }

    /// @brief rhsを乗算して既約化する
    /// @details 分子と相手の分母を先に約分するので、積を取った後の既約化が要らない。
    /// @complexity 値の大きさを $M$ として、$T$ 上の gcd $O(1)$ 回（各 $O(\log M)$ 反復）
    Fraction &operator*=(const Fraction &rhs) {
        // *this と rhs が同じオブジェクトでもよいよう、書き込み前に読み切る
        T g1 = gcd(x, rhs.y), g2 = gcd(rhs.x, y);
        T nx = (x / g1) * (rhs.x / g2), ny = (y / g2) * (rhs.y / g1);
        x = std::move(nx), y = std::move(ny);
        return *this;
    }

    /// @brief rhsで除算して既約化する
    /// @complexity 値の大きさを $M$ として、$T$ 上の gcd $O(1)$ 回（各 $O(\log M)$ 反復）
    Fraction &operator/=(const Fraction &rhs) {
        T g1 = gcd(x, rhs.x), g2 = gcd(y, rhs.y);
        T nx = (x / g1) * (rhs.y / g2), ny = (y / g2) * (rhs.x / g1);
        if (ny < T(0)) nx = -nx, ny = -ny;
        x = std::move(nx), y = std::move(ny);
        return *this;
    }

    /// @brief 1を加算する
    /// @complexity $T$ の加算 $O(1)$ 回分
    Fraction &operator++() {
        x += y;
        return *this;
    }

    /// @brief 1を加算する前の値を返す
    /// @complexity $T$ のコピーと加算 $O(1)$ 回分
    Fraction operator++(int) {
        Fraction tmp(*this);
        operator++();
        return tmp;
    }

    /// @brief 1を減算する
    /// @complexity $T$ の減算 $O(1)$ 回分
    Fraction &operator--() {
        x -= y;
        return *this;
    }

    /// @brief 1を減算する前の値を返す
    /// @complexity $T$ のコピーと減算 $O(1)$ 回分
    Fraction operator--(int) {
        Fraction tmp(*this);
        operator--();
        return tmp;
    }

    /// @brief 符号を反転した値を返す
    /// @complexity $T$ の符号反転 $O(1)$ 回分
    Fraction operator-() const { return Fraction(-x, y, reduced_tag{}); }

    /// @brief rhsとの和を返す
    /// @complexity 値の大きさを $M$ として、$T$ 上の gcd $O(1)$ 回（各 $O(\log M)$ 反復）
    Fraction operator+(const Fraction &rhs) const { return Fraction(*this) += rhs; }

    /// @brief rhsとの差を返す
    /// @complexity 値の大きさを $M$ として、$T$ 上の gcd $O(1)$ 回（各 $O(\log M)$ 反復）
    Fraction operator-(const Fraction &rhs) const { return Fraction(*this) -= rhs; }

    /// @brief rhsとの積を返す
    /// @complexity 値の大きさを $M$ として、$T$ 上の gcd $O(1)$ 回（各 $O(\log M)$ 反復）
    Fraction operator*(const Fraction &rhs) const { return Fraction(*this) *= rhs; }

    /// @brief rhsによる商を返す
    /// @complexity 値の大きさを $M$ として、$T$ 上の gcd $O(1)$ 回（各 $O(\log M)$ 反復）
    Fraction operator/(const Fraction &rhs) const { return Fraction(*this) /= rhs; }

    /// @brief 同じ分数か返す
    /// @complexity $T$ の比較 $O(1)$ 回分
    bool operator==(const Fraction &rhs) const { return x == rhs.x && y == rhs.y; }

    /// @brief 大小を比較する
    /// @complexity $T$ の乗算 $O(1)$ 回分
    std::strong_ordering operator<=>(const Fraction &rhs) const { return x * rhs.y <=> rhs.x * y; }

    /// @brief 浮動小数点数として出力する
    /// @complexity $T$ から double への変換 $O(1)$ 回分
    friend std::ostream &operator<<(std::ostream &os, const Fraction &rhs) { return os << rhs.to_double(); }

    /// @brief 10進小数を厳密な分数として入力する
    /// @complexity 入力長を $n$ として $O(n)$ と、$T$ 上の既約化1回分
    friend std::istream &operator>>(std::istream &is, Fraction &a) {
        std::string s;
        is >> s;
        bool neg = false;
        std::string digits;
        int frac_len = 0;
        bool f = false;
        for (auto c : s) {
            if (c == '-') {
                neg = true;
                continue;
            }
            if (c == '.') {
                f = true;
                continue;
            }
            digits.push_back(c);
            if (f) ++frac_len;
        }
        if (digits.empty()) digits.push_back('0');

        T x;
        if constexpr (std::is_constructible_v<T, const std::string &>) {
            // BigInt 等、文字列から直接組み立てられる型はそちらを使う。
            // 1 桁ずつ x *= 10 する実装だと、乗算のたびに畳み込みベースの乗算が走り
            // 桁数に対して大幅に重くなる（BigInt の乗算に小さい数専用の高速パスが無いため）。
            x = T(digits);
        } else {
            x = T(0);
            for (auto c : digits) x = x * T(10) + T(c - '0');
        }
        if (neg) x = -x;

        T y;
        if constexpr (std::is_constructible_v<T, const std::string &>) {
            y = T("1" + std::string(frac_len, '0'));
        } else {
            y = T(1);
            for (int i = 0; i < frac_len; ++i) y *= T(10);
        }
        a = Fraction(x, y);
        return is;
    }

    /// @brief doubleへ変換する
    /// @complexity $T$ から double への変換 $O(1)$ 回分
    double to_double() const { return (double)x / (double)y; }

  private:
    T x, y;

    // 既約であると分かっている分子・分母から、正規化せずに構築する
    struct reduced_tag {};
    Fraction(T _x, T _y, reduced_tag) : x(std::move(_x)), y(std::move(_y)) {}

    // 符号付き組み込み整数型（__int128 を含む）。-std=c++23 では is_integral_v<__int128> が偽になるため別に挙げる。
    static constexpr bool is_builtin_int =
        (std::is_integral_v<T> && std::is_signed_v<T>) || std::is_same_v<T, __int128>;

    template <class U>
    static int countr_zero(U a) {
        if constexpr (sizeof(U) <= 8) {
            return std::countr_zero(a);
        } else {
            auto lo = (std::uint64_t)a;
            return lo ? std::countr_zero(lo) : 64 + std::countr_zero((std::uint64_t)(a >> 64));
        }
    }

    // 除算を使わない binary GCD。a, b は符号付き型 S の絶対値（2^(w-1) 以下）とする。
    // すると奇数部は 2^(w-1) 未満なので差を S で取れ、ループが分岐なしの命令列になる（Euclid 法の約 2.5 倍速い）。
    template <class U, class S>
    static U binary_gcd(U a, U b) {
        if (a == 0) return b;
        if (b == 0) return a;
        int az = countr_zero(a), bz = countr_zero(b), shift = std::min(az, bz);
        b >>= bz;
        while (a != 0) {
            a >>= az;
            // 128 ビットでも、両方が 63 ビットに収まったら 64 ビット演算へ移る
            if constexpr (sizeof(U) > 8)
                if (!((a | b) >> 63)) return U(binary_gcd<std::uint64_t, std::int64_t>(a, b)) << shift;
            S diff = S(b) - S(a);
            az = countr_zero(U(diff));
            b = std::min(a, b);
            a = U(diff < 0 ? -diff : diff);
        }
        return b << shift;
    }

    // gcd(|a|, |b|)。組み込み整数は binary GCD、それ以外（BigInt など）は Euclid の互除法。
    // std::gcd は -std=c++23 で __int128 を、そもそも BigInt を受け付けないため自前で持つ。
    static T gcd(T a, T b) {
        if constexpr (is_builtin_int) {
            using U = typename decltype([] {
                // make_unsigned_t<__int128> は -std=c++23 で不正なので、評価する分岐を選ぶ
                if constexpr (std::is_same_v<T, __int128>) return std::type_identity<unsigned __int128>{};
                else return std::type_identity<std::make_unsigned_t<T>>{};
            }())::type;
            return T(binary_gcd<U, T>(a < 0 ? U(0) - U(a) : U(a), b < 0 ? U(0) - U(b) : U(b)));
        } else {
            if (a < T(0)) a = -a;
            if (b < T(0)) b = -b;
            while (b != T(0)) {
                T t = a % b;
                a = std::move(b);
                b = std::move(t);
            }
            return a;
        }
    }

    // 既約分数へ正規化する: gcd(|x|, |y|) = 1 かつ y > 0（x == 0 のときは y = 1）
    void reduce() {
        if (x == T(0)) {
            y = T(1);
            return;
        }
        T g = gcd(x, y);
        if (g != T(1)) x /= g, y /= g;
        if (y < T(0)) x = -x, y = -y;
    }

    // 既約分数 rx/ry を加える。d1 = gcd(y, ry) とすると、和の既約化に要る gcd は d1 の約数だけになる。
    void add(const T &rx, const T &ry) {
        T d1 = gcd(y, ry);
        if (d1 == T(1)) {
            T nx = x * ry + y * rx;
            y *= ry;
            x = std::move(nx);
            return;
        }
        T t = x * (ry / d1) + rx * (y / d1);
        T d2 = gcd(t, d1);
        T ny = (y / d1) * (ry / d2);
        x = t / d2, y = std::move(ny);
    }
};
