// competitive-verifier: PROBLEM https://onlinejudge.u-aizu.ac.jp/problems/ALDS1_11_C
#include <iostream>
#include <limits>
#include <vector>
#include "graph/graph.hpp"
#include "graph/shortest_path.hpp"

int main(void) {
    int n;
    std::cin >> n;
    ListGraph<void> g(n);
    for (int i = 0; i < n; ++i) {
        int u, k;
        std::cin >> u >> k;
        while (k--) {
            int x;
            std::cin >> x;
            g.add_edge(u - 1, x - 1);
        }
    }
    auto dist = shortest_path(g, 0);
    for (int i = 0; i < n; ++i) {
        std::cout << i + 1 << ' ' << (dist[i] == std::numeric_limits<int>::max() ? -1 : dist[i]) << '\n';
    }

    return 0;
}
