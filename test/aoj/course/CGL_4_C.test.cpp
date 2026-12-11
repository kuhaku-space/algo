// competitive-verifier: PROBLEM https://onlinejudge.u-aizu.ac.jp/problems/CGL_4_C
// competitive-verifier: ERROR 0.00001
#include <iostream>
#include "geometry/polygon.hpp"
#include "template/sonic.hpp"

int main(void) {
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
