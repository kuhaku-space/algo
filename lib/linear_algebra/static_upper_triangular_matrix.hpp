#pragma once
#include <algorithm>
#include <array>
#include <cassert>
#include <concepts>
#include <cstdint>
#include <initializer_list>
#include <iostream>
#include <type_traits>
#include "algebra/identity.hpp"
#include "linear_algebra/static_matrix.hpp"

template <class T, int N>
struct StaticLowerTriangularMatrix;

/// @brief 大きさがコンパイル時に決まる上三角行列の四則演算・累乗
/// @details 対角成分より上の $n(n+1)/2$ 個だけを `std::array` に行優先で詰めて持つ。積は $i\leq k\leq j$ の項だけを
/// 計算するので、乗算回数が `StaticMatrix` の約 $1/6$ になる。上三角行列どうしの和・差・積は上三角行列なので、
/// 遷移が後ろの状態へしか進まない DP の遷移行列をセグメント木に載せる用途に向く。
/// `T` には `+`・`*` が要り、`T()` を加法単位元、`multiplicative_identity<T>()`
/// (`T::identity()`・`T::one()`・`T(1)` の順) を乗法単位元とする。
/// 差・符号反転には `-`、スカラー除算には `/` が要る
/// @tparam T 要素の型
/// @tparam N 行数・列数
/// @code
/// #include <iostream>
/// #include "linear_algebra/static_upper_triangular_matrix.hpp"
///
/// int main() {
///     // 行ベクトル (1, x) に右から掛けると (1, a x + b) になる
///     auto affine = [](long long a, long long b) {
///         StaticUpperTriangularMatrix<long long, 2> m;
///         m(0, 0) = 1, m(0, 1) = b, m(1, 1) = a;
///         return m;
///     };
///     // x -> 2x + 1 の後に x -> 3x + 4 を適用する
///     auto m = affine(2, 1) * affine(3, 4);
///     std::cout << m(1, 1) << ' ' << m(0, 1) << '\n';
///     // 10 回繰り返すと x -> 1024x + 1023
///     auto p = affine(2, 1).pow(10);
///     std::cout << p(1, 1) << ' ' << p(0, 1) << '\n';
/// }
/// @endcode
/// @complexity 加減算・スカラー倍・スカラー除算は $O(n^2)$、積は $O(n^3)$ (乗算は約 $n^3/6$ 回)、$k$ 乗は
/// $O(n^3\log k)$
template <class T, int N>
struct StaticUpperTriangularMatrix {
    static_assert(N >= 0);

    /// @brief 零行列を作る
    /// @complexity $O(n^2)$
    constexpr StaticUpperTriangularMatrix() = default;
    /// @brief 各行の対角成分から右の要素を並べた初期化子リスト `v` から行列を作る
    /// @details `i` 行目には $(i, i), (i, i + 1), \dots, (i, n - 1)$ 成分を並べる
    /// @pre `v` が `N` 行で、`i` 行目の長さが $n - i$ であること (`assert`)
    /// @complexity $O(n^2)$
    constexpr StaticUpperTriangularMatrix(std::initializer_list<std::initializer_list<T>> v) {
        assert((int)v.size() == N);
        auto it = a.begin();
        int i = 0;
        for (auto &row : v) {
            assert((int)row.size() == N - i);
            it = std::copy(row.begin(), row.end(), it);
            ++i;
        }
    }
    /// @brief 正方行列 `m` の上三角部分から行列を作る
    /// @pre `m` の対角成分より下がすべて `T()` であること (`assert`)
    /// @complexity $O(n^2)$
    constexpr explicit StaticUpperTriangularMatrix(const StaticMatrix<T, N, N> &m) {
        for (int i = 0; i < N; ++i) {
            for (int j = 0; j < i; ++j) assert(m[i][j] == T());
            for (int j = i; j < N; ++j) a[offset(i) + j - i] = m[i][j];
        }
    }

    /// @brief 単位行列を返す
    /// @complexity $O(n^2)$
    static constexpr StaticUpperTriangularMatrix identity() {
        StaticUpperTriangularMatrix res;
        const T one = multiplicative_identity<T>();
        for (int i = 0; i < N; ++i) res.a[offset(i)] = one;
        return res;
    }

