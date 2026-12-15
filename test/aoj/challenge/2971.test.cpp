// competitive-verifier: PROBLEM https://onlinejudge.u-aizu.ac.jp/problems/2971
#include <iostream>
#include "algebra/group.hpp"
#include "data_structure/potentialized_union_find.hpp"
#include "number_theory/hash_int.hpp"

using S = MultiplicativeGroup<HashInt>;

int main(void) {
    int n, m;
    std::cin >> n >> m;
    PotentializedUnionFind<S> uf(n);
    while (m--) {
        int u, v, w;
        std::cin >> u >> v >> w;
        --u, --v;
        if (uf.same(u, v)) {
            if (uf.diff(u, v) != S(w)) {
                std::cout << "No\n";
                return 0;
            }
        } else {
            uf.unite(u, v, S(w));
        }
    }
    std::cout << "Yes\n";

    return 0;
}
