// competitive-verifier: PROBLEM https://onlinejudge.u-aizu.ac.jp/problems/1231
// competitive-verifier: ERROR 0.00001
#include <iomanip>
#include <iostream>
#include <vector>
#include "geometry/geometry_3d.hpp"

int main(void) {
    int n;
    std::cout << std::fixed << std::setprecision(10);
    while (std::cin >> n && n > 0) {
        std::vector<Point3<double>> ps(n);
        for (auto &p : ps) std::cin >> p.x >> p.y >> p.z;
        std::cout << min_ball(ps).r << '\n';
    }

    return 0;
}
