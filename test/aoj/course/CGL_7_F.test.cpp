// competitive-verifier: PROBLEM https://onlinejudge.u-aizu.ac.jp/problems/CGL_7_F
// competitive-verifier: ERROR 0.000001
#include <algorithm>
#include <iomanip>
#include <iostream>
#include "geometry/geometry.hpp"

int main(void) {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    std::cout << std::fixed << std::setprecision(20);
    Point<double> p, center;
    double r;
    std::cin >> p >> center >> r;
    auto pts = tangent_points(Circle<double>(center, r), p);
    if (pts.size() == 1) pts.push_back(pts[0]);
    std::sort(pts.begin(), pts.end(),
              [](const Point<double> &a, const Point<double> &b) { return !eq(a.x, b.x) ? a.x < b.x : a.y < b.y; });
    std::cout << pts[0] << '\n' << pts[1] << '\n';

    return 0;
}
