#pragma once
#include <algorithm>
#include <utility>
#include <vector>
#include "graph/euler_tour.hpp"
#include "graph/graph.hpp"
#include "graph/linear_lca.hpp"
#include "graph/rooted_tree.hpp"

/// @brief auxiliary tree（補助木 / virtual tree）
/// @details コンストラクタで LCA・Euler tour を前計算し、build(vs) で指定頂点集合に対する
///          圧縮木を何度でも構築できる。$\sum |vs|$ が小さければ各 `build` は $O(|vs| \log N)$。
/// @complexity 前計算 $O(N)$、$k$ 頂点の圧縮木構築 $O(k \log k)$
struct AuxiliaryTree {
    /// @brief build が返す圧縮木。根は補助木ノード 0 で、元の木の頂点番号と指定頂点フラグも保持する。
    /// @details 補助木ノードは元の木の行きがけ順に 0 から番号が振られる。親は `parent(x)` で引ける。
    /// @complexity 構築は補助木頂点数を $k$ として $O(k)$、参照は $O(1)$
    struct Tree : RootedTree {
        /// @brief 元頂点列・親列・指定頂点flagから圧縮木を構築する
        /// @complexity $O(k)$
        Tree(std::vector<int> _ord, std::vector<int> par, std::vector<bool> _f)
            : RootedTree(_ord.empty() ? -1 : 0, std::move(par)), ord(std::move(_ord)), f(std::move(_f)) {}

        /// @brief 補助木ノード x に対応する元の木の頂点番号
        /// @complexity $O(1)$
        int get_vertex(int x) const { return ord[x]; }
        /// @brief 補助木ノード x が指定頂点（LCA で補われた頂点でない）か
        /// @complexity $O(1)$
        bool is_specified(int x) const { return f[x]; }

      private:
        std::vector<int> ord;
        std::vector<bool> f;
    };

    /// @brief 木gを根rとしてLCAとEuler tourを前計算する
    /// @complexity $O(N)$
    template <graph_type G>
    AuxiliaryTree(const G &g, int r = 0) : lca(g, r), et(g, r) {}

    /// @brief 指定頂点集合 v に対する圧縮木を構築する。
    /// @complexity 指定頂点数を $k$ として $O(k\log k)$
    Tree build(std::vector<int> v) {
        std::sort(v.begin(), v.end(), [&](int x, int y) { return et.order(x) < et.order(y); });
        v.erase(std::unique(v.begin(), v.end()), v.end());
        std::vector<int> ord = v;
        int k = ord.size();
        for (int i = 0; i < k - 1; ++i) ord.emplace_back(lca(ord[i], ord[i + 1]));
        std::sort(ord.begin(), ord.end(), [&](int x, int y) { return et.order(x) < et.order(y); });
        ord.erase(std::unique(ord.begin(), ord.end()), ord.end());

        int m = ord.size();
        std::vector<int> par(m);
        std::vector<int> stk;
        stk.reserve(m);
        for (int i = 0; i < m; ++i) {
            while (!stk.empty() && et.right(ord[stk.back()]) <= et.left(ord[i])) stk.pop_back();
            par[i] = (stk.empty() ? -1 : stk.back());
            stk.emplace_back(i);
        }
        std::vector<bool> f(m);
        int x = 0;
        for (int i = 0; i < m; ++i) {
            if (x < k && ord[i] == v[x]) {
                f[i] = true;
                ++x;
            }
        }
        return Tree(std::move(ord), std::move(par), std::move(f));
    }

  private:
    linear_lca lca;
    euler_tour et;
};
