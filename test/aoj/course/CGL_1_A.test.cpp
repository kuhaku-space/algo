// competitive-verifier: PROBLEM https://onlinejudge.u-aizu.ac.jp/problems/CGL_1_A
// competitive-verifier: ERROR 0.00000001
#include <iomanip>
#include <iostream>
#include "geometry/geometry.hpp"

int main(void) {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    std::cout << std::fixed << std::setprecision(20);
    Point<double> a, b;
    std::cin >> a >> b;
    Line l(a, b);
    int q;
    std::cin >> q;
    while (q--) {
        Point<double> p;
        std::cin >> p;
        auto ans = l.projection(p);
        std::cout << ans << '\n';
    }

    return 0;
}
