// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/point_add_range_sum
#include <cstdint>
#include <iostream>
#include "data_structure/fenwick_tree.hpp"

int main(void) {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int n, q;
    std::cin >> n >> q;
    std::vector<int> a(n);
    for (auto &e : a) std::cin >> e;
    FenwickTree<std::int64_t> ft(a);
    while (q--) {
        int x, y, z;
        std::cin >> x >> y >> z;
        if (x == 0) ft.add(y, z);
        else std::cout << ft.sum(y, z) << '\n';
    }

    return 0;
}
