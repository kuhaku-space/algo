// competitive-verifier: PROBLEM https://yukicoder.me/problems/no/20
#include <iostream>
#include <optional>
#include <vector>
#include "graph/grid_graph.hpp"
#include "graph/shortest_path.hpp"

int main(void) {
    int n, v, ox, oy;
    std::cin >> n >> v >> ox >> oy;
    std::vector<std::vector<int>> a(n, std::vector<int>(n));
    for (auto &row : a) {
        for (auto &x : row) std::cin >> x;
    }

    // 入るマスの値だけ体力が減る
    GridGraph g(n, n, [&](int, int, int ni, int nj) { return std::optional<int>(a[ni][nj]); });
    int start = g.index(0, 0), goal = g.index(n - 1, n - 1);
    auto dist = shortest_path(g, start);
    bool ok = dist[goal] < v;
    if (!ok && ox != 0) {
        int oasis = g.index(oy - 1, ox - 1);
        int rest = v - dist[oasis];
        if (rest > 0) ok = shortest_path(g, oasis)[goal] < 2 * rest;
    }
    std::cout << (ok ? "YES" : "NO") << '\n';
    return 0;
}
