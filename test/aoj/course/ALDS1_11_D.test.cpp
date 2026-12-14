// competitive-verifier: PROBLEM https://onlinejudge.u-aizu.ac.jp/problems/ALDS1_11_D
#include <iostream>
#include "graph/connected_components.hpp"
#include "graph/edge_input.hpp"

int main(void) {
    int n, m;
    std::cin >> n >> m;
    EdgeInput<void> ei(m, 0);
    auto g = ei.to_undirected(n);
    auto comp = connected_components(g);
    int q;
    std::cin >> q;
    while (q--) {
        int s, t;
        std::cin >> s >> t;
        std::cout << (comp[s] == comp[t] ? "yes" : "no") << '\n';
    }

    return 0;
}