    /// @brief 行数を返す
    /// @complexity $O(1)$
    static constexpr int rows() { return N; }
    /// @brief 列数を返す
    /// @complexity $O(1)$
    static constexpr int cols() { return N; }

    /// @brief $(i, j)$ 成分を読み取り専用で返す
    /// @pre $0\leq i\leq j<n$ であること (`assert`)。対角成分より下は `get` で読む
    /// @complexity $O(1)$
    constexpr const T &operator()(int i, int j) const {
        assert(0 <= i && i <= j && j < N);
        return a[offset(i) + j - i];
    }
    /// @brief $(i, j)$ 成分を返す
    /// @pre $0\leq i\leq j<n$ であること (`assert`)
    /// @complexity $O(1)$
    constexpr T &operator()(int i, int j) {
        assert(0 <= i && i <= j && j < N);
        return a[offset(i) + j - i];
    }
    /// @brief $(i, j)$ 成分の値を返す
    /// @details $i>j$ なら `T()` を返す
    /// @pre $0\leq i, j<n$ であること (`assert`)
    /// @complexity $O(1)$
    constexpr T get(int i, int j) const {
        assert(0 <= i && i < N && 0 <= j && j < N);
        return i <= j ? a[offset(i) + j - i] : T();
    }

    /// @brief 行列 `rhs` を要素ごとに加算する
    /// @complexity $O(n^2)$
    constexpr StaticUpperTriangularMatrix &operator+=(const StaticUpperTriangularMatrix &rhs) {
        for (int i = 0; i < S; ++i) a[i] += rhs.a[i];
        return *this;
    }
    /// @brief 行列 `rhs` を要素ごとに減算する
    /// @complexity $O(n^2)$
    constexpr StaticUpperTriangularMatrix &operator-=(const StaticUpperTriangularMatrix &rhs) {
        for (int i = 0; i < S; ++i) a[i] -= rhs.a[i];
        return *this;
    }
    /// @brief 行列 `rhs` を右から乗算する
    /// @complexity $O(n^3)$ (乗算は約 $n^3/6$ 回)
    constexpr StaticUpperTriangularMatrix &operator*=(const StaticUpperTriangularMatrix &rhs) {
        return *this = *this * rhs;
    }
    /// @brief 全要素を `x` 倍する
    /// @complexity $O(n^2)$
    constexpr StaticUpperTriangularMatrix &operator*=(const T &x) {
        for (auto &e : a) e *= x;
        return *this;
    }
    /// @brief 全要素を `x` で割る
    /// @details 整数型と浮動小数点数では各要素を `/` で割る (整数型では 0 方向への切り捨て)。それ以外の型では
    /// `T(1) / x` を 1 回求めて各要素に掛ける
    /// @pre `x` が 0 でないこと (`assert`)
    /// @complexity $O(n^2)$。整数型と浮動小数点数以外では他に逆元を 1 回取る
    constexpr StaticUpperTriangularMatrix &operator/=(const T &x) {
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
    /// @complexity $O(n^2)$
    constexpr StaticUpperTriangularMatrix operator-() const {
        StaticUpperTriangularMatrix res(*this);
        for (auto &e : res.a) e = -e;
        return res;
    }

    /// @brief 行列和を返す
    /// @complexity $O(n^2)$
    constexpr StaticUpperTriangularMatrix operator+(const StaticUpperTriangularMatrix &rhs) const {
        return StaticUpperTriangularMatrix(*this) += rhs;
    }
    /// @brief 行列差を返す
    /// @complexity $O(n^2)$
    constexpr StaticUpperTriangularMatrix operator-(const StaticUpperTriangularMatrix &rhs) const {
        return StaticUpperTriangularMatrix(*this) -= rhs;
    }
    /// @brief 行列積を返す
    /// @complexity $O(n^3)$ (乗算は約 $n^3/6$ 回)
    constexpr StaticUpperTriangularMatrix operator*(const StaticUpperTriangularMatrix &rhs) const {
        StaticUpperTriangularMatrix res;
        if constexpr (is_modint32) {
            const std::uint64_t m = T::mod(), sq = (m - 1) * (m - 1);
            const std::uint64_t chunk = sq == 0 ? N + 1 : (~std::uint64_t(0) - m) / sq;
            std::array<std::uint64_t, N> acc;
#pragma GCC unroll 16
            for (int i = 0; i < N; ++i) {
                const int oi = offset(i) - i;
                for (int j = i; j < N; ++j) acc[j] = 0;
                std::uint64_t cnt = 0;
#pragma GCC unroll 16
                for (int k = i; k < N; ++k) {
                    const std::uint64_t l = a[oi + k].val();
                    const int ok = offset(k) - k;
#pragma GCC unroll 16
                    for (int j = k; j < N; ++j) acc[j] += l * rhs.a[ok + j].val();
                    if (++cnt == chunk) {
                        for (int j = k; j < N; ++j) acc[j] %= m;
                        cnt = 0;
                    }
                }
#pragma GCC unroll 16
                for (int j = i; j < N; ++j) res.a[oi + j] = T::raw(acc[j] % m);
            }
        } else {
#pragma GCC unroll 16
            for (int i = 0; i < N; ++i) {
                const int oi = offset(i) - i;
#pragma GCC unroll 16
                for (int k = i; k < N; ++k) {
                    const T l = a[oi + k];
                    const int ok = offset(k) - k;
#pragma GCC unroll 16
                    for (int j = k; j < N; ++j) res.a[oi + j] += l * rhs.a[ok + j];
                }
            }
        }
        return res;
    }
    /// @brief 全要素を `x` 倍した行列を返す
    /// @complexity $O(n^2)$
    constexpr StaticUpperTriangularMatrix operator*(const T &x) const {
        return StaticUpperTriangularMatrix(*this) *= x;
    }
    /// @brief 全要素を `x` 倍した行列を返す
    /// @complexity $O(n^2)$
    friend constexpr StaticUpperTriangularMatrix operator*(const T &x, const StaticUpperTriangularMatrix &m) {
        return m * x;
    }
    /// @brief 全要素を `x` で割った行列を返す
    /// @pre `x` が 0 でないこと (`assert`)
    /// @complexity $O(n^2)$。整数型と浮動小数点数以外では他に逆元を 1 回取る
    constexpr StaticUpperTriangularMatrix operator/(const T &x) const {
        return StaticUpperTriangularMatrix(*this) /= x;
    }

    /// @brief 長さ `N` の列ベクトル `rhs` を右から掛けた結果を返す
    /// @complexity $O(n^2)$
    constexpr std::array<T, N> operator*(const std::array<T, N> &rhs) const {
        std::array<T, N> res{};
        if constexpr (is_modint32) {
            const std::uint64_t m = T::mod(), sq = (m - 1) * (m - 1);
            const std::uint64_t chunk = sq == 0 ? N + 1 : (~std::uint64_t(0) - m) / sq;
            for (int i = 0; i < N; ++i) {
                const int oi = offset(i) - i;
                std::uint64_t acc = 0, cnt = 0;
                for (int j = i; j < N; ++j) {
                    acc += std::uint64_t(a[oi + j].val()) * rhs[j].val();
                    if (++cnt == chunk) acc %= m, cnt = 0;
                }
                res[i] = T::raw(acc % m);
            }
        } else {
            for (int i = 0; i < N; ++i) {
                const int oi = offset(i) - i;
                for (int j = i; j < N; ++j) res[i] += a[oi + j] * rhs[j];
            }
        }
        return res;
    }
    /// @brief 長さ `N` の行ベクトル `lhs` に右から掛けた結果を返す
    /// @complexity $O(n^2)$
    friend constexpr std::array<T, N> operator*(const std::array<T, N> &lhs, const StaticUpperTriangularMatrix &m) {
        std::array<T, N> res{};
        if constexpr (is_modint32) {
            const std::uint64_t md = T::mod(), sq = (md - 1) * (md - 1);
            const std::uint64_t chunk = sq == 0 ? N + 1 : (~std::uint64_t(0) - md) / sq;
            std::array<std::uint64_t, N> acc{};
            std::uint64_t cnt = 0;
            for (int i = 0; i < N; ++i) {
                const std::uint64_t l = lhs[i].val();
                const int oi = offset(i) - i;
                for (int j = i; j < N; ++j) acc[j] += l * m.a[oi + j].val();
                if (++cnt == chunk) {
                    for (int j = i; j < N; ++j) acc[j] %= md;
                    cnt = 0;
                }
            }
            for (int j = 0; j < N; ++j) res[j] = T::raw(acc[j] % md);
        } else {
            for (int i = 0; i < N; ++i) {
                const int oi = offset(i) - i;
                for (int j = i; j < N; ++j) res[j] += lhs[i] * m.a[oi + j];
            }
        }
        return res;
    }

    /// @brief 対角成分の和を返す
    /// @complexity $O(n)$
    constexpr T trace() const {
        T res = T();
        for (int i = 0; i < N; ++i) res += a[offset(i)];
        return res;
    }
    /// @brief 行列式 (対角成分の積) を返す
    /// @details 0 次なら乗法単位元を返す
    /// @complexity $O(n)$
    constexpr T det() const {
        T res = multiplicative_identity<T>();
        for (int i = 0; i < N; ++i) res *= a[offset(i)];
        return res;
    }

    /// @brief 全要素が等しいかを返す
    /// @complexity $O(n^2)$
    constexpr bool operator==(const StaticUpperTriangularMatrix &rhs) const = default;

    /// @brief `k` 乗を返す
    /// @pre `k` $\geq 0$ であること (`assert`)。0 乗は単位行列
    /// @complexity $O(n^3\log k)$ (乗算は約 $(n^3/6)\log k$ 回)
    constexpr StaticUpperTriangularMatrix pow(std::int64_t k) const {
        assert(k >= 0);
        StaticUpperTriangularMatrix res = identity(), mul(*this);
        while (k > 0) {
            if (k & 1) res *= mul;
            if (k >>= 1) mul *= mul;
        }
        return res;
    }

    /// @brief 同じ値の `StaticMatrix` を返す
    /// @complexity $O(n^2)$
    constexpr StaticMatrix<T, N, N> to_matrix() const {
        StaticMatrix<T, N, N> res;
        for (int i = 0; i < N; ++i) {
            for (int j = i; j < N; ++j) res[i][j] = a[offset(i) + j - i];
        }
        return res;
    }

    /// @brief 転置した下三角行列を返す
    /// @complexity $O(n^2)$
    constexpr StaticLowerTriangularMatrix<T, N> transposed() const {
        StaticLowerTriangularMatrix<T, N> res;
        for (int i = 0; i < N; ++i) {
            for (int j = i; j < N; ++j) res(j, i) = (*this)(i, j);
        }
        return res;
    }

    /// @brief 各行の対角成分から右の要素を、行優先で入力ストリームから読む
    /// @complexity $O(n^2)$
    friend std::istream &operator>>(std::istream &is, StaticUpperTriangularMatrix &m) {
        for (auto &e : m.a) is >> e;
        return is;
    }
    /// @brief 対角成分より下の `T()` を含めた各行を空白区切りで 1 行ずつ出力ストリームへ書き込む
    /// @details 各行の後に改行を書く。0 行なら何も書かない
    /// @complexity $O(n^2)$
    friend std::ostream &operator<<(std::ostream &os, const StaticUpperTriangularMatrix &m) {
        for (int i = 0; i < N; ++i) {
            for (int j = 0; j < N; ++j) os << (j ? " " : "") << m.get(i, j);
            os << '\n';
        }
        return os;
    }

  private:
    static constexpr int S = N * (N + 1) / 2;
    // 32 ビットの modint は積を 64 ビットで溜め、溢れる前にだけ剰余を取る
    static constexpr bool is_modint32 = requires(const T &e) {
        { T::mod() } -> std::convertible_to<int>;
        { e.val() } -> std::same_as<unsigned int>;
        T::raw(0);
    };

    std::array<T, S> a{};

    // i 行目の対角成分の位置
    static constexpr int offset(int i) { return i * N - i * (i - 1) / 2; }
};

// transposed の戻り値の型を完全型にする
#include "linear_algebra/static_lower_triangular_matrix.hpp"
