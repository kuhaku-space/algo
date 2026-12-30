// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/lyndon_factorization
#include <iostream>
#include <string>
#include "string/lyndon_factorization.hpp"

int main(void) {
    std::string s;
    std::cin >> s;
    int n = s.size();
    for (int i : lyndon_factorization(s)) std::cout << i << (i == n ? '\n' : ' ');

    return 0;
}
