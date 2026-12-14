#pragma once
#include <limits>
#include "graph/matrix_graph.hpp"

/// @brief ワーシャルフロイド法
/// @param g 距離行列。辺のない頂点対は `inf` にしておく（`MatrixGraph<T>` の既定の番兵と同じ）。
/// @param inf 到達不能を表す値。`inf` を含む和は計算しないので、`max()` を使っても桁あふれしない。
/// @note 負閉路があると、その上の頂点 $v$ で `g[v][v] < 0` になる。
/// @complexity 頂点数を $V$ として $O(V^3)$
template <class T, bool Directed>
void floyd_warshall(MatrixGraph<T, Directed> &g, T inf = std::numeric_limits<T>::max()) {
    int n = g.size();
    for (int i = 0; i < n; ++i) {
        if (T() < g[i][i]) g[i][i] = T();
    }
    for (int k = 0; k < n; ++k) {
        const auto &gk = g[k];
        for (int i = 0; i < n; ++i) {
            auto &gi = g[i];
            if (gi[k] == inf) continue;
            for (int j = 0; j < n; ++j) {
                if (gk[j] != inf && gi[k] + gk[j] < gi[j]) gi[j] = gi[k] + gk[j];
            }
        }
    }
}
