#pragma once
#include <bit>
#include <cassert>
#include <cstdint>
#include <vector>
#include "graph/matrix_graph.hpp"

/// @brief 彩色数
/// @details 隣接する頂点が同じ色にならないよう全頂点を塗るのに要る最小の色数を返す。
///          頂点数 0 なら 0 を返す。自己ループは無視する。
///          $k$ 個の独立集合で全頂点を覆う組の数を包除原理で数え（Björklund–Husfeldt–Koivisto）、
///          それが正になる最小の $k$ を二分探索する。
///          組の数は法 $2^{31}-1$ で数えるので、真の個数がこの法の倍数になる $k$ では塗れないと判定し、
///          真の値より大きい値を返しうる（そうなる入力はごくまれ）。
/// @param g 無向グラフ。辺は `g[i][j]` か `g[j][i]` のどちらかが `true` ならあるとみなす
/// @note 頂点数は 30 以下であること。大きさ $2^V$ の配列を持つので、実用上は 25 程度まで。
/// @complexity 時間 $O(2^V\log^2 V)$、空間 $O(2^V)$
inline int chromatic_number(const UndirectedMatrixGraph<void> &g) {
    constexpr std::uint64_t _MOD = (1ull << 31) - 1;
    int n = g.size();
    assert(0 <= n && n <= 30);
    // neighbor[i] は i と i に隣接する頂点の集合
    std::vector<int> neighbor(n, 0);
    for (int i = 0; i < n; ++i) {
        neighbor[i] |= 1 << i;
        for (int j = 0; j < n; ++j) {
            if (g[i][j]) neighbor[i] |= 1 << j, neighbor[j] |= 1 << i;
        }
    }

    // v[s] は s に含まれる独立集合（空集合を含む）の個数。2^30 以下なので法より小さい
    std::vector<int> v(1 << n);
    v[0] = 1;
    for (int s = 1; s < 1 << n; ++s) {
        int c = std::countr_zero<unsigned>(s);
        v[s] = v[s & ~(1 << c)] + v[s & ~neighbor[c]];
    }

    auto _mod = [](std::uint64_t a) -> std::uint64_t {
        a = (a & _MOD) + (a >> 31);
        return a >= _MOD ? a - _MOD : a;
    };
    auto _pow = [](auto f, std::uint64_t a, int n) {
        std::uint64_t res = 1;
        for (; n > 0; n >>= 1) {
            if (n & 1) res = f(res * a);
            a = f(a * a);
        }
        return res;
    };

    // n 色あれば必ず塗れるので、答えは (low, high] にある
    int low = 0, high = n;
    while (high - low > 1) {
        int mid = (low + high) >> 1;
        std::uint64_t h = 0;
        for (int s = 0; s < 1 << n; ++s) {
            if ((n - std::popcount<unsigned>(s)) & 1) h = _mod(h + _MOD - _pow(_mod, v[s], mid));
            else h = _mod(h + _pow(_mod, v[s], mid));
        }
        if (h != 0) high = mid;
        else low = mid;
    }
    return high;
}
