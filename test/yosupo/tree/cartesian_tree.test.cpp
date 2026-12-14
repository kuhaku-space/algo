// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/cartesian_tree
#include <iostream>
#include <vector>
#include "graph/cartesian_tree.hpp"

int main(void) {
    int n;
    std::cin >> n;
    std::vector<int> a(n);
    for (auto &e : a) std::cin >> e;
    auto t = cartesian_tree(a);
    for (int i = 0; i < n; ++i) {
        int p = t.parent(i);
        std::cout << (p == -1 ? i : p) << (i == n - 1 ? '\n' : ' ');
    }

    return 0;
}
