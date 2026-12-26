// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/point_set_range_composite_large_array
#include <iostream>
#include "algebra/monoid.hpp"
#include "data_structure/dynamic_segment_tree.hpp"
#include "number_theory/modint.hpp"

using Mint = Modint998;

int main(void) {
    std::cin.tie(nullptr);
    std::ios::sync_with_stdio(false);
    int n, q;
    std::cin >> n >> q;
    DynamicSegmentTree<monoid::Rev<monoid::Affine<Mint>>> dst(n);
    while (q--) {
        int t;
        std::cin >> t;
        if (t == 0) {
            int p, c, d;
            std::cin >> p >> c >> d;
            dst.set(p, {c, d});
        } else {
            int l, r, x;
            std::cin >> l >> r >> x;
            auto [c, d] = dst.prod(l, r);
            std::cout << c * x + d << '\n';
        }
    }

    return 0;
}
