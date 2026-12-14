// competitive-verifier: PROBLEM https://yukicoder.me/problems/no/1326
#include <iostream>
#include "graph/block_cut_tree.hpp"
#include "graph/edge_input.hpp"
#include "graph/graph.hpp"
#include "graph/heavy_light_decomposition.hpp"

int main(void) {
    int n, m;
    std::cin >> n >> m;
    auto g = EdgeInput<void>(m).to_undirected<ListGraph>(n);
    auto tree = block_cut_tree(g);
    HeavyLightDecomposition hld(tree);
    int q;
    std::cin >> q;
    while (q--) {
        int x, y;
        std::cin >> x >> y;
        --x, --y;
        // 木の上のパスは元の頂点と成分が交互に並ぶ。両端を除いた元の頂点が答え
        std::cout << (x == y ? 0 : hld.dist(x, y) / 2 - 1) << '\n';
    }

    return 0;
}
