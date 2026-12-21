// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/range_affine_range_sum
#include <array>
#include <iostream>
#include <vector>
#include "algebra/monoid.hpp"
#include "data_structure/lazy_segment_tree.hpp"
#include "linear_algebra/static_matrix.hpp"
#include "number_theory/modint.hpp"

using Mint = Modint998;
using Vec = std::array<Mint, 2>;
using Mat = StaticMatrix<Mint, 2, 2>;

// 行ベクトル (和, 長さ) に右から掛けると (b 和 + c 長さ, 長さ) になる
Mat affine(int b, int c) { return {{b, 0}, {c, 1}}; }

int main(void) {
    std::cin.tie(nullptr);
    std::ios::sync_with_stdio(false);
    int n, q;
    std::cin >> n >> q;
    std::vector<Vec> v(n);
    for (auto &e : v) {
        int a;
        std::cin >> a;
        e = {a, 1};
    }
    LazySegmentTree<monoid::Add<Vec>, monoid::Rev<monoid::Mul<Mat>>> st(v);

    while (q--) {
        int t;
        std::cin >> t;
        if (t == 0) {
            int l, r, b, c;
            std::cin >> l >> r >> b >> c;
            st.apply(l, r, affine(b, c));
        } else {
            int l, r;
            std::cin >> l >> r;
            std::cout << st.prod(l, r)[0] << '\n';
        }
    }

    return 0;
}
