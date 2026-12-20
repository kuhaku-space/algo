// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/range_add_range_min
#include <cstdint>
#include <iostream>
#include <vector>
#include "algebra/monoid.hpp"
#include "data_structure/lazy_segment_tree.hpp"

int main(void) {
    std::cin.tie(nullptr);
    std::ios::sync_with_stdio(false);
    int n, q;
    std::cin >> n >> q;
    std::vector<std::int64_t> a(n);
    for (auto &e : a) std::cin >> e;
    LazySegmentTree<monoid::Min<std::int64_t>, monoid::Add<std::int64_t>> st(a);
    while (q--) {
        int t, l, r;
        std::cin >> t >> l >> r;
        if (t == 0) {
            std::int64_t x;
            std::cin >> x;
            st.apply(l, r, x);
        } else {
            std::cout << st.prod(l, r) << '\n';
        }
    }

    return 0;
}
