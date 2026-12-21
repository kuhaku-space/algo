#pragma once
#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <concepts>
#include <cstdint>
#include <initializer_list>
#include <iostream>
#include <optional>
#include <span>
#include <type_traits>
#include <utility>
#include <vector>
#include "algebra/identity.hpp"

namespace internal {

// 行列式に要る - と / を持つ要素型。半環の要素型 (SemiringValue) には無い
template <class T>
concept subtractable_and_divisible = requires(const T &x) {
    x - x;
    x / x;
};

// 体とみなして T(1) / x で逆元を取れる要素型。整数型は除算が切り捨てになるので除く
template <class T>
concept field_like = subtractable_and_divisible<T> && !std::is_integral_v<T>;

// 長さを構築時に決める配列。要素が少なければ内部の配列に持ち、ヒープを確保しない。
// 小さい行列をセグメント木に載せるときなど、行列を大量に作り捨てる用途で確保と解放を減らす。
// 内部に持つのは自明にコピーできる型だけ (既定構築が確保を伴う型で無駄な構築をしないため)
template <class T>
class MatrixStorage {
  public:
    static constexpr std::size_t inline_capacity =
        std::is_trivially_copyable_v<T> ? std::max<std::size_t>(1, 128 / sizeof(T)) : 0;

    MatrixStorage() = default;
    explicit MatrixStorage(std::size_t _n) : n(_n) {
        if (n > inline_capacity) heap.resize(n);
    }

    std::size_t size() const { return n; }
    T *data() { return n <= inline_capacity ? buf.data() : heap.data(); }
    const T *data() const { return n <= inline_capacity ? buf.data() : heap.data(); }
    T *begin() { return data(); }
    T *end() { return data() + n; }
    const T *begin() const { return data(); }
    const T *end() const { return data() + n; }
    T &operator[](std::size_t i) { return data()[i]; }
    const T &operator[](std::size_t i) const { return data()[i]; }

    friend bool operator==(const MatrixStorage &lhs, const MatrixStorage &rhs) {
        return std::equal(lhs.begin(), lhs.end(), rhs.begin(), rhs.end());
    }

  private:
    std::size_t n = 0;
    std::array<T, inline_capacity> buf{};
    std::vector<T> heap;
};

}  // namespace internal

/// @brief 行列の四則演算・行列式・累乗・転置・階数・逆行列・連立一次方程式・特性多項式
/// @details 要素は行優先の一次元配列で持つ。自明にコピーできる要素型で合計 128
/// バイト以下なら行列の中に持ち、ヒープを確保しない。`T` には `+`・`*` が要り、`T()` を加法単位元、
/// `multiplicative_identity<T>()` (`T::identity()`・`T::one()`・`T(1)` の順) を乗法単位元とする。差・符号反転には
/// `-`、スカラー除算には `/` が要る。 行列式は `-` と `/`
/// が要り、整数型でも使える。階数・逆行列・連立一次方程式・特性多項式は `T` を体とみなして `T(1) / x`
/// で逆元を取るので、整数型や `SemiringValue` では使えない (`requires` 節で除く)。`SemiringValue`
/// を要素にすると半環の行列になる。浮動小数点数では絶対値最大の要素をピボットに選ぶが、零かどうかは `== T(0)`
/// で判定する
/// @details 0 行 0 列の行列は大きさを持たないスカラー行列 $cI$ として扱い、加減算・行列積・スカラー倍・符号反転・
/// ベクトルとの積ではどの大きさの行列とも演算できる。`Matrix()` は零行列 ($c = 0$)、`Matrix::identity()` は単位行列
/// ($c = 1$) で、`monoid::Add`・`monoid::Mul` の単位元になる。行列式・階数・逆行列などそれ以外の演算では 0 行 0 列の
/// 行列として扱う
/// @tparam T 要素の型
/// @see 大きさがコンパイル時に決まる小さい行列は、ヒープを確保しない `StaticMatrix` の方が速い
/// @complexity $r\times c$ 行列の加減算・スカラー倍・スカラー除算・転置は $O(rc)$、行列積は
/// $O(rck)$。$r\times c$ 行列の階数は $O(rc\min(r, c))$。$n\times n$ 行列の行列式・逆行列・特性多項式は
/// $O(n^3)$、k乗は $O(n^3\log k)$
template <class T>
struct Matrix {
    /// @brief 大きさを持たない零行列 (0 行 0 列) を作る
    /// @complexity $O(1)$
    Matrix() = default;
    /// @brief `n` 行 `n` 列の零行列を作る
    /// @complexity $O(n^2)$
    explicit Matrix(int n) : Matrix(n, n) {}
    /// @brief `_h` 行 `_w` 列の零行列を作る
    /// @complexity $O(hw)$
    explicit Matrix(int _h, int _w) : h(_h), w(_w), a((std::size_t)_h * _w) {}
    /// @brief 二次元配列 `v` をコピーして行列を作る
    /// @pre 各行の長さが等しいこと (`assert`)。`v` が空なら 0 行 0 列になる
    /// @complexity $O(rc)$
    explicit Matrix(const std::vector<std::vector<T>> &v)
        : h(v.size()), w(v.empty() ? 0 : v[0].size()), a((std::size_t)h * w) {
        T *p = a.data();
        for (auto &row : v) {
            assert((int)row.size() == w);
            p = std::copy(row.begin(), row.end(), p);
        }
    }

