// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/dominatortree
#include <iostream>
#include "graph/dominator_tree.hpp"
#include "graph/edge_input.hpp"

int main() {
    int n, m, s;
    std::cin >> n >> m >> s;
    edge_input<void> ei(m, 0);
    auto g = ei.to_directed(n);

    auto t = dominator_tree(g, s);
    for (int i = 0; i < n; ++i) std::cout << (i == s ? s : t.parent(i)) << " \n"[i + 1 == n];

    return 0;
}
