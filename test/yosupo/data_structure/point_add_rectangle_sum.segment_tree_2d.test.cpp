// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/point_add_rectangle_sum
#include <cstdint>
#include <iostream>
#include "algebra/monoid.hpp"
#include "data_structure/segment_tree_2d.hpp"

int main(void) {
    int n, q;
    std::cin >> n >> q;
    SegmentTree2D<monoid::Add<std::int64_t>> st(1000000001, 1000000001);
    while (n--) {
        int x, y, w;
        std::cin >> x >> y >> w;
        st(x, y) += w;
    }
    while (q--) {
        int t;
        std::cin >> t;
        if (t == 0) {
            int x, y, w;
            std::cin >> x >> y >> w;
            st(x, y) += w;
        } else {
            int l, d, r, u;
            std::cin >> l >> d >> r >> u;
            std::cout << st.prod(l, d, r, u) << '\n';
        }
    }

    return 0;
}
