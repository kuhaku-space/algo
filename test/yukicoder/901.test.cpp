// competitive-verifier: PROBLEM https://yukicoder.me/problems/no/901
#include <cstdint>
#include <iostream>
#include <vector>
#include "data_structure/segment_tree.hpp"
#include "graph/auxiliary_tree.hpp"
#include "graph/edge_input.hpp"
#include "graph/heavy_light_decomposition.hpp"

int main(void) {
    int n;
    std::cin >> n;
    EdgeInput<std::int64_t> ei(n - 1, 0);
    auto g = ei.to_undirected(n);
    HeavyLightDecomposition hld(g);
    SegmentTree<monoid::Add<std::int64_t>> st(n);
    auto f = [&](auto self, int x, int p) -> void {
        for (auto e : g[x]) {
            if (e.to() == p) continue;
            st.set(hld.get(e.to()), e.weight());
            self(self, e.to(), x);
        }
    };
    f(f, 0, -1);

    AuxiliaryTree at(g);
    int q;
    std::cin >> q;
    while (q--) {
        int k;
        std::cin >> k;
        std::vector<int> x(k);
        for (auto &e : x) std::cin >> e;
        auto tr = at.build(x);
        std::int64_t ans = 0;
        auto g = [&](int x, int y) { ans += st.prod(x, y); };
        auto dfs = [&](auto self, int v, int p) -> void {
            for (auto e : tr[v]) {
                if (e.to() == p) continue;
                hld.for_each_edge(tr.get_vertex(v), tr.get_vertex(e.to()), g);
                self(self, e.to(), v);
            }
        };
        dfs(dfs, 0, -1);
        std::cout << ans << '\n';
    }

    return 0;
}
