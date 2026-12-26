// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/lca
#include <iostream>
#include "graph/edge_input.hpp"
#include "graph/linear_lca.hpp"

int main(void) {
    int n, q;
    std::cin >> n >> q;
    EdgeInput<void> ei;
    for (int i = 1; i < n; ++i) {
        int p;
        std::cin >> p;
        ei.emplace(p, i);
    }
    auto g = ei.to_undirected(n);
    LinearLca tree(g);
    while (q--) {
        int u, v;
        std::cin >> u >> v;
        std::cout << tree.lca(u, v) << '\n';
    }

    return 0;
}
