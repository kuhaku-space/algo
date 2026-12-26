// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/shortest_path
#include <cstdint>
#include <functional>
#include <iostream>
#include <limits>
#include <queue>
#include <utility>
#include <vector>
#include "data_structure/traced.hpp"
#include "graph/edge_input.hpp"
#include "graph/graph.hpp"

using Dist = Traced<std::int64_t>;

// DP 値を Traced にしたダイクストラ法。prev 配列も復元ループも持たず、経路は Traced が運ぶ。
// 比較は cost のみなので、距離だけを求める版と時間計算量は変わらない。
std::vector<Dist> dijkstra_traced(const CsrGraph<std::int64_t> &g, int s, std::int64_t inf) {
    using node = std::pair<std::int64_t, int>;
    std::vector<Dist> dp(g.size(), Dist(inf));
    std::priority_queue<node, std::vector<node>, std::greater<>> que;
    dp[s] = Dist(0);
    que.emplace(0, s);
    while (!que.empty()) {
        auto [d, v] = que.top();
        que.pop();
        if (dp[v].cost < d) continue;
        for (auto &e : g[v]) {
            if (auto cand = dp[v].then(e.weight(), e.to()); cand < dp[e.to()]) {
                dp[e.to()] = cand;
                que.emplace(cand.cost, e.to());
            }
        }
    }
    return dp;
}

int main(void) {
    int n, m, s, t;
    std::cin >> n >> m >> s >> t;
    EdgeInput<std::int64_t> ei(m, 0);
    auto g = ei.to_directed(n);
    constexpr std::int64_t inf = std::numeric_limits<std::int64_t>::max();

    auto dp = dijkstra_traced(g, s, inf);
    if (dp[t].cost == inf) {
        std::cout << -1 << '\n';
        return 0;
    }

    auto path = dp[t].to_vector();
    std::cout << dp[t].cost << ' ' << path.size() << '\n';
    int from = s;
    for (int to : path) {
        std::cout << from << ' ' << to << '\n';
        from = to;
    }
    return 0;
}
