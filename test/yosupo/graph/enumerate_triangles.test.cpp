// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/enumerate_triangles
#include <cstdint>
#include <iostream>
#include <vector>
#include "graph/edge_input.hpp"
#include "graph/enumerate_triangles.hpp"

int main(void) {
    std::cin.tie(nullptr);
    std::ios::sync_with_stdio(false);
    constexpr std::uint64_t mod = 998244353;
    int n, m;
    std::cin >> n >> m;
    std::vector<std::uint64_t> x(n);
    for (auto &a : x) std::cin >> a;
    edge_input<void> ei(m, 0);
    auto g = ei.to_undirected(n);
    std::uint64_t ans = 0;
    enumerate_triangles(g, [&](int a, int b, int c) { ans += x[a] * x[b] % mod * x[c] % mod; });
    std::cout << ans % mod << '\n';

    return 0;
}
