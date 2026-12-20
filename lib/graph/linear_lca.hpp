#pragma once
#include <algorithm>
#include <utility>
#include <vector>
#include "algebra/monoid.hpp"
#include "data_structure/linear_sparse_table.hpp"
#include "graph/graph.hpp"

/// @brief 線形前処理・定数時間クエリのLCA
/// @details Euler Tourと$\pm1$ RMQ用の線形Sparse Tableを利用する。
/// @complexity 構築は頂点数を $n$ として $O(n)$、`lca` は $O(1)$
struct LinearLca {
  private:
    // (深さ, 頂点) の最小値。Euler Tour の区間で深さが最小の頂点は LCA だけ
    using M = monoid::ArgMin<int>;
    using S = M::value_type;

  public:
    /// @brief 木gを根rとしてLCAを前計算する
    /// @complexity $O(n)$
    template <graph_type G>
    LinearLca(const G &g, int r = 0) : ord(g.size(), -1), lst() {
        std::vector<S> v;
        std::vector<std::pair<int, int>> stk;
        stk.reserve(2 * g.size());
        stk.emplace_back(r, 0);
        while (!stk.empty()) {
            auto [x, d] = stk.back();
            stk.pop_back();
            if (x < 0) {
                v.emplace_back(d, ~x);
                continue;
            }
            ord[x] = v.size();
            v.emplace_back(d, x);
            for (auto e : g[x]) {
                if (ord[e.to()] != -1) continue;
                stk.emplace_back(~x, d);
                stk.emplace_back(e.to(), d + 1);
            }
        }
        lst = LinearSparseTable<M>(v);
    }

    /// @brief uとvのLCAを返す
    /// @complexity $O(1)$
    int operator()(int u, int v) const { return lca(u, v); }

    /// @brief uとvのLCAを返す
    /// @complexity $O(1)$
    int lca(int u, int v) const {
        auto [l, r] = std::minmax(ord[u], ord[v]);
        return lst.prod(l, r + 1).second;
    }

  private:
    std::vector<int> ord;
    LinearSparseTable<M> lst;
};
