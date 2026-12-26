// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/shortest_path
#include <cstdint>
#include <iostream>
#include "data_structure/fibonacci_heap.hpp"
#include "graph/edge_input.hpp"
#include "graph/shortest_path.hpp"

int main(void) {
    int n, m, s, t;
    std::cin >> n >> m >> s >> t;
    EdgeInput<std::int64_t> ei(m, 0);
    auto g = ei.to_directed(n);
    auto tree = shortest_path_tree<FibonacciHeap>(g, s);
    if (!tree.has_path(t)) {
        std::cout << -1 << '\n';
        return 0;
    }
    // 経路は頂点列の path ではなく、辺 ID の列の edge_path で復元する。
    auto es = tree.edge_path(t);
    std::cout << tree.dist[t] << ' ' << es.size() << '\n';
    for (int id : es) {
        auto &e = g.get_edge(id);
        std::cout << e.from() << ' ' << e.to() << '\n';
    }

    return 0;
}
