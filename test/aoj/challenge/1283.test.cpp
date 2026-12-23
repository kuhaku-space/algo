// competitive-verifier: PROBLEM https://onlinejudge.u-aizu.ac.jp/problems/1283
// competitive-verifier: ERROR 0.00001
#include <algorithm>
#include <iomanip>
#include <iostream>
#include <vector>
#include "geometry/polygon.hpp"

int main(void) {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    std::cout << std::fixed << std::setprecision(20);
    int n;
    while (std::cin >> n && n > 0) {
        Polygon<long double> poly(n);
        for (auto &p : poly) std::cin >> p;
        if (twice_signed_area(poly) < 0) std::reverse(poly.begin(), poly.end());
        long double lo = 0.0L, hi = 10000.0L;
        for (int iter = 0; iter < 80; ++iter) {
            long double mid = (lo + hi) * 0.5L;
            std::vector<Line<long double>> lines;
            lines.reserve(n);
            for (int i = 0; i < n; ++i) {
                const Point<long double> &a = poly[i], &b = poly[(i + 1) % n];
                Point<long double> shift = perp(b - a) / abs(b - a) * mid;
                lines.emplace_back(a + shift, b + shift);
            }
            if (!half_plane_intersection(lines).empty()) lo = mid;
            else hi = mid;
        }
        std::cout << lo << '\n';
    }

    return 0;
}
