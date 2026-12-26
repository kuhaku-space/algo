// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/bipartite_independent_set
#include <iostream>
#include <vector>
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
    mf.flow(s, t);

    // 最小カットで切られる頂点が最小頂点被覆で、残りが最大独立集合になる。
    auto cut = mf.min_cut(s);
    std::vector<int> ans;
    for (int i = 0; i < l + r; ++i) {
        if (cut[i] == (i < l)) ans.emplace_back(i);
    }

    std::cout << ans.size() << '\n';
    for (int i = 0; i < (int)ans.size(); ++i) std::cout << ans[i] << (i + 1 < (int)ans.size() ? ' ' : '\n');

    return 0;
}
