// competitive-verifier: PROBLEM https://yukicoder.me/problems/no/957
#include <cstdint>
#include <iostream>
#include "flow/max_flow.hpp"

// 行・列の報酬を始点側、マスの費用を終点側に置いた最小カット（燃やす埋める問題）で解く。
int main(void) {
    int h, w;
    std::cin >> h >> w;
    constexpr std::int64_t inf = 1000000000000000;
    int s = h * w + h + w, t = s + 1;
    MaxFlow<std::int64_t> mf(h * w + h + w + 2);
    for (int i = 0; i < h; ++i) {
        for (int j = 0; j < w; ++j) {
            std::int64_t g;
            std::cin >> g;
            mf.add_edge(h * w + i, i * w + j, inf);
            mf.add_edge(h * w + h + j, i * w + j, inf);
            mf.add_edge(i * w + j, t, g);
        }
    }
    std::int64_t sum = 0;
    for (int i = 0; i < h + w; ++i) {
        std::int64_t x;
        std::cin >> x;
        mf.add_edge(s, h * w + i, x);
        sum += x;
    }
    std::cout << sum - mf.flow(s, t) << '\n';

    return 0;
}
