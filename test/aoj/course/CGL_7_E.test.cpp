// competitive-verifier: PROBLEM https://onlinejudge.u-aizu.ac.jp/problems/CGL_7_E
// competitive-verifier: ERROR 0.000001
#include <algorithm>
#include <iostream>
#include "geometry/geometry.hpp"
#include "template/sonic.hpp"

int main(void) {
    Point<double> p1, p2;
    double r1, r2;
    std::cin >> p1 >> r1 >> p2 >> r2;
    auto pts = cross_point(Circle<double>(p1, r1), Circle<double>(p2, r2));
    if (pts.size() == 1) pts.push_back(pts[0]);
    std::sort(pts.begin(), pts.end(),
              [](const Point<double> &a, const Point<double> &b) { return !eq(a.x, b.x) ? a.x < b.x : a.y < b.y; });
    std::cout << pts[0] << ' ' << pts[1] << '\n';

    return 0;
}
