// competitive-verifier: PROBLEM https://onlinejudge.u-aizu.ac.jp/problems/0022
#include <cstdint>
#include <iostream>
#include <vector>
#include "algebra/monoid.hpp"
#include "data_structure/segment_tree.hpp"

int main(void) {
    int n;
    while (std::cin >> n && n) {
        std::vector<monoid::MaxSubarraySumValue<std::int64_t>> a(n);
        for (auto &e : a) {
            std::int64_t x;
            std::cin >> x;
            e = monoid::MaxSubarraySumValue<std::int64_t>(x);
        }
        SegmentTree<monoid::MaxSubarraySum<std::int64_t>> st(a);
        std::cout << st.all_prod().best << '\n';
    }

    return 0;
}
