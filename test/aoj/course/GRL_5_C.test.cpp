// competitive-verifier: PROBLEM https://onlinejudge.u-aizu.ac.jp/problems/GRL_5_C
#include <iostream>
#include "graph/graph.hpp"
#include "graph/heavy_light_decomposition.hpp"

int main(void) {
    int n;
    std::cin >> n;
    UndirectedListGraph<void> g(n);
    for (int i = 0; i < n; ++i) {
        int k;
        std::cin >> k;
        while (k--) {
            int c;
            std::cin >> c;
            g.add_edge(i, c);
        }
    }

    HeavyLightDecomposition hld(g);
    int q;
    std::cin >> q;
    while (q--) {
        int u, v;
        std::cin >> u >> v;
        std::cout << hld.lca(u, v) << '\n';
    }

    return 0;
}
