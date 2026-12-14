// competitive-verifier: PROBLEM https://onlinejudge.u-aizu.ac.jp/problems/GRL_1_B
#include <cassert>
#include <iostream>
#include <limits>
#include <vector>
#include "graph/edge_input.hpp"
#include "graph/shortest_path.hpp"

int main(void) {
    int n, m, r;
    std::cin >> n >> m >> r;
    edge_input<int> ei(m, 0);
    auto g = ei.to_directed(n);

    auto dist_spfa = shortest_path_spfa(g, r);
    auto dist_negative = shortest_path_negative(g, r);

    bool has_negative_cycle = dist_spfa.empty();
    assert(shortest_path_spfa_tree(g, r).dist.empty() == has_negative_cycle);
    bool has_negative_cycle_from_sentinel = false;
    for (int i = 0; i < n; ++i) {
        if (dist_negative[i] == std::numeric_limits<int>::lowest()) has_negative_cycle_from_sentinel = true;
    }
    assert(has_negative_cycle == has_negative_cycle_from_sentinel);

    if (has_negative_cycle) {
        std::cout << "NEGATIVE CYCLE\n";
        return 0;
    }

    assert(dist_spfa == dist_negative);
    // 経路復元版も同じ距離を返し、復元した経路の重みの和が距離に一致する
    auto tree_spfa = shortest_path_spfa_tree(g, r);
    auto tree_negative = shortest_path_negative_tree(g, r);
    assert(tree_spfa.dist == dist_spfa && tree_negative.dist == dist_negative);
    for (auto *tree : {&tree_spfa, &tree_negative}) {
        for (int t = 0; t < n; ++t) {
            assert(tree->has_path(t) == (dist_spfa[t] != std::numeric_limits<int>::max()));
            if (!tree->has_path(t)) continue;
            auto vs = tree->path(t);
            auto es = tree->edge_path(t);
            assert(vs.front() == r && vs.back() == t && vs.size() == es.size() + 1);
            int sum = 0;
            for (int i = 0; i < (int)es.size(); ++i) {
                auto &e = g.get_edge(es[i]);
                assert(e.from() == vs[i] && e.to() == vs[i + 1]);
                sum += e.weight();
            }
            assert(sum == dist_spfa[t]);
        }
    }
    for (int i = 0; i < n; ++i) {
        if (dist_spfa[i] != std::numeric_limits<int>::max()) std::cout << dist_spfa[i] << '\n';
        else std::cout << "INF\n";
    }

    return 0;
}
