// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/chromatic_number
#include <iostream>
#include "graph/chromatic_number.hpp"
#include "graph/edge_input.hpp"

int main(void) {
    int n, m;
    std::cin >> n >> m;
    UndirectedMatrixGraph<void> g(n);
    EdgeInput<void>(m, 0).build(g);
    std::cout << chromatic_number(g) << '\n';

    return 0;
}