    /// @brief 二重の初期化子リスト `v` から行列を作る
    /// @pre 各行の長さが等しいこと (`assert`)。`v` が空なら 0 行 0 列になる
    /// @complexity $O(rc)$
    Matrix(std::initializer_list<std::initializer_list<T>> v)
        : h(v.size()), w(v.size() ? v.begin()->size() : 0), a((std::size_t)h * w) {
        T *p = a.data();
        for (auto &row : v) {
            assert((int)row.size() == w);
            p = std::copy(row.begin(), row.end(), p);
        }
    }

    /// @brief 大きさを持たない単位行列を返す
    /// @details どの大きさの行列に掛けても値を変えない
    /// @complexity $O(1)$
    static Matrix identity() { return scalar(multiplicative_identity<T>()); }
    /// @brief `n` 次の単位行列を返す
    /// @details `n` が 0 なら大きさを持たない単位行列を返す
    /// @complexity $O(n^2)$
    static Matrix identity(int n) {
        if (n == 0) return identity();
        Matrix res(n, n);
        const T one = multiplicative_identity<T>();
        for (int i = 0; i < n; ++i) res[i][i] = one;
        return res;
    }

    /// @brief 行数を返す
    /// @complexity $O(1)$
    int rows() const { return h; }
    /// @brief 列数を返す
    /// @complexity $O(1)$
    int cols() const { return w; }

    /// @brief `i` 行目を読み取り専用で返す
    /// @complexity $O(1)$
    std::span<const T> operator[](int i) const { return {a.data() + (std::size_t)i * w, (std::size_t)w}; }
    /// @brief `i` 行目を返す
    /// @complexity $O(1)$
    std::span<T> operator[](int i) { return {a.data() + (std::size_t)i * w, (std::size_t)w}; }

