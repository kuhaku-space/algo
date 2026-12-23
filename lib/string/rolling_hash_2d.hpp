#pragma once
#include <cassert>
#include <cstddef>
#include <string>
#include <vector>
#include "number_theory/hash_int.hpp"

/// @brief 二次元ローリングハッシュ
/// @details 行方向・列方向にそれぞれ別の基数を持つ二次元 Horner 法で構築する。
///          `base_x`/`base_y` はプログラム実行のたびに乱数で決まる（意図的な衝突を避けるため）。
/// @complexity 構築は $O(hw)$、矩形hashは $O(1)$
struct RollingHash2D {
    /// @brief 空盤面用のhashを構築する
    /// @complexity $O(1)$
    RollingHash2D() : _h(0), _w(0), data(1, std::vector<HashInt>(1)), px(1, HashInt(1)), py(1, HashInt(1)) {}

    /// @brief 二次元列gridのhashを構築する
    /// @complexity $O(hw)$
    template <class T>
    explicit RollingHash2D(const std::vector<std::vector<T>> &grid, HashInt base_x = random_hash_base(),
                           HashInt base_y = random_hash_base())
        : _h(grid.size()), _w(_h ? grid[0].size() : 0), base_x(base_x), base_y(base_y),
          data(_h + 1, std::vector<HashInt>(_w + 1)), px(_h + 1, HashInt(1)), py(_w + 1, HashInt(1)) {
        for (int i = 1; i <= _h; ++i) px[i] = px[i - 1] * base_x;
        for (int j = 1; j <= _w; ++j) py[j] = py[j - 1] * base_y;
        for (int i = 0; i < _h; ++i) {
            for (int j = 0; j < _w; ++j) {
                data[i + 1][j + 1] = data[i][j + 1] * base_x + data[i + 1][j] * base_y - data[i][j] * base_x * base_y +
                                     HashInt(grid[i][j]);
            }
        }
    }

    /// @brief 文字列行列gridのhashを構築する
    /// @complexity $O(hw)$
    explicit RollingHash2D(const std::vector<std::string> &grid, HashInt base_x = random_hash_base(),
                           HashInt base_y = random_hash_base())
        : RollingHash2D(to_grid(grid), base_x, base_y) {}

    /// @brief 同じ基数で別の二次元列をhash化する
    /// @complexity $O(hw)$
    template <class T>
    RollingHash2D derive(const std::vector<std::vector<T>> &grid) const {
        return RollingHash2D(grid, base_x, base_y);
    }

    /// @brief 同じ基数で別の文字列行列をhash化する
    /// @complexity $O(hw)$
    RollingHash2D derive(const std::vector<std::string> &grid) const { return RollingHash2D(grid, base_x, base_y); }

    /// @brief 行方向の基数を返す
    /// @complexity $O(1)$
    HashInt get_base_x() const { return base_x; }

    /// @brief 列方向の基数を返す
    /// @complexity $O(1)$
    HashInt get_base_y() const { return base_y; }

    /// @brief 盤面全体のhashを返す
    /// @complexity $O(1)$
    HashInt get() const { return get(0, 0, _h, _w); }

    /// @brief 半開矩形 $[x_l,x_r)\times[y_l,y_r)$ のhashを返す
    /// @complexity $O(1)$
    HashInt get(int xl, int yl, int xr, int yr) const {
        assert(0 <= xl && xl <= xr && xr <= _h);
        assert(0 <= yl && yl <= yr && yr <= _w);
        return data[xr][yr] - data[xl][yr] * px[xr - xl] - data[xr][yl] * py[yr - yl] +
               data[xl][yl] * px[xr - xl] * py[yr - yl];
    }

  private:
    int _h, _w;
    HashInt base_x, base_y;
    std::vector<std::vector<HashInt>> data;
    std::vector<HashInt> px, py;

    static std::vector<std::vector<char>> to_grid(const std::vector<std::string> &grid) {
        std::vector<std::vector<char>> g(grid.size());
        for (std::size_t i = 0; i < grid.size(); ++i) g[i].assign(grid[i].begin(), grid[i].end());
        return g;
    }
};
