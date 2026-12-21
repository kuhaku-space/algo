#pragma once
#include <algorithm>
#include <array>
#include <cassert>
#include <concepts>
#include <cstdint>
#include <initializer_list>
#include <iostream>
#include <span>
#include <type_traits>

/// @brief 大きさがコンパイル時に決まる行列の四則演算・累乗・転置
/// @details 要素は行優先の `std::array` で持つのでヒープを確保しない。小さい行列を多数作る用途 (DP の遷移、
/// セグメント木に載せる行列など) で `Matrix` より速い。行列式・逆行列などは無いので `Matrix` を使う。
/// `T` には `+`・`*` が要り、`T()` を加法単位元、`T::one()` があればそれを、無ければ `T(1)` を乗法単位元とする。
/// 差・符号反転には `-`、スカラー除算には `/` が要る。`SemiringValue` を要素にすると半環の行列になる
/// @tparam T 要素の型
/// @tparam H 行数
/// @tparam W 列数
/// @warning 要素はオブジェクト内に置くので、大きい行列を自動変数にするとスタックが溢れる
/// @code
/// #include <iostream>
/// #include "linear_algebra/static_matrix.hpp"
/// #include "number_theory/modint.hpp"
///
/// int main() {
///     using Mint = Modint998;
///     // (F_{n+1}, F_n) を (F_{n+2}, F_{n+1}) に進める
///     StaticMatrix<Mint, 2, 2> f;
///     f[0][0] = f[0][1] = f[1][0] = 1;
///     std::cout << f.pow(10)[0][1].val() << '\n';
/// }
/// @endcode
/// @complexity $H\times W$ 行列の加減算・スカラー倍・スカラー除算・転置は $O(HW)$、$H\times W$ 行列と
/// $W\times K$ 行列の積は $O(HWK)$、$n$ 次正方行列の $k$ 乗は $O(n^3\log k)$
template <class T, int H, int W>
struct StaticMatrix {
    static_assert(H >= 0 && W >= 0);

    /// @brief 零行列を作る
    /// @complexity $O(HW)$
    constexpr StaticMatrix() = default;
    /// @brief 二重の初期化子リスト `v` から行列を作る
    /// @pre `v` が `H` 行で、各行の長さが `W` であること (`assert`)
    /// @complexity $O(HW)$
    constexpr StaticMatrix(std::initializer_list<std::initializer_list<T>> v) {
        assert((int)v.size() == H);
        auto it = a.begin();
        for (auto &row : v) {
            assert((int)row.size() == W);
            it = std::copy(row.begin(), row.end(), it);
        }
    }

    /// @brief 単位行列を返す
    /// @complexity $O(n^2)$
    static constexpr StaticMatrix identity()
    requires(H == W)
    {
        StaticMatrix res;
        T one;
        if constexpr (requires {
                          { T::one() } -> std::convertible_to<T>;
                      }) {
            one = T::one();
        } else {
            one = T(1);
        }
        for (int i = 0; i < H; ++i) res[i][i] = one;
        return res;
    }

    /// @brief 行数を返す
    /// @complexity $O(1)$
    static constexpr int rows() { return H; }
    /// @brief 列数を返す
    /// @complexity $O(1)$
    static constexpr int cols() { return W; }

    /// @brief `i` 行目を読み取り専用で返す
    /// @complexity $O(1)$
    constexpr std::span<const T, W> operator[](int i) const { return std::span<const T, W>(a.data() + i * W, W); }
    /// @brief `i` 行目を返す
    /// @complexity $O(1)$
    constexpr std::span<T, W> operator[](int i) { return std::span<T, W>(a.data() + i * W, W); }

