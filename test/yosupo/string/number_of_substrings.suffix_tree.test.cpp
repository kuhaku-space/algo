// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/number_of_substrings
#include <cstdint>
#include <iostream>
#include <string>
#include "string/suffix_tree.hpp"

int main(void) {
    std::string s;
    std::cin >> s;
    SuffixTree<char> st(s);
    std::int64_t ans = 0;
    for (int i = 1; i < (int)st.nodes.size(); ++i) ans += st.nodes[i].len();
    std::cout << ans << '\n';

    return 0;
}
