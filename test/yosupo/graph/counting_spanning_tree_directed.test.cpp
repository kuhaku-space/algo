// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/counting_spanning_tree_directed
#include <iostream>
#include <vector>
#include "linear_algebra/matrix.hpp"
#include "number_theory/modint.hpp"

using Mint = Modint998;

int main(void) {
    std::cin.tie(nullptr);
    std::ios::sync_with_stdio(false);
    int n, m, r;
    std::cin >> n >> m >> r;
    // 行列木定理: 入次数のラプラシアンから根 r の行と列を除いた行列式
    auto idx = [&](int v) { return v < r ? v : v - 1; };
    std::vector<std::vector<Mint>> lap(n - 1, std::vector<Mint>(n - 1));
    while (m--) {
        int u, v;
        std::cin >> u >> v;
        if (u == v || v == r) continue;
        lap[idx(v)][idx(v)] += 1;
        if (u != r) lap[idx(u)][idx(v)] -= 1;
    }
    std::cout << Matrix(lap).det() << '\n';

    return 0;
}
