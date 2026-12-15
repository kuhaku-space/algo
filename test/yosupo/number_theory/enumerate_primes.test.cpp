// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/enumerate_primes
#include <iostream>
#include <vector>
#include "number_theory/prime_number.hpp"

Sieve<500000001> sieve;

int main(void) {
    std::cin.tie(nullptr);
    std::ios::sync_with_stdio(false);
    int n, a, b;
    std::cin >> n >> a >> b;
    auto ps = sieve.prime_numbers(n);
    std::vector<int> ans;
    for (int i = b; i < (int)ps.size(); i += a) ans.emplace_back(ps[i]);
    std::cout << ps.size() << ' ' << ans.size() << '\n';
    for (int i = 0; i < (int)ans.size(); ++i) std::cout << ans[i] << " \n"[i + 1 == (int)ans.size()];
    if (ans.empty()) std::cout << '\n';

    return 0;
}
