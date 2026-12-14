// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/characteristic_polynomial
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
    auto p = a.characteristic_polynomial();
    for (int i = 0; i <= n; ++i) std::cout << p[i] << (i == n ? '\n' : ' ');

    return 0;
}