    /// @brief 行列 `rhs` を要素ごとに加算する
    /// @complexity $O(HW)$
    constexpr StaticMatrix &operator+=(const StaticMatrix &rhs) {
        for (int i = 0; i < H * W; ++i) a[i] += rhs.a[i];
        return *this;
    }
    /// @brief 行列 `rhs` を要素ごとに減算する
    /// @complexity $O(HW)$
    constexpr StaticMatrix &operator-=(const StaticMatrix &rhs) {
        for (int i = 0; i < H * W; ++i) a[i] -= rhs.a[i];
        return *this;
    }
    /// @brief $W\times W$ 行列 `rhs` を右から乗算する
    /// @complexity $O(HW^2)$
    constexpr StaticMatrix &operator*=(const StaticMatrix<T, W, W> &rhs) { return *this = *this * rhs; }
    /// @brief 全要素を `x` 倍する
    /// @complexity $O(HW)$
    constexpr StaticMatrix &operator*=(const T &x) {
        for (auto &e : a) e *= x;
        return *this;
    }
    /// @brief 全要素を `x` で割る
    /// @details 整数型と浮動小数点数では各要素を `/` で割る (整数型では 0 方向への切り捨て)。それ以外の型では
    /// `T(1) / x` を 1 回求めて各要素に掛ける
    /// @pre `x` が 0 でないこと (`assert`)
    /// @complexity $O(HW)$。整数型と浮動小数点数以外では他に逆元を 1 回取る
    constexpr StaticMatrix &operator/=(const T &x) {
        assert(x != T(0));
        if constexpr (std::is_arithmetic_v<T>) {
            for (auto &e : a) e /= x;
        } else {
            const T inv = T(1) / x;
            for (auto &e : a) e *= inv;
        }
        return *this;
    }

    /// @brief 全要素の符号を反転した行列を返す
    /// @complexity $O(HW)$
    constexpr StaticMatrix operator-() const {
        StaticMatrix res(*this);
        for (auto &e : res.a) e = -e;
        return res;
    }

    /// @brief 行列和を返す
    /// @complexity $O(HW)$
    constexpr StaticMatrix operator+(const StaticMatrix &rhs) const { return StaticMatrix(*this) += rhs; }
    /// @brief 行列差を返す
    /// @complexity $O(HW)$
    constexpr StaticMatrix operator-(const StaticMatrix &rhs) const { return StaticMatrix(*this) -= rhs; }
    /// @brief $W\times K$ 行列 `rhs` との積を返す
    /// @details 大きさが合わない積はコンパイルエラーになる
    /// @complexity $O(HWK)$
    template <int K>
    constexpr StaticMatrix<T, H, K> operator*(const StaticMatrix<T, W, K> &rhs) const {
        StaticMatrix<T, H, K> res;
        // 小さい行列は展開すると数倍速い。最外ループまで全部展開すると 16 次程度でコードが膨らみ逆に遅くなるので、
        // 最外ループだけ展開数を 4 に抑える
        if constexpr (requires(const T &e) {
                          { T::mod() } -> std::convertible_to<int>;
                          { e.val() } -> std::same_as<unsigned int>;
                          T::raw(0);
                      }) {
            // 32 ビットの modint は積を 64 ビットで溜め、溢れる前にだけ剰余を取る
            const std::uint64_t m = T::mod(), sq = (m - 1) * (m - 1);
            const int chunk = sq == 0 ? W : (int)std::min<std::uint64_t>(W, (~std::uint64_t(0) - m) / sq);
#pragma GCC unroll 4
            for (int i = 0; i < H; ++i) {
#pragma GCC unroll 16
                for (int j = 0; j < K; ++j) {
                    std::uint64_t acc = 0;
#pragma GCC unroll 16
                    for (int k0 = 0; k0 < W; k0 += chunk) {
                        const int k1 = std::min(W, k0 + chunk);
#pragma GCC unroll 16
                        for (int k = k0; k < k1; ++k) acc += (std::uint64_t)a[i * W + k].val() * rhs.a[k * K + j].val();
                        acc %= m;
                    }
                    res.a[i * K + j] = T::raw(acc);
                }
            }
        } else {
#pragma GCC unroll 4
            for (int i = 0; i < H; ++i) {
#pragma GCC unroll 16
                for (int k = 0; k < W; ++k) {
                    const T l = a[i * W + k];
#pragma GCC unroll 16
                    for (int j = 0; j < K; ++j) res.a[i * K + j] += l * rhs.a[k * K + j];
                }
            }
        }
        return res;
    }
    /// @brief 全要素を `x` 倍した行列を返す
    /// @complexity $O(HW)$
    constexpr StaticMatrix operator*(const T &x) const { return StaticMatrix(*this) *= x; }
    /// @brief 全要素を `x` 倍した行列を返す
    /// @complexity $O(HW)$
    friend constexpr StaticMatrix operator*(const T &x, const StaticMatrix &m) { return m * x; }
    /// @brief 全要素を `x` で割った行列を返す
    /// @pre `x` が 0 でないこと (`assert`)
    /// @complexity $O(HW)$。整数型と浮動小数点数以外では他に逆元を 1 回取る
    constexpr StaticMatrix operator/(const T &x) const { return StaticMatrix(*this) /= x; }

