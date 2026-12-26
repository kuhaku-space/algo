// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/gcd_convolution
#include <iostream>
#include <vector>
#include "number_theory/modint.hpp"
#include "number_theory/prime_number.hpp"

Sieve sieve;
using Mint = Modint998;

int main(void) {
    std::cin.tie(nullptr);
    std::ios::sync_with_stdio(false);
    int n;
    std::cin >> n;
    std::vector<Mint> a(n + 1), b(n + 1);
    for (int i = 1; i <= n; ++i) std::cin >> a[i];
    for (int i = 1; i <= n; ++i) std::cin >> b[i];
    for (int p = 2; p <= n; ++p) {
        if (!sieve.is_prime(p)) continue;
        for (int i = n / p; i >= 1; --i) {
            a[i] += a[i * p];
            b[i] += b[i * p];
        }
    }
    for (int i = 1; i <= n; ++i) a[i] *= b[i];
    for (int p = 2; p <= n; ++p) {
        if (!sieve.is_prime(p)) continue;
        for (int i = 1; i * p <= n; ++i) a[i] -= a[i * p];
    }
    for (int i = 1; i <= n; ++i) std::cout << a[i] << " \n"[i == n];

    return 0;
}
