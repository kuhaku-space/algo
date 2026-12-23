// competitive-verifier: PROBLEM https://onlinejudge.u-aizu.ac.jp/problems/0012
#include <algorithm>
#include <iostream>
#include "geometry/polygon.hpp"

int main(void) {
    Polygon<double> tri(3);
    Point<double> p;
    while (std::cin >> tri[0] >> tri[1] >> tri[2] >> p) {
        if (twice_signed_area(tri) < 0) std::reverse(tri.begin(), tri.end());
        std::cout << (convex_contains(tri, p) == 2 ? "YES" : "NO") << '\n';
    }

    return 0;
}
