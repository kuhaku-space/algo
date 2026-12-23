// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/sort_points_by_argument
#include <algorithm>
#include <cstdint>
#include <iostream>
#include <vector>
#include "geometry/geometry.hpp"

int main(void) {
    int n;
    std::cin >> n;
    Points<std::int64_t> ps(n);
    for (auto &p : ps) std::cin >> p;
    std::sort(ps.begin(), ps.end(), ArgComp{});
    for (const auto &p : ps) std::cout << p << '\n';

    return 0;
}