    /// @brief 長さ `W` の列ベクトル `rhs` を右から掛けた結果を返す
    /// @complexity $O(HW)$
    constexpr std::array<T, H> operator*(const std::array<T, W> &rhs) const {
        StaticMatrix<T, W, 1> v;
        std::copy(rhs.begin(), rhs.end(), v.a.begin());
        return (*this * v).a;
    }
    /// @brief 長さ `H` の行ベクトル `lhs` に右から掛けた結果を返す
    /// @complexity $O(HW)$
    friend constexpr std::array<T, W> operator*(const std::array<T, H> &lhs, const StaticMatrix &m) {
        std::array<T, W> res{};
        for (int i = 0; i < H; ++i) {
            for (int j = 0; j < W; ++j) res[j] += lhs[i] * m.a[i * W + j];
        }
        return res;
    }

    /// @brief 対角成分の和を返す
    /// @complexity $O(n)$
    constexpr T trace() const
    requires(H == W)
    {
        T res = T();
        for (int i = 0; i < H; ++i) res += a[i * W + i];
        return res;
    }

    /// @brief 全要素が等しいかを返す
    /// @complexity $O(HW)$
    constexpr bool operator==(const StaticMatrix &rhs) const = default;

    /// @brief 正方行列の `k` 乗を返す
    /// @pre `k` $\geq 0$ であること (`assert`)。0 乗は単位行列
    /// @complexity $O(n^3\log k)$
    constexpr StaticMatrix pow(std::int64_t k) const
    requires(H == W)
    {
        assert(k >= 0);
        StaticMatrix res = identity(), mul(*this);
        while (k > 0) {
            if (k & 1) res *= mul;
            if (k >>= 1) mul *= mul;
        }
        return res;
    }

    /// @brief 転置行列を返す
    /// @complexity $O(HW)$
    constexpr StaticMatrix<T, W, H> transposed() const {
        StaticMatrix<T, W, H> res;
        for (int i = 0; i < H; ++i) {
            for (int j = 0; j < W; ++j) res.a[j * H + i] = a[i * W + j];
        }
        return res;
    }

    /// @brief 行優先で全要素を入力ストリームから読む
    /// @complexity $O(HW)$
    friend std::istream &operator>>(std::istream &is, StaticMatrix &m) {
        for (auto &e : m.a) is >> e;
        return is;
    }
    /// @brief 各行を空白区切りで 1 行ずつ出力ストリームへ書き込む
    /// @details 各行の後に改行を書く。0 行なら何も書かない
    /// @complexity $O(HW)$
    friend std::ostream &operator<<(std::ostream &os, const StaticMatrix &m) {
        for (int i = 0; i < H; ++i) {
            for (int j = 0; j < W; ++j) os << (j ? " " : "") << m.a[i * W + j];
            os << '\n';
        }
        return os;
    }

    /// @brief 行列の全要素を標準エラー出力へ表示する
    /// @complexity $O(HW)$
    void print_debug() const {
        for (int i = 0; i < H; ++i) {
            std::cerr << "[";
            for (int j = 0; j < W; ++j) std::cerr << (j ? ", " : "") << a[i * W + j];
            std::cerr << "]\n";
        }
    }

  private:
    template <class, int, int>
    friend struct StaticMatrix;

    std::array<T, H * W> a{};
};
