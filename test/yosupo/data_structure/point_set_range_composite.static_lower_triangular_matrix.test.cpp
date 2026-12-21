// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/point_set_range_composite
#include <iostream>
#include <vector>
#include "algebra/monoid.hpp"
#include "data_structure/segment_tree.hpp"
#include "linear_algebra/static_lower_triangular_matrix.hpp"
#include "number_theory/modint.hpp"

using Mint = Modint998;
using Mat = StaticLowerTriangularMatrix<Mint, 2>;

// 行ベクトル (x, 1) に右から掛けると (a x + b, 1) になる
Mat affine(int a, int b) { return {{a}, {b, 1}}; }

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
            std::cout << m(0, 0) * x + m(1, 0) << '\n';
        }
    }

    return 0;
}
