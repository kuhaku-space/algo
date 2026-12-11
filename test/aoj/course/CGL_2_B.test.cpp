// competitive-verifier: PROBLEM https://onlinejudge.u-aizu.ac.jp/problems/CGL_2_B
#include <iostream>
#include "geometry/geometry.hpp"

int main(void) {
    int q;
    std::cin >> q;
    while (q--) {
        Point<double> a, b, c, d;
        std::cin >> a >> b >> c >> d;
        Segment<double> s1(a, b), s2(c, d);
        std::cout << intersect(s1, s2) << '\n';
    }

    return 0;
}
