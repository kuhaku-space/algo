// competitive-verifier: PROBLEM https://onlinejudge.u-aizu.ac.jp/problems/CGL_7_A
#include <iostream>
#include "geometry/geometry.hpp"

int main(void) {
    Point<double> p1, p2;
    double r1, r2;
    std::cin >> p1 >> r1 >> p2 >> r2;
    std::cout << count_common_tangents(Circle<double>(p1, r1), Circle<double>(p2, r2)) << '\n';

    return 0;
}
