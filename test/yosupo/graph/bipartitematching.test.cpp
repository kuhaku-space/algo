// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/bipartitematching
#include <iostream>
#include "flow/bipartite_matching.hpp"

int main(void) {
    int l, r, m;
    std::cin >> l >> r >> m;
    BipartiteMatching bm(l, r);
    while (m--) {
        int a, b;
        std::cin >> a >> b;
        bm.add_edge(a, b);
    }

    std::cout << bm.matching() << '\n';
    for (auto [a, b] : bm.get_pairs()) std::cout << a << ' ' << b << '\n';

    return 0;
}
