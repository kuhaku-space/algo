// competitive-verifier: PROBLEM https://onlinejudge.u-aizu.ac.jp/problems/0086
#include <algorithm>
#include <cassert>
#include <iostream>
#include <utility>
#include <vector>
#include "graph/graph.hpp"

int main(void) {
    int a, b;
    while (std::cin >> a >> b) {
        std::vector<std::pair<int, int>> es;
        int n = 3;
        for (; a != 0 || b != 0; std::cin >> a >> b) {
            es.emplace_back(a, b);
            n = std::max({n, a + 1, b + 1});
        }

        UndirectedListGraph<void> g(n);
        UndirectedCsrGraph<void> h(n);
        ListGraph<void> dg(n);
        for (auto [s, t] : es) {
            g.add_edge(s, t);
            h.add_edge(s, t);
            dg.add_edge(s, t);
        }
        auto deg = g.out_degrees();
        assert(deg == g.in_degrees());
        assert(deg == h.out_degrees());
        assert(deg == h.in_degrees());
        auto in = dg.in_degrees(), out = dg.out_degrees();
        for (int v = 0; v < n; ++v) assert(deg[v] == in[v] + out[v]);

        // 1 から 2 へのオイラー路が存在する ⇔ 1 と 2 の次数が奇数で、他の頂点の次数が偶数
        bool ok = true;
        for (int v = 1; v < n; ++v) ok &= deg[v] % 2 == (v <= 2 ? 1 : 0);
        std::cout << (ok ? "OK" : "NG") << '\n';
    }

    return 0;
}
