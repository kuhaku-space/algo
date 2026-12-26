// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/number_of_substrings
#include <cstdint>
#include <iostream>
#include <string>
#include "string/suffix_array.hpp"

int main(void) {
    std::string s;
    std::cin >> s;
    std::int64_t n = s.size();
    auto sa = suffix_array(s);
    std::int64_t ans = n * (n + 1) / 2;
    for (auto x : lcp_array(s, sa)) ans -= x;
    std::cout << ans << '\n';

    return 0;
}
