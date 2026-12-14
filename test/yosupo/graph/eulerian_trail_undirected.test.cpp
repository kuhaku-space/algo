// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/eulerian_trail_undirected
#include <iostream>
#include "graph/edge_input.hpp"
#include "graph/eulerian_trail.hpp"

int main(void) {
    std::cin.tie(nullptr);
    std::ios::sync_with_stdio(false);
    int t;
    std::cin >> t;
    while (t--) {
        int n, m;
        std::cin >> n >> m;
        edge_input<void> ei(m, 0);
        auto g = ei.to_undirected(n);
        auto trail = eulerian_trail(g);
        if (!trail) {
            std::cout << "No\n";
            continue;
        }
        std::cout << "Yes\n";
        for (int i = 0; i <= m; ++i) std::cout << trail->vertices[i] << " \n"[i == m];
        for (int i = 0; i < m; ++i) std::cout << trail->edges[i] << (i + 1 == m ? "" : " ");
        std::cout << '\n';
    }

    return 0;
}
