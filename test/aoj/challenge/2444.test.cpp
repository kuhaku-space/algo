// competitive-verifier: PROBLEM https://onlinejudge.u-aizu.ac.jp/problems/2444
#include <iostream>
#include <string>
#include <unordered_set>
#include "number_theory/hash_int.hpp"
#include "string/rolling_hash.hpp"

int main(void) {
    int n, q;
    std::cin >> n >> q;
    std::string s, t;
    std::cin >> s;
    RollingHash rh(s);
    int l = 0, r = 1;
    std::unordered_set<HashInt> st;
    while (q--) {
        std::cin >> t;
        if (t == "L++") ++l;
        else if (t == "L--") --l;
        else if (t == "R++") ++r;
        else --r;
        st.emplace(rh.get(l, r));
    }
    std::cout << st.size() << '\n';

    return 0;
}
