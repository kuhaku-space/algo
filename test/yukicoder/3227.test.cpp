// competitive-verifier: PROBLEM https://yukicoder.me/problems/no/3227
#include <iostream>
#include <vector>
#include "algebra/monoid.hpp"
#include "data_structure/segment_tree.hpp"
#include "linear_algebra/static_matrix.hpp"
#include "number_theory/modint.hpp"

using Mint = DynamicModint<0>;
using Mat = StaticMatrix<Mint, 2, 2>;

int main(void) {
    std::cin.tie(nullptr);
    std::ios::sync_with_stdio(false);
    int k, n;
    std::cin >> k >> n;
    Mint::set_mod(k);
    std::vector<Mat> a(n);
    for (auto &x : a) std::cin >> x;
    SegmentTree<monoid::Mul<Mat>> st(a);
    int q;
    std::cin >> q;
    while (q--) {
        int i, l, r;
        Mat y;
        std::cin >> i >> l >> r >> y;
        st.set(i - 1, y);
        std::cout << st.prod(l - 1, r);
    }

    return 0;
}
