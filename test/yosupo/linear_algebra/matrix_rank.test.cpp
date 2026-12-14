// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/matrix_rank
#include <iostream>
#include "linear_algebra/matrix.hpp"
#include "number_theory/modint.hpp"

using Mint = Modint998;

int main(void) {
    int n, m;
    std::cin >> n >> m;
    Matrix<Mint> a(n, m);
    std::cin >> a;
    std::cout << a.rank() << '\n';

    return 0;
}
