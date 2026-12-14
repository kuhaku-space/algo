// competitive-verifier: PROBLEM https://onlinejudge.u-aizu.ac.jp/problems/GRL_2_A
#include <cassert>
#include <iostream>
#include "graph/edge_input.hpp"
#include "graph/minimum_spanning_tree.hpp"

// 辺の一覧（num_edges / get_edge）を隠し、minimum_spanning_tree に Prim 法を選ばせるためのグラフ
template <class G>
struct adjacency_only {
    const G &g;
    int size() const { return g.size(); }
    auto operator[](int v) const { return g[v]; }
};

int main(void) {
    int n, m;
    std::cin >> n >> m;
    edge_input<int> ei(m, 0);
    auto g = ei.to_undirected(n);

    auto sum = [](const auto &edges) {
        int res = 0;
        for (auto &e : edges) res += e.weight();
        return res;
    };
    int ans = sum(minimum_spanning_tree(g));
    assert(ans == sum(minimum_spanning_tree(adjacency_only<decltype(g)>{g})));

    std::cout << ans << '\n';

    return 0;
}
