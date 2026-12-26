// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/point_set_range_composite
#include <iostream>
#include <utility>
#include <vector>
#include "algebra/monoid.hpp"
#include "data_structure/segment_tree.hpp"
#include "number_theory/modint.hpp"

using Mint = Modint998;

int main(void) {
    std::cin.tie(nullptr);
    std::ios::sync_with_stdio(false);
    int n, q;
    std::cin >> n >> q;
    std::vector<std::pair<Mint, Mint>> p(n);
    for (auto &[a, b] : p) std::cin >> a >> b;
    SegmentTree<monoid::Rev<monoid::Affine<Mint>>> st(p);

    while (q--) {
        int c;
        std::cin >> c;
        if (c == 0) {
            int k, a, b;
            std::cin >> k >> a >> b;
            st.set(k, {a, b});
        } else {
            int l, r, x;
            std::cin >> l >> r >> x;
            auto p = st.prod(l, r);
            std::cout << (p.first * x + p.second) << '\n';
        }
    }

    return 0;
}
