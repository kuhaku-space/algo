// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/matrix_rank
#include <iostream>
#include "linalg/matrix.hpp"
#include "number_theory/modint.hpp"

using Mint = modint998;

int main(void) {
    int n, m;
    std::cin >> n >> m;
    Matrix<Mint> a(n, m);
    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < m; ++j) std::cin >> a[i][j];
    }
    std::cout << a.rank() << '\n';

    return 0;
}
