// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/persistent_range_affine_range_sum
#include <iostream>
#include <vector>
#include "algebra/monoid.hpp"
#include "number_theory/modint.hpp"
#include "persistent/persistent_segment_tree.hpp"

using Mint = Modint998;
using S = monoid::RangeSum<Mint>;
using F = monoid::Affine<Mint>;

int main(void) {
    int n, q;
    std::cin >> n >> q;
    std::vector<monoid::RangeSumValue<Mint>> a(n);
    for (auto &e : a) std::cin >> e.sum;
    std::vector<PersistentSegmentTree<S, F>> st(q + 1);
    st[0] = PersistentSegmentTree<S, F>(a);
    for (int i = 1; i <= q; ++i) {
        int t;
        std::cin >> t;
        if (t == 0) {
            int k, l, r, b, c;
            std::cin >> k >> l >> r >> b >> c;
            st[i] = st[k + 1].apply(l, r, {b, c});
        } else if (t == 1) {
            int k, s, l, r;
            std::cin >> k >> s >> l >> r;
            st[i] = st[k + 1].copy(l, r, st[s + 1]);
        } else {
            int k, l, r;
            std::cin >> k >> l >> r;
            std::cout << st[k + 1].prod(l, r).sum << '\n';
        }
    }

    return 0;
}
