// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/primality_test
#include <cstdint>
#include <iostream>
#include "number_theory/prime_number.hpp"

int main(void) {
    std::cin.tie(nullptr);
    std::ios::sync_with_stdio(false);
    int q;
    std::cin >> q;
    while (q--) {
        std::uint64_t n;
        std::cin >> n;
        std::cout << (is_prime(n) ? "Yes\n" : "No\n");
    }

    return 0;
}
