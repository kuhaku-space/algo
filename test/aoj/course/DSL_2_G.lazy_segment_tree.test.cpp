// competitive-verifier: PROBLEM https://onlinejudge.u-aizu.ac.jp/problems/DSL_2_G
#include <cstdint>
#include <iostream>
#include "algebra/monoid.hpp"
#include "data_structure/lazy_segment_tree.hpp"

int main(void) {
    int n, q;
    std::cin >> n >> q;
    LazySegmentTree<monoid::RangeSum<std::int64_t>, monoid::Add<std::int64_t>> st(n, 0);
    while (q--) {
        int com;
        std::cin >> com;
        if (com == 0) {
            int s, t, x;
            std::cin >> s >> t >> x;
            st.apply(s - 1, t, x);
        } else {
            int s, t;
            std::cin >> s >> t;
            std::cout << st.prod(s - 1, t).sum << '\n';
        }
    }

    return 0;
}