    /// @brief 同じ大きさの行列 `rhs` を要素ごとに加算する
    /// @details 片方が大きさを持たないスカラー行列 $cI$ なら、もう片方の対角成分に $c$ を足す
    /// @pre 同じ大きさであること。スカラー行列 $cI$ ($c\neq 0$) と足すなら正方行列であること (`assert`)
    /// @complexity $O(rc)$
    Matrix &operator+=(const Matrix &rhs) {
        if (rhs.is_scalar()) return add_diagonal(rhs.diag);
        if (is_scalar()) {
            const T x = diag;
            return (*this = rhs).add_diagonal(x);
        }
        assert(h == rhs.h && w == rhs.w);
        for (std::size_t i = 0; i < a.size(); ++i) a[i] += rhs.a[i];
        return *this;
    }
    /// @brief 同じ大きさの行列 `rhs` を要素ごとに減算する
    /// @details 片方が大きさを持たないスカラー行列なら `+=` と同様に対角成分で計算する
    /// @pre 同じ大きさであること。スカラー行列 $cI$ ($c\neq 0$) と引くなら正方行列であること (`assert`)
    /// @complexity $O(rc)$
    Matrix &operator-=(const Matrix &rhs) {
        if (rhs.is_scalar()) return add_diagonal(-rhs.diag);
        if (is_scalar()) {
            const T x = diag;
            return (*this = -rhs).add_diagonal(x);
        }
        assert(h == rhs.h && w == rhs.w);
        for (std::size_t i = 0; i < a.size(); ++i) a[i] -= rhs.a[i];
        return *this;
    }
    /// @brief 行列 `rhs` を右から乗算する
    /// @complexity 左辺を $r\times k$、右辺を $k\times c$ として $O(rkc)$
    Matrix &operator*=(const Matrix &rhs) { return *this = *this * rhs; }
    /// @brief 全要素を `x` 倍する
    /// @complexity $O(rc)$
    Matrix &operator*=(const T &x) {
        if (is_scalar()) diag *= x;
        for (auto &e : a) e *= x;
        return *this;
    }
    /// @brief 全要素を `x` で割る
    /// @details 整数型と浮動小数点数では各要素を `/` で割る (整数型では 0 方向への切り捨て)。それ以外の型では
    /// `T(1) / x` を 1 回求めて各要素に掛ける
    /// @pre `x` が 0 でないこと (`assert`)
    /// @complexity $O(rc)$。整数型と浮動小数点数以外では他に逆元を 1 回取る
    Matrix &operator/=(const T &x) {
        assert(x != T(0));
        if constexpr (std::is_arithmetic_v<T>) {
            if (is_scalar()) diag /= x;
            for (auto &e : a) e /= x;
        } else {
            const T inv = T(1) / x;
            if (is_scalar()) diag *= inv;
            for (auto &e : a) e *= inv;
        }
        return *this;
    }

    /// @brief 全要素の符号を反転した行列を返す
    /// @complexity $O(rc)$
    Matrix operator-() const {
        Matrix res(*this);
        if (is_scalar()) res.diag = -diag;
        for (auto &e : res.a) e = -e;
        return res;
    }

    /// @brief 行列和を返す
    /// @complexity $O(rc)$
    Matrix operator+(const Matrix &rhs) const { return Matrix(*this) += rhs; }
    /// @brief 行列差を返す
    /// @complexity $O(rc)$
    Matrix operator-(const Matrix &rhs) const { return Matrix(*this) -= rhs; }
    /// @brief 行列積を返す
    /// @details 片方が大きさを持たないスカラー行列 $cI$ なら、もう片方の各要素に $c$ を掛ける
    /// @pre 左辺の列数と右辺の行数が等しいこと (`assert`)
    /// @complexity 左辺を $r\times k$、右辺を $k\times c$ として $O(rkc)$
    Matrix operator*(const Matrix &rhs) const {
        if (is_scalar()) {
            if (rhs.is_scalar()) return scalar(diag * rhs.diag);
            Matrix res(rhs);
            for (auto &e : res.a) e = diag * e;
            return res;
        }
        if (rhs.is_scalar()) return *this * rhs.diag;
        assert(w == rhs.h);
        const int x = h, y = rhs.w, z = w;
        Matrix res(x, y);
        if constexpr (requires(const T &e) {
                          { T::mod() } -> std::convertible_to<int>;
                          { e.val() } -> std::same_as<unsigned int>;
                          T::raw(0);
                      }) {
            // 32 ビットの modint は積を 64 ビットで溜め、溢れる前にだけ剰余を取る
            const std::uint64_t m = T::mod(), sq = (m - 1) * (m - 1);
            const int chunk = sq == 0 ? z : (int)std::min<std::uint64_t>(z, (~std::uint64_t(0) - m) / sq);
            // 列数が小さければ作業領域をスタックに置き、確保を避ける
            constexpr int stack_cols = 64;
            std::array<std::uint64_t, stack_cols> stack_acc;
            std::vector<std::uint64_t> heap_acc;
            std::uint64_t *acc = stack_acc.data();
            if (y > stack_cols) {
                heap_acc.resize(y);
                acc = heap_acc.data();
            }
            for (int i = 0; i < x; ++i) {
                std::fill(acc, acc + y, 0);
                for (int k0 = 0; k0 < z; k0 += chunk) {
                    const int k1 = std::min(z, k0 + chunk);
                    for (int k = k0; k < k1; ++k) {
                        const std::uint64_t l = a[(std::size_t)i * z + k].val();
                        const T *row = rhs.a.data() + (std::size_t)k * y;
                        for (int j = 0; j < y; ++j) acc[j] += l * row[j].val();
                    }
                    for (int j = 0; j < y; ++j) acc[j] %= m;
                }
                T *out = res.a.data() + (std::size_t)i * y;
                for (int j = 0; j < y; ++j) out[j] = T::raw(acc[j]);
            }
        } else {
            for (int i = 0; i < x; ++i) {
                T *out = res.a.data() + (std::size_t)i * y;
                for (int k = 0; k < z; ++k) {
                    const T l = a[(std::size_t)i * z + k];
                    const T *row = rhs.a.data() + (std::size_t)k * y;
                    for (int j = 0; j < y; ++j) out[j] += l * row[j];
                }
            }
        }
        return res;
    }
    /// @brief 全要素を `x` 倍した行列を返す
    /// @complexity $O(rc)$
    Matrix operator*(const T &x) const { return Matrix(*this) *= x; }
    /// @brief 全要素を `x` 倍した行列を返す
    /// @complexity $O(rc)$
    friend Matrix operator*(const T &x, const Matrix &m) { return m * x; }
    /// @brief 全要素を `x` で割った行列を返す
    /// @pre `x` が 0 でないこと (`assert`)
    /// @complexity $O(rc)$。整数型と浮動小数点数以外では他に逆元を 1 回取る
    Matrix operator/(const T &x) const { return Matrix(*this) /= x; }

