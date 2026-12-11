// competitive-verifier: PROBLEM https://onlinejudge.u-aizu.ac.jp/problems/CGL_6_A
#include <cstdint>
#include <iostream>
#include <vector>
#include "geometry/manhattan_intersections.hpp"

int main(void) {
    int n;
    std::cin >> n;
    std::vector<Segment<std::int64_t>> segs(n);
    for (auto &s : segs) std::cin >> s.a >> s.b;
    std::cout << manhattan_intersections(segs) << '\n';

    return 0;
}
