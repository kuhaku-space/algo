// competitive-verifier: PROBLEM https://onlinejudge.u-aizu.ac.jp/problems/CGL_3_A
#include <iomanip>
#include <iostream>
#include "geometry/polygon.hpp"

int main(void) {
    int n;
    std::cin >> n;
    Polygon<double> poly(n);
    for (auto &p : poly) std::cin >> p;
    std::cout << std::fixed << std::setprecision(1) << area(poly) << '\n';

    return 0;
}
