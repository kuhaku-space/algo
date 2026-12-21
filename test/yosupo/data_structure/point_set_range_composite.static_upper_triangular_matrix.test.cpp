// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/point_set_range_composite
#include <iostream>
#include <vector>
#include "algebra/monoid.hpp"
#include "data_structure/segment_tree.hpp"
#include "linear_algebra/static_upper_triangular_matrix.hpp"
#include "number_theory/modint.hpp"

using Mint = Modint998;
using Mat = StaticUpperTriangularMatrix<Mint, 2>;

// 行ベクトル (1, x) に右から掛けると (1, a x + b) になる
Mat affine(int a, int b) { return {{1, b}, {a}}; }

int main(void) {
    std::cin.tie(nullptr);
    std::ios::sync_with_stdio(false);
    int n, q;
    std::cin >> n >> q;
    std::vector<Mat> v(n);
    for (auto &m : v) {
        int a, b;
        std::cin >> a >> b;
        m = affine(a, b);
    }
    SegmentTree<monoid::Mul<Mat>> st(v);

    while (q--) {
        int c;
        std::cin >> c;
        if (c == 0) {
            int k, a, b;
            std::cin >> k >> a >> b;
            st.set(k, affine(a, b));
        } else {
            int l, r, x;
            std::cin >> l >> r >> x;
            auto m = st.prod(l, r);
            std::cout << m(1, 1) * x + m(0, 1) << '\n';
        }
    }

    return 0;
}
