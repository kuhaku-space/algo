// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/pow_of_matrix
#include <cstdint>
#include <iostream>
#include "linalg/matrix.hpp"
#include "number_theory/modint.hpp"

using Mint = modint998;

int main(void) {
    int n;
    std::int64_t k;
    std::cin >> n >> k;
    Matrix<Mint> a(n);
    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < n; ++j) std::cin >> a[i][j];
    }
    auto b = a.pow(k);
    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < n; ++j) std::cout << b[i][j] << (j == n - 1 ? '\n' : ' ');
    }

    return 0;
}
