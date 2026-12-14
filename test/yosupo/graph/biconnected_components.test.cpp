// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/biconnected_components
#include <iostream>
#include "graph/biconnected_components.hpp"
#include "graph/edge_input.hpp"

int main(void) {
    std::cin.tie(nullptr);
    std::ios::sync_with_stdio(false);
    int n, m;
    std::cin >> n >> m;
    edge_input<void> ei(m, 0);
    auto g = ei.to_undirected(n);
    auto bcc = biconnected_components(g);
    std::cout << bcc.vertices.size() << '\n';
    for (auto &vs : bcc.vertices) {
        std::cout << vs.size();
        for (int v : vs) std::cout << ' ' << v;
        std::cout << '\n';
    }

    return 0;
}
