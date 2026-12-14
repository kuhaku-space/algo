#pragma once
#include <bit>
#include <cassert>
#include <cstdint>
#include <vector>
#include "graph/graph.hpp"

/// @brief 最大独立集合
/// @see https://www.slideshare.net/wata_orz/ss-12131479
/// @tparam G 無向グラフ（`UndirectedListGraph<T>` / `UndirectedCsrGraph<T>` など）。有向グラフ型（`ListGraph<T>` /
/// `CsrGraph<T>`）は受け付けない
/// @note 頂点数は 64 以下であること。
/// @complexity 最悪 $O(2^V V)$
template <graph_type G>
std::vector<int> maximum_independent_set(const G &g) {
    static_assert(!directed_graph_type<G>, "maximum_independent_set には無向グラフを渡す");
    int n = g.size();
    assert(0 <= n && n <= 64);
    std::vector<std::uint64_t> adj(n);
    for (int i = 0; i < n; ++i) {
        for (auto &e : g[i]) adj[i] |= std::uint64_t(1) << e.to();
    }
    // n = 64 のとき 1 << n は未定義動作になるので、全頂点の集合を別に作る
    const std::uint64_t all = n == 64 ? ~std::uint64_t(0) : (std::uint64_t(1) << n) - 1;

    std::uint64_t max_v = 0, v = 0;
    int max_sz = 0, sz = 0;
    auto f = [&](auto self, std::uint64_t used) -> void {
        if (used == all) {
            if (max_sz < sz) max_sz = sz, max_v = v;
            return;
        }
        int deg = 0, x = -1;
        for (int i = 0; i < n; ++i) {
            if (used >> i & 1) continue;
            int d = std::popcount(~used & adj[i]);
            // 次数 1 以下の頂点は必ず使ってよいので、使わない分岐に入らないよう deg も合わせる
            if (d <= 1) {
                deg = d, x = i;
                break;
            }
            if (deg < d) deg = d, x = i;
        }
        used |= std::uint64_t(1) << x;

        if (deg > 2) self(self, used);

        v ^= std::uint64_t(1) << x;
        ++sz;
        used |= adj[x];
        self(self, used);
        v ^= std::uint64_t(1) << x;
        --sz;
    };
    f(f, 0);

    std::vector<int> res;
    for (int i = 0; i < n; ++i) {
        if (max_v >> i & 1) res.emplace_back(i);
    }
    return res;
}
