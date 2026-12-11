// competitive-verifier: PROBLEM https://onlinejudge.u-aizu.ac.jp/problems/CGL_4_B
// competitive-verifier: ERROR 0.00001
#include <iostream>
#include "geometry/polygon.hpp"
#include "template/sonic.hpp"

int main(void) {
    int n;
    std::cin >> n;
    Polygon<double> poly(n);
    for (auto &p : poly) std::cin >> p;
    std::cout << convex_diameter(poly) << '\n';

    return 0;
}
