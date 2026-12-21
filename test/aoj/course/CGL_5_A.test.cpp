// competitive-verifier: PROBLEM https://onlinejudge.u-aizu.ac.jp/problems/CGL_5_A
// competitive-verifier: ERROR 0.000001
#include <iomanip>
#include <iostream>
#include "geometry/closest_pair.hpp"

int main(void) {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    std::cout << std::fixed << std::setprecision(20);
    int n;
    std::cin >> n;
    Points<double> ps(n);
    for (auto &p : ps) std::cin >> p;
    auto [i, j] = closest_pair(ps);
    std::cout << distance(ps[i], ps[j]) << '\n';

    return 0;
}
