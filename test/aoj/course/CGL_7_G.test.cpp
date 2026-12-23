// competitive-verifier: PROBLEM https://onlinejudge.u-aizu.ac.jp/problems/CGL_7_G
// competitive-verifier: ERROR 0.000001
#include <algorithm>
#include <iomanip>
#include <iostream>
#include <vector>
#include "geometry/geometry.hpp"

int main(void) {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    std::cout << std::fixed << std::setprecision(20);
    Point<double> p1, p2;
    double r1, r2;
    std::cin >> p1 >> r1 >> p2 >> r2;
    auto lines = common_tangents(Circle<double>(p1, r1), Circle<double>(p2, r2));
    Points<double> pts;
    pts.reserve(lines.size());
    for (const auto &l : lines) pts.push_back(l.a);
    std::sort(pts.begin(), pts.end(),
              [](const Point<double> &a, const Point<double> &b) { return !eq(a.x, b.x) ? a.x < b.x : a.y < b.y; });
    for (const auto &pt : pts) std::cout << pt << '\n';

    return 0;
}
