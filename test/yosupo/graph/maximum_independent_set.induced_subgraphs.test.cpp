// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/maximum_independent_set
#include <algorithm>
#include <iostream>
#include <vector>
#include "graph/connected_components.hpp"
#include "graph/edge_input.hpp"
#include "graph/induced_subgraphs.hpp"
#include "graph/maximum_independent_set.hpp"

int main(void) {
    int n, m;
    std::cin >> n >> m;
    EdgeInput<void> ei(m, 0);
    auto g = ei.to_undirected(n);
    // 連結成分ごとに解いて合わせる
    auto parts = induced_subgraphs(g, connected_components(g));
    std::vector<int> ans;
    for (int k = 0; k < (int)parts.graphs.size(); ++k) {
        for (int v : maximum_independent_set(parts.graphs[k])) ans.emplace_back(parts.vertices[k][v]);
    }
    std::sort(ans.begin(), ans.end());
    std::cout << ans.size() << '\n';
    for (int i = 0; i < (int)ans.size(); ++i) std::cout << ans[i] << (i == (int)ans.size() - 1 ? '\n' : ' ');

    return 0;
}
