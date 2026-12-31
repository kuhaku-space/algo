// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/point_add_range_sum
#include <cstdint>
#include <iostream>
#include "data_structure/mergeable_segment_tree.hpp"

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, q;
    std::cin >> n >> q;
    MergeableSegmentTree<monoid::Add<std::int64_t>> seg(1, n);
    for (int i = 0; i < n; ++i) {
        int a;
        std::cin >> a;
        seg.set(0, i, a);
    }
    while (q--) {
        int t, x, y;
        std::cin >> t >> x >> y;
        if (t == 0) seg.set(0, x, seg.get(0, x) + y);
        else std::cout << seg.prod(0, x, y) << '\n';
    }
    return 0;
}