    /// @brief 列ベクトル `rhs` を右から掛けた結果を返す
    /// @details 大きさを持たないスカラー行列 $cI$ なら各要素に $c$ を掛ける
    /// @pre `rhs` の長さが列数と等しいこと (`assert`)
    /// @complexity $O(rc)$
    std::vector<T> operator*(const std::vector<T> &rhs) const {
        if (is_scalar()) {
            std::vector<T> res(rhs);
            for (auto &e : res) e = diag * e;
            return res;
        }
        assert(w == (int)rhs.size());
        std::vector<T> res(h);
        for (int i = 0; i < h; ++i) {
            const T *row = a.data() + (std::size_t)i * w;
            for (int j = 0; j < w; ++j) res[i] += row[j] * rhs[j];
        }
        return res;
    }

    /// @brief 対角成分の和を返す
    /// @pre 正方行列であること (`assert`)
    /// @complexity $O(n)$
    T trace() const {
        assert(h == w);
        T res = T();
        for (int i = 0; i < h; ++i) res += a[(std::size_t)i * w + i];
        return res;
    }

    /// @brief 大きさと全要素が等しいかを返す
    /// @details 大きさを持たないスカラー行列は $c$ が等しいときだけ等しい (大きさを持つ行列とは等しくない)
    /// @complexity $O(rc)$
    bool operator==(const Matrix &rhs) const = default;

