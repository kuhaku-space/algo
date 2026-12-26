// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/zalgorithm
#include <iostream>
#include <string>
#include "string/z_algorithm.hpp"

int main(void) {
    std::string s;
    std::cin >> s;
    int n = s.size();
    auto z = z_algorithm(s);
    for (int i = 0; i < n; ++i) std::cout << z[i] << (i == n - 1 ? '\n' : ' ');

    return 0;
}
