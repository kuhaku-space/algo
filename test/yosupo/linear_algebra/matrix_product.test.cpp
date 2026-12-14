// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/matrix_product
#include <iostream>
#include "linear_algebra/matrix.hpp"
#include "number_theory/modint.hpp"

using Mint = Modint998;

int main(void) {
    int n, m, k;
    std::cin >> n >> m >> k;
    Matrix<Mint> a(n, m), b(m, k);
    std::cin >> a >> b;
    std::cout << a * b;

    return 0;
}
