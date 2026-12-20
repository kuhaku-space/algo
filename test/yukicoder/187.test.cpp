// competitive-verifier: PROBLEM https://yukicoder.me/problems/no/187
#include <iostream>
#include <numeric>
#include <vector>
#include "number_theory/chinese_remainder.hpp"

int main(void) {
    constexpr int MOD = 1000000007;
    int n;
    std::cin >> n;
    std::vector<int> x(n), y(n);
    for (int i = 0; i < n; ++i) std::cin >> x[i] >> y[i];

    // 法を互いに素にする。共通因子 g を素因数ごとにどちらか一方の法へ寄せる
    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < i; ++j) {
            int g = std::gcd(y[i], y[j]);
            if ((x[i] - x[j]) % g != 0) {
                std::cout << -1 << '\n';
                return 0;
            }
            y[i] /= g, y[j] /= g;
            int gi = std::gcd(y[i], g), gj = g / gi;
            for (int h = std::gcd(gi, gj); h != 1; h = std::gcd(gi, gj)) gi *= h, gj /= h;
            y[i] *= gi, y[j] *= gj;
            x[i] %= y[i], x[j] %= y[j];
        }
    }

    // 最小の非負解が 0 のときは、正の最小解である法の最小公倍数を答える
    bool all_zero = true;
    for (int e : x) all_zero &= e == 0;
    if (all_zero) {
        long long lcm = 1;
        for (int e : y) lcm = lcm * e % MOD;
        std::cout << lcm << '\n';
    } else {
        std::cout << chinese_remainder_mod<MOD>(x, y) << '\n';
    }

    return 0;
}
