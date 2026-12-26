// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/ordered_set
#include <iostream>
#include <vector>
#include "data_structure/ordered_set.hpp"

int main(void) {
    int n, q;
    std::cin >> n >> q;
    std::vector<int> a(n);
    for (auto &e : a) std::cin >> e;
    OrderedSet<int> st(a);
    while (q--) {
        int t, x;
        std::cin >> t >> x;
        if (t == 0) {
            st.insert(x);
        } else if (t == 1) {
            st.erase(x);
        } else if (t == 2) {
            std::cout << (st.size() < x ? -1 : st.at(x - 1)) << '\n';
        } else if (t == 3) {
            std::cout << st.upper_bound(x) << '\n';
        } else if (t == 4) {
            std::cout << st.floor(x).value_or(-1) << '\n';
        } else {
            std::cout << st.ceil(x).value_or(-1) << '\n';
        }
    }

    return 0;
}
