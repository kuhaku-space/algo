// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/range_affine_range_sum
#include <array>
#include <iostream>
#include <vector>
#include "algebra/monoid.hpp"
#include "data_structure/lazy_segment_tree.hpp"
#include "linear_algebra/static_lower_triangular_matrix.hpp"
#include "number_theory/modint.hpp"

using Mint = Modint998;
using Vec = std::array<Mint, 2>;
using Mat = StaticLowerTriangularMatrix<Mint, 2>;

// 列ベクトル (長さ, 和) に左から掛けると (長さ, c 長さ + b 和) になる
Mat affine(int b, int c) { return {{1}, {c, b}}; }

int main(void) {
    std::cin.tie(nullptr);
    std::ios::sync_with_stdio(false);
    int n, q;
    std::cin >> n >> q;
    std::vector<Vec> v(n);
    for (auto &e : v) {
        int a;
        std::cin >> a;
        e = {1, a};
    }
    LazySegmentTree<monoid::Add<Vec>, monoid::Mul<Mat>> st(v);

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
            std::cout << st.prod(l, r)[1] << '\n';
        }
    }

    return 0;
}
