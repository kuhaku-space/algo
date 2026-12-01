// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/minimum_enclosing_circle
#include <algorithm>
#include <cmath>
#include <iostream>
#include <string>
#include "geometry/geometry.hpp"

int main(void) {
    int n;
    std::cin >> n;
    Points<long double> ps(n);
    for (auto &p : ps) std::cin >> p;
    auto c = min_ball(ps);
    std::string ans(n, '0');
    const long double tol = 1e-10L * std::max<long double>(1.0L, c.r);
    for (int i = 0; i < n; ++i) {
        if (std::abs(abs(ps[i] - c.p) - c.r) <= tol) ans[i] = '1';
    }
    std::cout << ans << '\n';

    return 0;
}
