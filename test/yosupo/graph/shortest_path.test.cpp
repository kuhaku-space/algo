// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/shortest_path
#include <cstdint>
#include <iostream>
#include "graph/edge_input.hpp"
#include "graph/shortest_path.hpp"

int main(void) {
    int n, m, s, t;
    std::cin >> n >> m >> s >> t;
    EdgeInput<std::int64_t> ei(m, 0);
    auto g = ei.to_directed(n);
    auto tree = shortest_path_tree(g, s);
    if (!tree.has_path(t)) {
        std::cout << -1 << '\n';
        return 0;
    }
    auto vs = tree.path(t);
    std::cout << tree.dist[t] << ' ' << vs.size() - 1 << '\n';
    for (int i = 0; i + 1 < (int)vs.size(); ++i) std::cout << vs[i] << ' ' << vs[i + 1] << '\n';

    return 0;
}
