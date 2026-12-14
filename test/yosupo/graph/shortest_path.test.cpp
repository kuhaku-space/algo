// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/shortest_path
#include <cassert>
#include <cstdint>
#include <iostream>
#include <vector>
#include "data_structure/fibonacci_heap.hpp"
#include "graph/edge_input.hpp"
#include "graph/shortest_path.hpp"

int main(void) {
    int n, m, s, t;
    std::cin >> n >> m >> s >> t;
    EdgeInput<std::int64_t> ei(m, 0);
    auto g = ei.to_directed(n);
    auto tree = shortest_path_tree(g, s);
    // decrease-key 方式（FibonacciHeap）でも距離が一致することを確かめる。
    // 経路は一意でないため突き合わせない。
    assert(tree.dist == shortest_path_tree<FibonacciHeap>(g, s).dist);
    if (!tree.has_path(t)) {
        std::cout << -1 << '\n';
        return 0;
    }
    // 辺 ID の列も頂点列と同じ経路を表し、重みの和が距離に一致する
    auto vs = tree.path(t);
    auto es = tree.edge_path(t);
    assert(vs.size() == es.size() + 1);
    std::int64_t sum = 0;
    for (int i = 0; i < (int)es.size(); ++i) {
        auto &e = g.get_edge(es[i]);
        assert(e.from() == vs[i] && e.to() == vs[i + 1]);
        sum += e.weight();
    }
    assert(sum == tree.dist[t]);
    std::cout << tree.dist[t] << ' ' << es.size() << '\n';
    for (int i = 0; i + 1 < (int)vs.size(); ++i) std::cout << vs[i] << ' ' << vs[i + 1] << '\n';

    return 0;
}
