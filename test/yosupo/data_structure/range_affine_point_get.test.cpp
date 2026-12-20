// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/range_affine_point_get
#include <iostream>
#include <vector>
#include "algebra/monoid.hpp"
#include "data_structure/dual_segment_tree.hpp"
#include "number_theory/modint.hpp"

using Mint = Modint998;

int main(void) {
    std::cin.tie(nullptr);
    std::ios::sync_with_stdio(false);
    int n, q;
    std::cin >> n >> q;
    std::vector<Mint> a(n);
    for (auto &e : a) std::cin >> e;
    DualSegmentTree<monoid::Affine<Mint>> st(n);
    while (q--) {
        int t;
        std::cin >> t;
        if (t == 0) {
            int l, r;
            Mint b, c;
            std::cin >> l >> r >> b >> c;
            st.apply(l, r, {b, c});
        } else {
            int i;
            std::cin >> i;
            auto [b, c] = st.get(i);
            std::cout << b * a[i] + c << '\n';
        }
    }

    return 0;
}
