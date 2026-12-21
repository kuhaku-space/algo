// competitive-verifier: PROBLEM https://onlinejudge.u-aizu.ac.jp/problems/CGL_7_C
// competitive-verifier: ERROR 0.000001
#include <iomanip>
#include <iostream>
#include "geometry/geometry.hpp"

int main(void) {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    std::cout << std::fixed << std::setprecision(20);
    Point<double> a, b, c;
    std::cin >> a >> b >> c;
    Circle<double> res = circumcircle(a, b, c);
    std::cout << res.p << ' ' << res.r << '\n';

    return 0;
}
