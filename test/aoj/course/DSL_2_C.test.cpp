// competitive-verifier: PROBLEM https://onlinejudge.u-aizu.ac.jp/problems/DSL_2_C
#include <algorithm>
#include <iostream>
#include "geometry/kd_tree.hpp"

int main(void) {
    int n;
    std::cin >> n;
    KdTree kd;
    while (n--) {
        int x, y;
        std::cin >> x >> y;
        kd.add(x, y);
    }
    kd.build();

    int q;
    std::cin >> q;
    while (q--) {
        int sx, tx, sy, ty;
        std::cin >> sx >> tx >> sy >> ty;
        auto v = kd.points_in_rectangle(sx, sy, tx + 1, ty + 1);
        std::sort(v.begin(), v.end());
        for (auto e : v) std::cout << e << '\n';
        std::cout << '\n';
    }

    return 0;
}
