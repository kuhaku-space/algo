// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/range_affine_range_sum
#include <iostream>
#include <vector>
#include "algebra/monoid.hpp"
#include "data_structure/lazy_segment_tree.hpp"
#include "number_theory/modint.hpp"

using Mint = Modint998;
using S = monoid::RangeSum<Mint>;
using F = monoid::Affine<Mint>;

int main(void) {
    std::cin.tie(nullptr);
    std::ios::sync_with_stdio(false);
    int n, q;
    std::cin >> n >> q;
    std::vector<monoid::RangeSumValue<Mint>> a(n);
    for (auto &e : a) std::cin >> e.sum;
    LazySegmentTree<S, F> st(a);

    while (q--) {
        int c;
        std::cin >> c;
        if (c == 0) {
            int l, r, b, c;
            std::cin >> l >> r >> b >> c;
            st.apply(l, r, {b, c});
        } else {
            int l, r;
            std::cin >> l >> r;
            std::cout << st.prod(l, r).sum << '\n';
        }
    }

    return 0;
}
