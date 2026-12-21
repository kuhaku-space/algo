// competitive-verifier: PROBLEM https://onlinejudge.u-aizu.ac.jp/problems/CGL_2_D
// competitive-verifier: ERROR 0.00000001
#include <iomanip>
#include <iostream>
#include "geometry/geometry.hpp"

int main(void) {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    std::cout << std::fixed << std::setprecision(20);
    int q;
    std::cin >> q;
    while (q--) {
        Point<double> a, b, c, d;
        std::cin >> a >> b >> c >> d;
        Segment<double> s1(a, b), s2(c, d);
        std::cout << distance(s1, s2) << '\n';
    }

    return 0;
}
