// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/staticrmq
#include <iostream>
#include <vector>
#include "algebra/monoid.hpp"
#include "data_structure/disjoint_sparse_table.hpp"

int main(void) {
    std::cin.tie(nullptr);
    std::ios::sync_with_stdio(false);
    int n, q;
    std::cin >> n >> q;
    std::vector<int> a(n);
    for (auto &e : a) std::cin >> e;
    DisjointSparseTable<monoid::Min<int>> st(a);
    while (q--) {
        int l, r;
        std::cin >> l >> r;
        std::cout << st.prod(l, r) << '\n';
    }

    return 0;
}