    /// @brief 正方行列の行列式を返す
    /// @details 0 行 0 列の行列では `1` を返す。`T` が整数型なら Bareiss
    /// 法で割り算を整数の割り切れる除算だけにし、それ以外は `T` を体とみなして `T(1) / x`
    /// で逆元を取る。浮動小数点数では絶対値最大の要素をピボットに選ぶ
    /// @warning 整数型では途中の値が、部分行列の行列式 2 つの積の大きさになるので、それが `T` に収まる必要がある
    /// @pre 正方行列であること (`assert`)
    /// @complexity $O(n^3)$。体では他に逆元を $n$ 回取る
    T det() const
    requires internal::subtractable_and_divisible<T>
    {
        assert(h == w);
        const int n = h;
        std::vector<T> b(a.begin(), a.end());
        auto u = [&](int i, int j) -> T & { return b[(std::size_t)i * n + j]; };
        bool negative = false;
        // i 列目の i 行目以降から非零のピボットを選んで i 行目へ移す。無ければ false
        auto select_pivot = [&](int i) {
            const int p = find_pivot(b, n, i, i, n);
            if (p < 0) return false;
            if (p != i) {
                std::swap_ranges(&u(p, 0), &u(p, 0) + n, &u(i, 0));
                negative = !negative;
            }
            return true;
        };
        if constexpr (std::is_integral_v<T>) {
            // Bareiss 法: 消去後の u(k, j) は部分行列の行列式になり、直前のピボットで必ず割り切れる
            T prev = 1;
            for (int i = 0; i < n; ++i) {
                if (!select_pivot(i)) return T(0);
                for (int k = i + 1; k < n; ++k) {
                    for (int j = i + 1; j < n; ++j) u(k, j) = (u(k, j) * u(i, i) - u(k, i) * u(i, j)) / prev;
                }
                prev = u(i, i);
            }
            if (n == 0) return T(1);
            return negative ? -u(n - 1, n - 1) : u(n - 1, n - 1);
        } else {
            T ans = 1;
            for (int i = 0; i < n; ++i) {
                if (!select_pivot(i)) return T(0);
                ans *= u(i, i);
                const T inv = T(1) / u(i, i);
                for (int k = i + 1; k < n; ++k) {
                    if (u(k, i) == T(0)) continue;
                    const T c = u(k, i) * inv;
                    for (int j = i + 1; j < n; ++j) u(k, j) -= c * u(i, j);
                }
            }
            return negative ? -ans : ans;
        }
    }

    /// @brief 階数を返す
    /// @complexity $O(rc\min(r, c))$
    int rank() const
    requires internal::field_like<T>
    {
        std::vector<T> b(a.begin(), a.end());
        return row_reduce(b, h, w, w, false).size();
    }

    /// @brief 逆行列を返す
    /// @return 正則でなければ `std::nullopt`
    /// @pre 正方行列であること (`assert`)
    /// @complexity $O(n^3)$
    std::optional<Matrix> inv() const
    requires internal::field_like<T>
    {
        assert(h == w);
        const int n = h;
        // [A | I] を被約階段行列にすると [I | A^{-1}] になる
        std::vector<T> b((std::size_t)n * 2 * n);
        for (int i = 0; i < n; ++i) {
            std::copy_n(a.begin() + (std::size_t)i * n, n, b.begin() + (std::size_t)i * 2 * n);
            b[(std::size_t)i * 2 * n + n + i] = T(1);
        }
        if ((int)row_reduce(b, n, 2 * n, n, true).size() < n) return std::nullopt;
        Matrix res(n, n);
        for (int i = 0; i < n; ++i) {
            std::copy_n(b.begin() + (std::size_t)i * 2 * n + n, n, res.a.begin() + (std::size_t)i * n);
        }
        return res;
    }

    /// @brief 連立一次方程式 $Ax = b$ の解を返す
    /// @return 解が無ければ `std::nullopt`。あれば、解の 1 つ $x$ と、$Ay = 0$ の解空間の基底の組。解全体は
    /// $x$ に基底の一次結合を足したもの
    /// @pre `rhs` の長さが行数と等しいこと (`assert`)
    /// @complexity $O(rc\min(r, c))$
    std::optional<std::pair<std::vector<T>, std::vector<std::vector<T>>>> solve(const std::vector<T> &rhs) const
    requires internal::field_like<T>
    {
        assert((int)rhs.size() == h);
        // [A | b] を左 w 列で被約階段行列にする
        std::vector<T> b((std::size_t)h * (w + 1));
        for (int i = 0; i < h; ++i) {
            std::copy_n(a.begin() + (std::size_t)i * w, w, b.begin() + (std::size_t)i * (w + 1));
            b[(std::size_t)i * (w + 1) + w] = rhs[i];
        }
        const std::vector<int> pivots = row_reduce(b, h, w + 1, w, true);
        const int r = pivots.size();
        // ピボットの無い行は左 w 列がすべて 0 なので、右辺も 0 でなければ矛盾する
        for (int i = r; i < h; ++i) {
            if (b[(std::size_t)i * (w + 1) + w] != T(0)) return std::nullopt;
        }
        std::vector<T> x(w);
        for (int i = 0; i < r; ++i) x[pivots[i]] = b[(std::size_t)i * (w + 1) + w];
        // ピボットでない列 f ごとに、その変数を 1、他の自由変数を 0 とした斉次解を作る
        std::vector<std::vector<T>> basis;
        std::vector<bool> is_pivot(w);
        for (int c : pivots) is_pivot[c] = true;
        for (int f = 0; f < w; ++f) {
            if (is_pivot[f]) continue;
            std::vector<T> d(w);
            d[f] = T(1);
            for (int i = 0; i < r; ++i) d[pivots[i]] = -b[(std::size_t)i * (w + 1) + f];
            basis.push_back(std::move(d));
        }
        return std::make_pair(std::move(x), std::move(basis));
    }

