// competitive-verifier: PROBLEM https://onlinejudge.u-aizu.ac.jp/problems/DSL_2_G
#include <cstdint>
#include <iostream>
#include <vector>
#include "algebra/monoid.hpp"
#include "data_structure/lazy_segment_tree.hpp"
#include "linear_algebra/matrix.hpp"

using Mat = Matrix<std::int64_t>;

// 列ベクトル (和, 長さ) に左から掛けると (和 + x 長さ, 長さ) になる
// 和の単位元 Mat() と積の単位元 Mat::identity() は大きさを持たない
Mat add(std::int64_t x) { return {{1, x}, {0, 1}}; }

int main(void) {
    std::cin.tie(nullptr);
    std::ios::sync_with_stdio(false);
    int n, q;
    std::cin >> n >> q;
    std::vector<Mat> v(n, Mat{{0}, {1}});
    LazySegmentTree<monoid::Add<Mat>, monoid::Mul<Mat>> st(v);
    while (q--) {
        int com;
        std::cin >> com;
        if (com == 0) {
            int s, t, x;
            std::cin >> s >> t >> x;
            st.apply(s - 1, t, add(x));
        } else {
            int s, t;
            std::cin >> s >> t;
            std::cout << st.prod(s - 1, t)[0][0] << '\n';
        }
    }

    return 0;
}
