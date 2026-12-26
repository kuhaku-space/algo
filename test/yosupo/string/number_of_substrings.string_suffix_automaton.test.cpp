// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/number_of_substrings
#include <cstdint>
#include <iostream>
#include <string>
#include "string/suffix_automaton.hpp"

int main(void) {
    std::string s;
    std::cin >> s;
    StringSuffixAutomaton<> sam(s);
    std::int64_t ans = 0;
    for (int i = 1; i < sam.size(); ++i) ans += sam.nodes[i].len - sam.nodes[sam.nodes[i].link].len;
    std::cout << ans << '\n';

    return 0;
}