    /// @brief 特性多項式 $\det(xI - A)$ の係数を次数の低い順に返す
    /// @details 長さは $n + 1$ で、最高次の係数は `1`。0 行 0 列の行列では `{1}` を返す
    /// @pre 正方行列であること (`assert`)
    /// @complexity $O(n^3)$
    std::vector<T> characteristic_polynomial() const
    requires internal::field_like<T>
    {
        assert(h == w);
        const int n = h;
        std::vector<T> b(a.begin(), a.end());
        auto u = [&](int i, int j) -> T & { return b[(std::size_t)i * n + j]; };
        // 相似変換で上 Hessenberg 行列 (i > j + 1 で u(i, j) = 0) にする
        for (int j = 0; j + 2 < n; ++j) {
            const int p = find_pivot(b, n, j, j + 1, n);
            if (p < 0) continue;
            if (p != j + 1) {
                std::swap_ranges(&u(p, 0), &u(p, 0) + n, &u(j + 1, 0));
                for (int i = 0; i < n; ++i) std::swap(u(i, p), u(i, j + 1));
            }
            const T inv = T(1) / u(j + 1, j);
            for (int k = j + 2; k < n; ++k) {
                if (u(k, j) == T(0)) continue;
                // k 行目から (j + 1) 行目の f 倍を引き、逆変換として k 列目の f 倍を (j + 1) 列目に足す
                const T f = u(k, j) * inv;
                for (int l = j; l < n; ++l) u(k, l) -= f * u(j + 1, l);
                for (int i = 0; i < n; ++i) u(i, j + 1) += f * u(i, k);
            }
        }
        // p[i] は左上 i 次の主小行列の特性多項式。最後の列で余因子展開して漸化式を立てる
        std::vector<std::vector<T>> p(n + 1);
        p[0] = {T(1)};
        for (int i = 0; i < n; ++i) {
            p[i + 1].assign(i + 2, T(0));
            for (int k = 0; k <= i; ++k) {
                p[i + 1][k + 1] += p[i][k];
                p[i + 1][k] -= u(i, i) * p[i][k];
            }
            T t = T(1);
            for (int j = i - 1; j >= 0; --j) {
                t *= u(j + 1, j);
                if (t == T(0)) break;
                const T f = t * u(j, i);
                for (int k = 0; k <= j; ++k) p[i + 1][k] -= f * p[j][k];
            }
        }
        return p[n];
    }

    /// @brief 正方行列の `k` 乗を返す
    /// @pre 正方行列であり、`k` $\geq 0$ であること (`assert`)。0 乗は単位行列
    /// @complexity $O(n^3\log k)$
    Matrix pow(std::int64_t k) const {
        assert(h == w && k >= 0);
        Matrix res = identity(h), mul(*this);
        while (k > 0) {
            if (k & 1) res *= mul;
            if (k >>= 1) mul *= mul;
        }
        return res;
    }

    /// @brief 転置行列を返す
    /// @complexity $O(rc)$
    Matrix transposed() const {
        if (is_scalar()) return *this;
        Matrix res(w, h);
        for (int i = 0; i < h; ++i) {
            for (int j = 0; j < w; ++j) res.a[(std::size_t)j * h + i] = a[(std::size_t)i * w + j];
        }
        return res;
    }

