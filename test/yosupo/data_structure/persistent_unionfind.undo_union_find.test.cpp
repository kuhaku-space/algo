// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/persistent_unionfind
#include <iostream>
#include <utility>
#include <vector>
#include "data_structure/undo_union_find.hpp"
#include "graph/graph.hpp"

struct PendingQuery {
    int ans_idx, u, v;
};

int main(void) {
    int n, q;
    std::cin >> n >> q;
    // クエリ列からバージョン木を作り、その上の DFS で unite と undo を繰り返してオフラインに処理する。
    // 頂点 i を訪れた時点の union find の状態が「バージョン i」に対応する。
    UndirectedListGraph<std::pair<int, int>> g(q + 1);
    std::vector<std::vector<PendingQuery>> pending(q + 1);
    for (int i = 0; i < q; ++i) {
        int t, k, u, v;
        std::cin >> t >> k >> u >> v;
        if (t == 0) g.add_edge(k + 1, i + 1, {u, v});
        else pending[k + 1].emplace_back(PendingQuery{i, u, v});
    }

    UndoUnionFind uf(n);
    std::vector<int> ans(q, -1);
    auto dfs = [&](auto self, int idx, int par) -> void {
        for (auto &pq : pending[idx]) ans[pq.ans_idx] = uf.same(pq.u, pq.v);
        for (auto e : g[idx]) {
            if (e.to() == par) continue;
            bool flag = uf.unite(e.weight().first, e.weight().second);
            self(self, e.to(), idx);
            if (flag) uf.undo();
        }
    };
    dfs(dfs, 0, -1);
    for (int x : ans) {
        if (x != -1) std::cout << x << '\n';
    }

    return 0;
}
