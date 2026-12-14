// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/directedmst
#include <cstdint>
#include <iostream>
#include "graph/directed_minimum_spanning_tree.hpp"
#include "graph/edge_input.hpp"

int main(void) {
    std::cin.tie(nullptr);
    std::ios::sync_with_stdio(false);
    int n, m, s;
    std::cin >> n >> m >> s;
    edge_input<std::int64_t> ei(m, 0);
    auto g = ei.to_directed(n);
    auto t = directed_minimum_spanning_tree(g, s);
    std::cout << t->cost << '\n';
    for (int v = 0; v < n; ++v) std::cout << (v == s ? s : t->parent[v]) << " \n"[v + 1 == n];

    return 0;
}