    /// @brief 行優先で全要素を入力ストリームから読む
    /// @details 大きさは先に決めておく
    /// @complexity $O(rc)$
    friend std::istream &operator>>(std::istream &is, Matrix &m) {
        for (auto &e : m.a) is >> e;
        return is;
    }
    /// @brief 各行を空白区切りで 1 行ずつ出力ストリームへ書き込む
    /// @details 各行の後に改行を書く。0 行なら何も書かない
    /// @complexity $O(rc)$
    friend std::ostream &operator<<(std::ostream &os, const Matrix &m) {
        for (int i = 0; i < m.h; ++i) {
            for (int j = 0; j < m.w; ++j) os << (j ? " " : "") << m.a[(std::size_t)i * m.w + j];
            os << '\n';
        }
        return os;
    }

    /// @brief 行列の全要素を標準エラー出力へ表示する
    /// @complexity $O(rc)$
    void print_debug() const {
        for (int i = 0; i < h; ++i) {
            std::cerr << "[";
            for (int j = 0; j < w; ++j) std::cerr << (j ? ", " : "") << a[(std::size_t)i * w + j];
            std::cerr << "]\n";
        }
    }

  private:
    int h = 0, w = 0;
    internal::MatrixStorage<T> a;
    // 0 行 0 列のとき、大きさを持たないスカラー行列 cI の c。それ以外では常に T()
    T diag = T();

    // 大きさを持たないスカラー行列か
    bool is_scalar() const { return h == 0 && w == 0; }
    // 大きさを持たないスカラー行列 xI を返す
    static Matrix scalar(const T &x) {
        Matrix res;
        res.diag = x;
        return res;
    }
    // 対角成分に x を足す。大きさを持たないなら c に足す。x が 0 なら正方行列でなくてよい
    Matrix &add_diagonal(const T &x) {
        if (is_scalar()) {
            diag += x;
        } else if (!(x == T())) {
            assert(h == w);
            for (int i = 0; i < h; ++i) a[(std::size_t)i * w + i] += x;
        }
        return *this;
    }

    // 行優先の w 列の配列 b で、c 列目の [from, to) 行目から非零のピボットの行を返す。無ければ -1。
    // 浮動小数点数では絶対値が最大のものを選ぶ
    static int find_pivot(const std::vector<T> &b, int w, int c, int from, int to) {
        int p = -1;
        for (int i = from; i < to; ++i) {
            const T &x = b[(std::size_t)i * w + c];
            if (x == T(0)) continue;
            if constexpr (std::is_floating_point_v<T>) {
                if (p < 0 || std::abs(x) > std::abs(b[(std::size_t)p * w + c])) p = i;
            } else {
                return i;
            }
        }
        return p;
    }

    // h 行 w 列の b を、左 cols 列にピボットを取る行基本変形で階段行列にし、ピボットの列を上の行から順に返す
    // (個数が階数)。reduced なら被約階段行列 (ピボットは 1、ピボットの列の他の要素は 0) にする
    static std::vector<int> row_reduce(std::vector<T> &b, int h, int w, int cols, bool reduced) {
        std::vector<int> pivots;
        for (int c = 0, r = 0; c < cols && r < h; ++c) {
            const int p = find_pivot(b, w, c, r, h);
            if (p < 0) continue;
            T *row = b.data() + (std::size_t)r * w;
            // c 列より左はピボットの行も含めて 0 なので、c 列目から先だけを扱う
            if (p != r) std::swap_ranges(row + c, row + w, b.data() + (std::size_t)p * w + c);
            const T inv = T(1) / row[c];
            if (reduced) {
                for (int j = c; j < w; ++j) row[j] *= inv;
            }
            for (int k = reduced ? 0 : r + 1; k < h; ++k) {
                if (k == r) continue;
                T *other = b.data() + (std::size_t)k * w;
                if (other[c] == T(0)) continue;
                const T f = reduced ? other[c] : other[c] * inv;
                for (int j = c; j < w; ++j) other[j] -= f * row[j];
            }
            pivots.push_back(c);
            ++r;
        }
        return pivots;
    }
};
