// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/pow_of_matrix
#include <cstdint>
#include <iostream>
#include "linear_algebra/matrix.hpp"
#include "number_theory/modint.hpp"

using Mint = Modint998;

int main(void) {
    int n;
    std::int64_t k;
    std::cin >> n >> k;
    Matrix<Mint> a(n);
    std::cin >> a;
    std::cout << a.pow(k);

    return 0;
}
