// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/inverse_matrix
#include <iostream>
#include "linear_algebra/matrix.hpp"
#include "number_theory/modint.hpp"

using Mint = Modint998;

int main(void) {
    int n;
    std::cin >> n;
    Matrix<Mint> a(n);
    std::cin >> a;
    auto b = a.inv();
    if (!b) {
        std::cout << -1 << '\n';
        return 0;
    }
    std::cout << *b;

    return 0;
}
