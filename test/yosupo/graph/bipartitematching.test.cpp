// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/bipartitematching
#include <cassert>
#include <iostream>
#include <utility>
#include <vector>
#include "flow/bipartite_matching.hpp"
#include "flow/max_flow.hpp"

int main(void) {
    int l, r, m;
    std::cin >> l >> r >> m;
    std::vector<std::pair<int, int>> p(m);
    for (auto &[a, b] : p) std::cin >> a >> b;

    BipartiteMatching bm(l, r);
    for (auto [a, b] : p) bm.add_edge(a, b);
    int ans = bm.matching();

    MaxFlow<int> mf(l + r + 2);
    int s = l + r, t = s + 1;
    for (auto [a, b] : p) mf.add_edge(a, l + b, 1);
    for (int i = 0; i < l; ++i) mf.add_edge(s, i, 1);
    for (int i = 0; i < r; ++i) mf.add_edge(l + i, t, 1);
    assert(mf.flow(s, t) == ans);

    // 最大マッチングは一意ではないため組は比べず、流量のある辺が同じサイズのマッチングになることを確かめる。
    int size = 0;
    std::vector<bool> used(l + r);
    for (int i = 0; i < m; ++i) {
        if (mf.get_edge(i).flow == 0) continue;
        auto [a, b] = p[i];
        assert(!used[a] && !used[l + b]);
        used[a] = used[l + b] = true;
        ++size;
    }
    assert(size == ans);

    std::cout << ans << '\n';
    for (auto [a, b] : bm.get_pairs()) std::cout << a << ' ' << b << '\n';

    return 0;
}
