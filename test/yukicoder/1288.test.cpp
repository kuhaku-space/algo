// competitive-verifier: PROBLEM https://yukicoder.me/problems/no/1288
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>
#include "flow/min_cost_flow.hpp"

// 頂点 (i, j) は「i 文字目まで見て yuki の先頭 j 文字を取った」状態を表し、流量 1 が部分列 1 個に当たる。
// 取る文字は 1 個につき base だけ費用を上乗せして非負にし、何も取らない経路にも 4 個分を足して揃える。
int main(void) {
    int n;
    std::string str;
    std::cin >> n >> str;
    std::vector<std::int64_t> a(n);
    for (auto &x : a) std::cin >> x;

    constexpr std::int64_t base = 1000000000;
    const std::string yuki = "yuki";
    auto id = [](int i, int j) { return i * 5 + j; };
    MinCostFlow<int, std::int64_t> mcf((n + 1) * 5);
    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < 5; ++j) {
            mcf.add_edge(id(i, j), id(i + 1, j), n, 0);
            if (j < 4 && str[i] == yuki[j]) mcf.add_edge(id(i, j), id(i + 1, j + 1), 1, base - a[i]);
        }
    }
    int s = id(0, 0), t = id(n, 4);
    mcf.add_edge(s, t, n, base * 4);
    std::cout << base * 4 * n - mcf.flow(s, t, n).second << '\n';

    return 0;
}
