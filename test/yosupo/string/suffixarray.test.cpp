// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/suffixarray
#include <iostream>
#include <string>
#include "string/suffix_array.hpp"

int main(void) {
    std::string s;
    std::cin >> s;
    int n = s.size();
    auto sa = suffix_array(s);
    for (int i = 0; i < n; ++i) std::cout << sa[i] << (i == n - 1 ? '\n' : ' ');

    return 0;
}
