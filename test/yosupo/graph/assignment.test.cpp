// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/assignment
#include <cstdint>
#include <iostream>
#include <vector>
#include "flow/min_cost_flow.hpp"

int main(void) {
    int n;
    std::cin >> n;
    int s = n * 2, t = s + 1;
    MinCostFlow<int, std::int64_t> mcf(n * 2 + 2);
    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < n; ++j) {
            std::int64_t a;
            std::cin >> a;
            mcf.add_edge(i, n + j, 1, a);
        }
    }
    for (int i = 0; i < n; ++i) mcf.add_edge(s, i, 1, 0);
    for (int i = 0; i < n; ++i) mcf.add_edge(n + i, t, 1, 0);

    std::cout << mcf.flow(s, t, n).second << '\n';
    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < n; ++j) {
            if (mcf.get_edge(i * n + j).flow == 1) std::cout << j << (i + 1 < n ? ' ' : '\n');
        }
    }

    return 0;
}
