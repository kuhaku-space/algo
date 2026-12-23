// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/static_convex_hull
#include <cstdint>
#include <iostream>
#include "geometry/convex_hull.hpp"
#include "geometry/polygon.hpp"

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
        auto hull = convex_hull(ps);
        // convex_hull は辺上の点も返すので、内角 180° の点を除いて頂点だけにする
        Points<std::int64_t> res;
        int m = hull.size();
        if (m >= 3 && twice_signed_area(hull) == 0) {
            // 全点が一直線上なら辞書順に並ぶので、両端だけが頂点になる
            res = {hull.front(), hull.back()};
        } else if (m >= 3) {
            for (int i = 0; i < m; ++i) {
                const auto &a = hull[(i + m - 1) % m], &b = hull[i], &c = hull[(i + 1) % m];
                if (cross(b - a, c - b) != 0) res.push_back(b);
            }
        } else {
            res = hull;
        }
        std::cout << res.size() << '\n';
        for (const auto &p : res) std::cout << p << '\n';
    }

    return 0;
}
