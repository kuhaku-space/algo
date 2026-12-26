// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/bipartitematching
#include <iostream>
#include "flow/max_flow.hpp"

int main(void) {
    int l, r, m;
    std::cin >> l >> r >> m;
    int s = l + r, t = s + 1;
    MaxFlow<int> mf(l + r + 2);
    for (int i = 0; i < m; ++i) {
        int a, b;
        std::cin >> a >> b;
        mf.add_edge(a, l + b, 1);
    }
    for (int i = 0; i < l; ++i) mf.add_edge(s, i, 1);
    for (int i = 0; i < r; ++i) mf.add_edge(l + i, t, 1);

    std::cout << mf.flow(s, t) << '\n';
    for (int i = 0; i < m; ++i) {
        auto e = mf.get_edge(i);
        if (e.flow == 1) std::cout << e.from << ' ' << e.to - l << '\n';
    }

    return 0;
}
