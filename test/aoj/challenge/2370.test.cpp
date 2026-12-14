// competitive-verifier: PROBLEM https://onlinejudge.u-aizu.ac.jp/problems/2370
#include <algorithm>
#include <bitset>
#include <cassert>
#include <cstdint>
#include <iostream>
#include <vector>
#include "data_structure/union_find.hpp"
#include "graph/bipartite_coloring.hpp"
#include "graph/graph.hpp"

int main(void) {
    int n, m;
    std::cin >> n >> m;
    UndirectedListGraph<void> g(n);
    UnionFind uf(n);
    for (int i = 0; i < m; ++i) {
        int a, b;
        std::cin >> a >> b;
        g.add_edge(a - 1, b - 1);
        uf.unite(a - 1, b - 1);
    }
    // 奇閉路があれば二部グラフでない
    auto color = bipartite_coloring(g);
    if (!color) {
        std::cout << -1 << '\n';
        return 0;
    }
    // 連結成分ごとに色 0・色 1 の頂点数を数える。bipartite_coloring は各成分で多い側を色 0 にする
    std::vector<int> cnt0(n), cnt1(n);
    for (int v = 0; v < n; ++v) ++((*color)[v] == 0 ? cnt0 : cnt1)[uf.root(v)];
    // 一方の側の頂点数 a は「各成分の少ない側の和」に、選んだ成分の差を足したもの
    int base = 0;
    std::bitset<100001> dp;
    dp[0] = 1;
    for (int r = 0; r < n; ++r) {
        if (!uf.is_root(r)) continue;
        assert(cnt0[r] >= cnt1[r]);
        base += cnt1[r];
        dp |= dp << (cnt0[r] - cnt1[r]);
    }
    // 完全二部グラフ K_{a, n-a} の辺数から既存の辺数を引く
    std::int64_t ans = 0;
    for (int x = 0; base + x <= n; ++x) {
        if (!dp[x]) continue;
        std::int64_t a = base + x;
        ans = std::max(ans, a * (n - a) - m);
    }
    std::cout << ans << '\n';

    return 0;
}
