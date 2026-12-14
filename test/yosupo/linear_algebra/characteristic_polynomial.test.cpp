// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/characteristic_polynomial
#include <iostream>
#include "linear_algebra/matrix.hpp"
#include "number_theory/modint.hpp"

using Mint = Modint998;

int main(void) {
    int n;
    std::cin >> n;
    Matrix<Mint> a(n);
    std::cin >> a;
    auto p = a.characteristic_polynomial();
    for (int i = 0; i <= n; ++i) std::cout << p[i] << (i == n ? '\n' : ' ');

    return 0;
}
