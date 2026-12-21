// competitive-verifier: PROBLEM https://onlinejudge.u-aizu.ac.jp/problems/CGL_7_D
// competitive-verifier: ERROR 0.000001
#include <algorithm>
#include <iomanip>
#include <iostream>
#include "geometry/geometry.hpp"

int main(void) {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    std::cout << std::fixed << std::setprecision(20);
    Point<double> center;
    double r;
    std::cin >> center >> r;
    Circle<double> c(center, r);
    int q;
    std::cin >> q;
    auto cmp = [](const Point<double> &a, const Point<double> &b) { return !eq(a.x, b.x) ? a.x < b.x : a.y < b.y; };
    while (q--) {
        Point<double> a, b;
        std::cin >> a >> b;
        auto pts = cross_point(c, Line<double>(a, b));
        if (pts.size() == 1) pts.push_back(pts[0]);
        std::sort(pts.begin(), pts.end(), cmp);
        std::cout << pts[0] << ' ' << pts[1] << '\n';
    }

    return 0;
}
