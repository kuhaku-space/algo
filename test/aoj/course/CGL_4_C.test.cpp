// competitive-verifier: PROBLEM https://onlinejudge.u-aizu.ac.jp/problems/CGL_4_C
// competitive-verifier: ERROR 0.00001
#include <iomanip>
#include <iostream>
#include "geometry/polygon.hpp"

int main(void) {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    std::cout << std::fixed << std::setprecision(20);
    int n;
    std::cin >> n;
    Polygon<double> poly(n);
    for (auto &p : poly) std::cin >> p;
    int q;
    std::cin >> q;
    while (q--) {
        Point<double> a, b;
        std::cin >> a >> b;
        std::cout << area(convex_cut(poly, Line<double>(a, b))) << '\n';
    }

    return 0;
}
