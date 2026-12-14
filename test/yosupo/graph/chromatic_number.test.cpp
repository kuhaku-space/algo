// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/chromatic_number
#include <iostream>
#include "graph/chromatic_number.hpp"

int main(void) {
    int n, m;
    std::cin >> n >> m;
    UndirectedMatrixGraph<void> g(n);
    g.input_edge(m, 0);
    std::cout << chromatic_number(g) << '\n';

    return 0;
}
