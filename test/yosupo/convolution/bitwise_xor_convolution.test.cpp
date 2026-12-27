// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/bitwise_xor_convolution
#include <iostream>
#include <vector>
#include "number_theory/modint.hpp"

using Mint = Modint998;

template <typename T>
void fwt(std::vector<T> &f) {
    int n = f.size();
    for (int i = 1; i < n; i <<= 1) {
        for (int j = 0; j < n; j += 2 * i) {
            for (int k = j; k < j + i; ++k) {
                T x = f[k], y = f[k + i];
                f[k] = x + y, f[k + i] = x - y;
            }
        }
    }
}

int main(void) {
    int n;
    std::cin >> n;
    n = 1 << n;
    std::vector<Mint> a(n), b(n);
    for (auto &e : a) std::cin >> e;
    for (auto &e : b) std::cin >> e;
    fwt(a), fwt(b);
    std::vector<Mint> c(n);
    // 逆変換は、もう一度変換して n で割ったもの
    const Mint inv_n = Mint(n).inv();
    for (int i = 0; i < n; ++i) c[i] = a[i] * b[i] * inv_n;
    fwt(c);
    for (int i = 0; i < n; ++i) std::cout << c[i] << " \n"[i == n - 1];

    return 0;
}
