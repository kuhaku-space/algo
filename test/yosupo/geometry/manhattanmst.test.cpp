// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/manhattanmst
#include <cstdint>
#include <iostream>
#include "geometry/manhattan_minimum_spanning_tree.hpp"

int main(void) {
    int n;
    std::cin >> n;
    Points<std::int64_t> ps(n);
    for (auto &p : ps) std::cin >> p;
    auto edges = manhattan_minimum_spanning_tree(ps);
    std::int64_t total = 0;
    for (const auto &[u, v, w] : edges) total += w;
    std::cout << total << '\n';
    for (const auto &[u, v, w] : edges) std::cout << u << ' ' << v << '\n';

    return 0;
}
