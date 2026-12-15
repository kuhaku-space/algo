// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/minimum_spanning_tree
#include <cstdint>
#include <iostream>
#include "graph/edge_input.hpp"
#include "graph/minimum_spanning_tree.hpp"

int main(void) {
    std::cin.tie(nullptr);
    std::ios::sync_with_stdio(false);
    int n, m;
    std::cin >> n >> m;
    EdgeInput<std::int64_t> ei(m, 0);
    auto g = ei.to_undirected(n);
    auto es = minimum_spanning_tree(g);
    std::int64_t sum = 0;
    for (auto &e : es) sum += e.weight();
    std::cout << sum << '\n';
    for (int i = 0; i < (int)es.size(); ++i) std::cout << es[i].id() << " \n"[i + 1 == (int)es.size()];
    if (es.empty()) std::cout << '\n';

    return 0;
}
