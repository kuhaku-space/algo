// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/matrix_product
#include <iostream>
#include <vector>
#include "linalg/matrix.hpp"
#include "number_theory/modint.hpp"

using Mint = modint998;

int main(void) {
    int n, m, k;
    std::cin >> n >> m >> k;
    std::vector a(n, std::vector(m, Mint())), b(m, std::vector(k, Mint()));
    for (auto &v : a) {
        for (auto &e : v) std::cin >> e;
    }
    for (auto &v : b) {
        for (auto &e : v) std::cin >> e;
    }
    Matrix<Mint> x(a), y(b);
    auto z = x * y;
    for (int i = 0; i < z.rows(); ++i) {
        for (int j = 0; j < z.cols(); ++j) std::cout << z[i][j] << (j == z.cols() - 1 ? '\n' : ' ');
    }

    return 0;
}
