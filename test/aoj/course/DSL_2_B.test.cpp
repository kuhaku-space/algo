// competitive-verifier: PROBLEM https://onlinejudge.u-aizu.ac.jp/problems/DSL_2_B
#include <cassert>
#include <iostream>
#include "algebra/monoid.hpp"
#include "data_structure/dynamic_segment_tree.hpp"
#include "data_structure/fenwick_tree.hpp"

int main(void) {
    int n, q;
    std::cin >> n >> q;
    FenwickTree<int> ft(n);
    DynamicSegmentTree<monoid::Add<int>> dst(n);
    while (q--) {
        int com, x, y;
        std::cin >> com >> x >> y;
        if (com == 0) {
            ft.add(x - 1, y);
            dst[x - 1] += y;
        } else {
            int ans = ft.sum(x - 1, y);
            assert(ans == dst.prod(x - 1, y));
            std::cout << ans << '\n';
        }
    }

    return 0;
}
