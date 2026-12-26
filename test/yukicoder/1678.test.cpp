// competitive-verifier: PROBLEM https://yukicoder.me/problems/no/1678
#include <cstdint>
#include <iostream>
#include <vector>
#include "flow/min_cost_flow.hpp"

// 財布の 1 枠を流量 1 とし、国を順にたどる。硬貨を持ち続けて交換する辺 j -> i の利益は a[i] - a[j] になる。
// 国を 1 つ進むごとに base だけ費用を上乗せして、すべての辺の費用を非負にする。
int main(void) {
    int n, k;
    std::cin >> n >> k;
    constexpr std::int64_t base = 1000000000;
    MinCostFlow<int, std::int64_t> mcf(n);
    std::vector<std::int64_t> a(n);
    for (int i = 0; i < n; ++i) {
        int m;
        std::cin >> a[i] >> m;
        while (m--) {
            int j;
            std::cin >> j;
            --j;
            if (a[j] < a[i]) mcf.add_edge(j, i, 1, base * (i - j) - (a[i] - a[j]));
        }
        if (i > 0) mcf.add_edge(i - 1, i, k, base);
    }
    if (n == 1) {
        std::cout << 0 << '\n';
        return 0;
    }
    std::cout << base * (n - 1) * k - mcf.flow(0, n - 1, k).second << '\n';

    return 0;
}
