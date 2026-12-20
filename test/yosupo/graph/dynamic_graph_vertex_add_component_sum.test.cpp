// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/dynamic_graph_vertex_add_component_sum
#include <cstdint>
#include <iostream>
#include <vector>
#include "algebra/monoid.hpp"
#include "data_structure/offline_dynamic_connectivity.hpp"

int main(void) {
    std::cin.tie(nullptr);
    std::ios::sync_with_stdio(false);
    int n, q;
    std::cin >> n >> q;
    std::vector<std::int64_t> a(n);
    for (auto &e : a) std::cin >> e;
    OfflineDynamicConnectivity<monoid::Add<std::int64_t>> dc(a, q);
    std::vector<int> query_vertex(q, -1);
    for (int i = 0; i < q; ++i) {
        int t;
        std::cin >> t;
        if (t == 0 || t == 1) {
            int u, v;
            std::cin >> u >> v;
            if (t == 0) dc.add(i, u, v);
            else dc.erase(i, u, v);
        } else if (t == 2) {
            int v;
            std::int64_t x;
            std::cin >> v >> x;
            dc.apply(i, v, x);
        } else {
            std::cin >> query_vertex[i];
        }
    }
    dc.build();
    std::vector<std::int64_t> ans(q);
    dc.solve([&](int i) {
        if (query_vertex[i] != -1) ans[i] = dc.prod(query_vertex[i]);
    });
    for (int i = 0; i < q; ++i) {
        if (query_vertex[i] != -1) std::cout << ans[i] << '\n';
    }

    return 0;
}
