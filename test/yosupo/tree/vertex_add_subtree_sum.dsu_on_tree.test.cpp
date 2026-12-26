// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/vertex_add_subtree_sum
#include <cstdint>
#include <iostream>
#include <utility>
#include <vector>
#include "data_structure/fenwick_tree.hpp"
#include "graph/dsu_on_tree.hpp"
#include "graph/edge_input.hpp"

int main(void) {
    int n, q;
    std::cin >> n >> q;
    // 初期値も加算とみなし、(頂点, 加える値) を時刻順に並べる。
    std::vector<std::pair<int, int>> adds(n);
    for (int i = 0; i < n; ++i) {
        adds[i].first = i;
        std::cin >> adds[i].second;
    }
    EdgeInput<void> ei;
    for (int i = 1; i < n; ++i) {
        int p;
        std::cin >> p;
        ei.emplace(p, i);
    }
    auto g = ei.to_directed(n);
    std::vector<std::vector<std::pair<int, int>>> queries(n);  // 頂点ごとの (答えの番号, 時刻)
    int query_count = 0;
    while (q--) {
        int c, v;
        std::cin >> c >> v;
        if (c == 0) {
            int x;
            std::cin >> x;
            adds.emplace_back(v, x);
        } else {
            queries[v].emplace_back(query_count++, adds.size());
        }
    }

    std::vector<int> vertices(adds.size());
    for (int i = 0; i < (int)adds.size(); ++i) vertices[i] = adds[i].first;
    DsuOnTree dsu(g, vertices);
    std::vector<std::int64_t> ans(query_count);
    FenwickTree<std::int64_t> ft(adds.size());
    std::vector<int> added;
    auto rem = [&](int v) {
        for (auto &[idx, time] : queries[v]) ans[idx] = ft.sum(time);
    };
    auto clear = [&]() {
        for (int i : added) ft.add(i, -adds[i].second);
        added.clear();
    };
    auto query = [&](int i) {
        ft.add(i, adds[i].second);
        added.emplace_back(i);
    };
    dsu.solve(rem, clear, query);
    for (auto x : ans) std::cout << x << '\n';

    return 0;
}
