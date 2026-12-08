// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/area_of_union_of_rectangles
#include <cstdint>
#include <iostream>
#include <vector>
#include "geometry/area_of_union_of_rectangles.hpp"

int main(void) {
    int n;
    std::cin >> n;
    std::vector<Rectangle<std::int64_t>> rects(n);
    for (auto &r : rects) std::cin >> r.xl >> r.yl >> r.xr >> r.yr;
    std::cout << area_of_union_of_rectangles(rects) << '\n';

    return 0;
}
