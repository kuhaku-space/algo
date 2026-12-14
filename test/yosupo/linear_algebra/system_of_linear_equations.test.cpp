// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/system_of_linear_equations
#include <iostream>
#include <vector>
#include "linear_algebra/matrix.hpp"
#include "number_theory/modint.hpp"

using Mint = Modint998;

int main(void) {
    int n, m;
    std::cin >> n >> m;
    Matrix<Mint> a(n, m);
    std::cin >> a;
    std::vector<Mint> b(n);
    for (auto &e : b) std::cin >> e;
    auto res = a.solve(b);
    if (!res) {
        std::cout << -1 << '\n';
        return 0;
    }
    auto &[x, basis] = *res;
    std::cout << basis.size() << '\n';
    for (int j = 0; j < m; ++j) std::cout << x[j] << (j == m - 1 ? '\n' : ' ');
    for (auto &d : basis) {
        for (int j = 0; j < m; ++j) std::cout << d[j] << (j == m - 1 ? '\n' : ' ');
    }

    return 0;
}
