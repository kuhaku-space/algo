// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/jump_on_tree
#include <iostream>
#include "graph/edge_input.hpp"
#include "graph/heavy_light_decomposition.hpp"

int main(void) {
    std::cin.tie(nullptr);
    std::ios::sync_with_stdio(false);
    int n, q;
    std::cin >> n >> q;
    EdgeInput<void> ei(n - 1, 0);
    auto g = ei.to_undirected(n);
    HeavyLightDecomposition hld(g);
    while (q--) {
        int u, v, k;
        std::cin >> u >> v >> k;
        std::cout << hld.jump(u, v, k) << '\n';
    }

    return 0;
}
