// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/counting_spanning_tree_undirected
#include <iostream>
#include <vector>
#include "linear_algebra/matrix.hpp"
#include "number_theory/modint.hpp"

using Mint = Modint998;

int main(void) {
    std::cin.tie(nullptr);
    std::ios::sync_with_stdio(false);
    int n, m;
    std::cin >> n >> m;
    // 行列木定理: ラプラシアンから頂点 0 の行と列を除いた行列式
    std::vector<std::vector<Mint>> lap(n - 1, std::vector<Mint>(n - 1));
    while (m--) {
        int u, v;
        std::cin >> u >> v;
        if (u == v) continue;
        --u, --v;
        if (u >= 0) lap[u][u] += 1;
        if (v >= 0) lap[v][v] += 1;
        if (u >= 0 && v >= 0) lap[u][v] -= 1, lap[v][u] -= 1;
    }
    std::cout << Matrix(lap).det() << '\n';

    return 0;
}
