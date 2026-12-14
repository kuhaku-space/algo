// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/two_edge_connected_components
#include <algorithm>
#include <iostream>
#include <vector>
#include "graph/edge_input.hpp"
#include "graph/two_edge_connected_components.hpp"

int main(void) {
    std::cin.tie(nullptr);
    std::ios::sync_with_stdio(false);
    int n, m;
    std::cin >> n >> m;
    edge_input<void> ei(m, 0);
    auto g = ei.to_undirected(n);
    auto comp = two_edge_connected_components(g);
    int k = n == 0 ? 0 : *std::max_element(comp.begin(), comp.end()) + 1;
    std::vector<std::vector<int>> groups(k);
    for (int v = 0; v < n; ++v) groups[comp[v]].emplace_back(v);
    std::cout << k << '\n';
    for (auto &vs : groups) {
        std::cout << vs.size();
        for (int v : vs) std::cout << ' ' << v;
        std::cout << '\n';
    }

    return 0;
}
