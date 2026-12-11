// competitive-verifier: PROBLEM https://onlinejudge.u-aizu.ac.jp/problems/CGL_7_C
// competitive-verifier: ERROR 0.000001
#include <iostream>
#include "geometry/geometry.hpp"
#include "template/sonic.hpp"

int main(void) {
    Point<double> a, b, c;
    std::cin >> a >> b >> c;
    Circle<double> res = circumcircle(a, b, c);
    std::cout << res.p << ' ' << res.r << '\n';

    return 0;
}
