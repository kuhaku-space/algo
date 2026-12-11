// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/multiplication_of_big_integers
#include <iostream>
#include "number_theory/big_int.hpp"

int main(void) {
    int t;
    std::cin >> t;
    while (t--) {
        BigInt a, b;
        std::cin >> a >> b;
        std::cout << a * b << '\n';
    }

    return 0;
}
