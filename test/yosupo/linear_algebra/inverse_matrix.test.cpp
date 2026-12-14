// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/inverse_matrix
#include <iostream>
#include "linalg/matrix.hpp"
#include "number_theory/modint.hpp"

using Mint = modint998;

int main(void) {
    int n;
    std::cin >> n;
    Matrix<Mint> a(n);
    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < n; ++j) std::cin >> a[i][j];
    }
    auto b = a.inverse();
    if (!b) {
        std::cout << -1 << '\n';
        return 0;
    }
    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < n; ++j) std::cout << (*b)[i][j] << (j == n - 1 ? '\n' : ' ');
    }

    return 0;
}
