// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/range_set_range_composite
#include <iostream>
#include <utility>
#include <vector>
#include "algebra/monoid.hpp"
#include "data_structure/lazy_segment_tree.hpp"
#include "number_theory/modint.hpp"

using Mint = Modint998;
using P = std::pair<Mint, Mint>;
// 列の左から順に適用した合成を区間長つきで持ち、区間代入では合成を冪で求める
using M = monoid::Rev<monoid::Affine<Mint>>;

int main(void) {
    std::cin.tie(nullptr);
    std::ios::sync_with_stdio(false);
    int n, q;
    std::cin >> n >> q;
    std::vector<monoid::SizedValue<M>> v(n);
    for (auto &e : v) std::cin >> e.val.first >> e.val.second;
    LazySegmentTree<monoid::Sized<M>, monoid::Update<P>> st(v);
    while (q--) {
        int t;
        std::cin >> t;
        if (t == 0) {
            int l, r;
            Mint c, d;
            std::cin >> l >> r >> c >> d;
            st.apply(l, r, P(c, d));
        } else {
            int l, r;
            Mint x;
            std::cin >> l >> r >> x;
            auto [a, b] = st.prod(l, r).val;
            std::cout << a * x + b << '\n';
        }
    }

    return 0;
}
