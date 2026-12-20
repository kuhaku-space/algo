// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/range_affine_point_get
#include <iostream>
#include <vector>
#include "algebra/monoid.hpp"
#include "number_theory/modint.hpp"
#include "persistent/persistent_dual_segment_tree.hpp"

using Mint = Modint998;
using F = monoid::Affine<Mint>;

int main(void) {
    std::cin.tie(nullptr);
    std::ios::sync_with_stdio(false);
    int n, q;
    std::cin >> n >> q;
    // a_i を定数関数 x -> a_i として葉に置き、作用の合成の定数項を答えにする
    std::vector<F::value_type> a(n);
    for (auto &e : a) {
        Mint x;
        std::cin >> x;
        e = {Mint(0), x};
    }
    PersistentDualSegmentTree<F> st(a);
    while (q--) {
        int t;
        std::cin >> t;
        if (t == 0) {
            int l, r;
            Mint b, c;
            std::cin >> l >> r >> b >> c;
            st = st.apply(l, r, {b, c});
        } else {
            int i;
            std::cin >> i;
            std::cout << st.get(i).second << '\n';
        }
    }

    return 0;
}
