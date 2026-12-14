// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/polynomial_taylor_shift
#include <iostream>
#include <vector>
#include "number_theory/modint.hpp"
#include "polynomial/formal_power_series.hpp"

using Mint = Modint998;

int main(void) {
    int n, c;
    std::cin >> n >> c;
    std::vector<Mint> a(n);
    for (auto &e : a) std::cin >> e;
    auto ans = fps::taylor_shift(a, Mint(c));
    for (int i = 0; i < n; ++i) std::cout << ans[i] << " \n"[i == n - 1];

    return 0;
}
