// competitive-verifier: PROBLEM https://onlinejudge.u-aizu.ac.jp/problems/GRL_1_C
#include <cstdint>
#include <iostream>
#include <limits>
#include <vector>
#include "graph/graph.hpp"
#include "graph/shortest_path.hpp"
#include "graph/shortest_path_potential.hpp"

int main(void) {
    int v, e;
    std::cin >> v >> e;
    list_graph<std::int64_t> g(v), h(v + 1);
    while (e--) {
        int s, t, d;
        std::cin >> s >> t >> d;
        g.add_edge(s, t, d);
        h.add_edge(s, t, d);
    }
    // Johnson 法: 全頂点へ重み 0 の辺を張った仮想の始点 v からの距離をポテンシャルにする
    for (int i = 0; i < v; ++i) h.add_edge(v, i, 0);
    auto p = shortest_path_negative(h, v);
    for (auto x : p) {
        if (x == std::numeric_limits<std::int64_t>::lowest()) {
            std::cout << "NEGATIVE CYCLE\n";
            return 0;
        }
    }
    p.pop_back();

    for (int s = 0; s < v; ++s) {
        auto dist = shortest_path_potential(g, p, s);
        for (int t = 0; t < v; ++t) {
            if (dist[t] == std::numeric_limits<std::int64_t>::max()) std::cout << "INF";
            else std::cout << dist[t];
            std::cout << (t == v - 1 ? '\n' : ' ');
        }
    }

    return 0;
}
