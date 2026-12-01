// competitive-verifier: PROBLEM https://onlinejudge.u-aizu.ac.jp/problems/CGL_3_C
#include <iostream>
#include "geometry/polygon.hpp"

int main(void) {
    int n;
    std::cin >> n;
    Polygon<double> poly(n);
    for (auto &p : poly) std::cin >> p;
    int q;
    std::cin >> q;
    while (q--) {
        Point<double> p;
        std::cin >> p;
        std::cout << contains(poly, p) << '\n';
    }

    return 0;
}
