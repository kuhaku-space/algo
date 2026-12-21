// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/closest_pair
#include <cstdint>
#include <iostream>
#include "geometry/closest_pair.hpp"

int main(void) {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int t;
    std::cin >> t;
    while (t--) {
        int n;
        std::cin >> n;
        Points<std::int64_t> ps(n);
        for (auto &p : ps) std::cin >> p;
        auto [i, j] = closest_pair(ps);
        std::cout << i << ' ' << j << '\n';
    }

    return 0;
}
