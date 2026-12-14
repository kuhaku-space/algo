#pragma once
#include <algorithm>
#include <cassert>
#include <cmath>
#include <concepts>
#include <cstdint>
#include <iostream>
#include <span>
#include <type_traits>
#include <utility>
#include <vector>

/// @brief 行列の四則演算・行列式・累乗・転置
/// @details 要素は行優先の一次元配列で持つ。`T` には `+`・`-`・`*`・`T(0)`・`T(1)` が要る
/// @tparam T 要素の型
/// @complexity $r\times c$ 行列の加減算・スカラー倍・転置は $O(rc)$、行列積は
/// $O(rck)$。$n\times n$ 行列の行列式は $O(n^3)$、k乗は $O(n^3\log k)$
template <class T>
struct Matrix {
    /// @brief 0 行 0 列の行列を作る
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
    explicit Matrix(const std::vector<std::vector<T>> &v) : h(v.size()), w(v.empty() ? 0 : v[0].size()) {
        a.reserve((std::size_t)h * w);
        for (auto &row : v) {
            assert((int)row.size() == w);
            a.insert(a.end(), row.begin(), row.end());
        }
    }

    /// @brief `n` 次の単位行列を返す
    /// @complexity $O(n^2)$
    static Matrix identity(int n) {
        Matrix res(n, n);
        for (int i = 0; i < n; ++i) res[i][i] = T(1);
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
    /// @complexity $O(rc)$
    Matrix &operator+=(const Matrix &rhs) {
        assert(h == rhs.h && w == rhs.w);
        for (std::size_t i = 0; i < a.size(); ++i) a[i] += rhs.a[i];
        return *this;
    }
    /// @brief 同じ大きさの行列 `rhs` を要素ごとに減算する
    /// @complexity $O(rc)$
    Matrix &operator-=(const Matrix &rhs) {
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
        for (auto &e : a) e *= x;
        return *this;
    }

    /// @brief 全要素の符号を反転した行列を返す
    /// @complexity $O(rc)$
    Matrix operator-() const {
        Matrix res(*this);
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
    /// @pre 左辺の列数と右辺の行数が等しいこと (`assert`)
    /// @complexity 左辺を $r\times k$、右辺を $k\times c$ として $O(rkc)$
    Matrix operator*(const Matrix &rhs) const {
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
            std::vector<std::uint64_t> acc(y);
            for (int i = 0; i < x; ++i) {
                std::fill(acc.begin(), acc.end(), 0);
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

    /// @brief 列ベクトル `rhs` を右から掛けた結果を返す
    /// @pre `rhs` の長さが列数と等しいこと (`assert`)
    /// @complexity $O(rc)$
    std::vector<T> operator*(const std::vector<T> &rhs) const {
        assert(w == (int)rhs.size());
        std::vector<T> res(h);
        for (int i = 0; i < h; ++i) {
            const T *row = a.data() + (std::size_t)i * w;
            for (int j = 0; j < w; ++j) res[i] += row[j] * rhs[j];
        }
        return res;
    }

    /// @brief 大きさと全要素が等しいかを返す
    /// @complexity $O(rc)$
    bool operator==(const Matrix &rhs) const = default;

    /// @brief 正方行列の行列式を返す
    /// @details 0 行 0 列の行列では `1` を返す。`T` が整数型なら Bareiss
    /// 法で割り算を整数の割り切れる除算だけにし、それ以外は `T` を体とみなして `T(1) / x`
    /// で逆元を取る。浮動小数点数では絶対値最大の要素をピボットに選ぶ
    /// @warning 整数型では途中の値が、部分行列の行列式 2 つの積の大きさになるので、それが `T` に収まる必要がある
    /// @pre 正方行列であること (`assert`)
    /// @complexity $O(n^3)$。体では他に逆元を $n$ 回取る
    T det() const {
        assert(h == w);
        const int n = h;
        std::vector<T> b(a);
        auto u = [&](int i, int j) -> T & { return b[(std::size_t)i * n + j]; };
        bool negative = false;
        // i 列目の i 行目以降から非零のピボットを選んで i 行目へ移す。無ければ false
        auto select_pivot = [&](int i) {
            int p = i;
            if constexpr (std::is_floating_point_v<T>) {
                for (int k = i + 1; k < n; ++k) {
                    if (std::abs(u(k, i)) > std::abs(u(p, i))) p = k;
                }
            } else {
                while (p < n && u(p, i) == T(0)) ++p;
                if (p == n) return false;
            }
            if (u(p, i) == T(0)) return false;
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
        Matrix res(w, h);
        for (int i = 0; i < h; ++i) {
            for (int j = 0; j < w; ++j) res.a[(std::size_t)j * h + i] = a[(std::size_t)i * w + j];
        }
        return res;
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
    std::vector<T> a;
};
