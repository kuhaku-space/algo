// competitive-verifier: PROBLEM https://onlinejudge.u-aizu.ac.jp/problems/NTL_2_F
#include <iostream>
#include "number_theory/big_int.hpp"

int main(void) {
    BigInt a, b;
    std::cin >> a >> b;
    std::cout << a * b << '\n';

    return 0;
}
