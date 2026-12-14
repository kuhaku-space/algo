// competitive-verifier: PROBLEM https://onlinejudge.u-aizu.ac.jp/problems/ALDS1_11_C
#include <iostream>
#include <vector>
#include "graph/graph.hpp"
#include "graph/spanning_tree.hpp"

int main(void) {
    int n;
    std::cin >> n;
    list_graph<void> g(n);
    for (int i = 0; i < n; ++i) {
        int u, k;
        std::cin >> u >> k;
        while (k--) {
            int x;
            std::cin >> x;
            g.add_edge(u - 1, x - 1);
        }
    }
    // spanning_tree は BFS 木なので、木の上での根からの深さが BFS の距離になる。
    // 到達できない頂点は木の孤立点として残る。
    auto tree = spanning_tree(g, 0);
    std::vector<int> depth(n, -1), stk = {0};
    depth[0] = 0;
    while (!stk.empty()) {
        int x = stk.back();
        stk.pop_back();
        for (auto &e : tree[x]) {
            if (depth[e.to()] != -1) continue;
            depth[e.to()] = depth[x] + 1;
            stk.emplace_back(e.to());
        }
    }
    for (int i = 0; i < n; ++i) std::cout << i + 1 << ' ' << depth[i] << '\n';

    return 0;
}
