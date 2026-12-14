// competitive-verifier: PROBLEM https://onlinejudge.u-aizu.ac.jp/problems/GRL_4_B
#include <cassert>
#include <iostream>
#include <vector>
#include "graph/graph.hpp"

int main(void) {
    int n, m;
    std::cin >> n >> m;
    list_graph<void> g(n);
    csr_graph<void> h(n);
    list_graph<void> ug(n);
    for (int i = 0; i < m; ++i) {
        int s, t;
        std::cin >> s >> t;
        g.add_edge(s, t);
        h.add_edge(s, t);
        ug.add_edges(s, t);
    }

    auto in = g.in_degrees();
    auto out = g.out_degrees();
    assert(in == h.in_degrees());
    assert(out == h.out_degrees());
    auto deg = ug.out_degrees();
    assert(deg == ug.in_degrees());
    for (int v = 0; v < n; ++v) {
        assert(out[v] == (int)g[v].size());
        assert(deg[v] == in[v] + out[v]);
    }

    // Kahn 法: 入次数 0 の頂点から順に取り除く
    std::vector<int> order;
    for (int v = 0; v < n; ++v)
        if (in[v] == 0) order.emplace_back(v);
    for (int i = 0; i < (int)order.size(); ++i) {
        for (auto &e : g[order[i]])
            if (--in[e.to()] == 0) order.emplace_back(e.to());
    }
    for (int v : order) std::cout << v << '\n';

    return 0;
}
