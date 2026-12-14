// competitive-verifier: PROBLEM https://onlinejudge.u-aizu.ac.jp/problems/GRL_4_A
#include <iostream>
#include "graph/cycle.hpp"
#include "graph/edge_input.hpp"

int main(void) {
    int n, m;
    std::cin >> n >> m;
    EdgeInput<void> ei(m, 0);
    auto g = ei.to_directed(n);
    std::cout << has_cycle(g) << '\n';

    return 0;
}
