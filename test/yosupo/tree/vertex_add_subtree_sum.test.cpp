// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/vertex_add_subtree_sum
#include <cstdint>
#include <iostream>
#include <vector>
#include "algebra/monoid.hpp"
#include "data_structure/segment_tree.hpp"
#include "graph/edge_input.hpp"
#include "graph/euler_tour.hpp"

int main(void) {
    int n, q;
    std::cin >> n >> q;
    std::vector<int> a(n);
    for (auto &e : a) std::cin >> e;
    EdgeInput<void> ei;
    for (int i = 1; i < n; ++i) {
        int p;
        std::cin >> p;
        ei.emplace(p, i);
    }
    auto g = ei.to_undirected(n);
    EulerTour et(g);
    SegmentTree<monoid::Add<std::int64_t>> st(n);
    for (int i = 0; i < n; ++i) st.set(et.left(i), a[i]);
    while (q--) {
        int c, v;
        std::cin >> c >> v;
        if (c == 0) {
            int x;
            std::cin >> x;
            st[et.left(v)] += x;
        } else {
            auto [l, r] = et[v];
            std::cout << st.prod(l, r) << '\n';
        }
    }

    return 0;
}
