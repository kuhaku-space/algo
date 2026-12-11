// competitive-verifier: PROBLEM https://onlinejudge.u-aizu.ac.jp/problems/CGL_5_A
// competitive-verifier: ERROR 0.000001
#include <iostream>
#include "geometry/closest_pair.hpp"
#include "template/sonic.hpp"

int main(void) {
    int n;
    std::cin >> n;
    Points<double> ps(n);
    for (auto &p : ps) std::cin >> p;
    auto [i, j] = closest_pair(ps);
    std::cout << distance(ps[i], ps[j]) << '\n';

    return 0;
}
