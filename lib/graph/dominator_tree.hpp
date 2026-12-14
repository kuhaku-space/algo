#pragma once
#include <algorithm>
#include <cassert>
#include <utility>
#include <vector>
#include "graph/graph.hpp"
#include "internal/internal_csr.hpp"

/// @brief 支配木（Lengauer-Tarjan 法）
/// @details 始点 `root` から到達可能な各頂点 $v$ について、その直接支配点
///          (immediate dominator) $\mathrm{idom}(v)$ を計算する。`root` から $v$ への
///          すべての経路が必ず通る頂点のうち、$v$ に最も近いものが $\mathrm{idom}(v)$。
///          $\mathrm{idom}(root) = root$ とする。`root` から到達不能な頂点は $-1$。
///          辺の重みは無視し、`g[v]` の各辺を $v$ から `to()` への有向辺として扱う
///          （無向グラフは往復の 2 本を持つものとして扱う）。
/// @tparam G グラフ型。`size()` と `g[v]` だけを使うので、`graph_type` を満たせば
///         `ListGraph<T>` / `CsrGraph<T>` / `GridGraph` のいずれでもよい
/// @complexity 構築は $O((V+E)\alpha(V))$、問合せは $O(1)$
template <graph_type G>
struct dominator_tree {
    /// @brief 始点rootからの支配木を構築する
    /// @param g 有向グラフ
    /// @param root 支配関係の始点
    /// @complexity $O((V+E)\alpha(V))$
    dominator_tree(const G &g, int root = 0) : _size(g.size()), _root(root), _idom(_size, -1) {
        assert(0 <= root && root < _size);
        build(g);
    }

    /// @brief 直接支配点を取得する（root は自分自身、到達不能な頂点は -1）
    /// @complexity $O(1)$
    int idom(int v) const { return _idom[v]; }
    /// @brief 直接支配点の配列を取得する
    /// @complexity $O(1)$
    const std::vector<int> &idom() const { return _idom; }

  private:
    int _size, _root;
    std::vector<int> _idom;

    void build(const G &g) {
        std::vector<int> ord(_size, -1);       // 頂点 → DFS 番号
        std::vector<int> rev;                  // DFS 番号 → 頂点
        std::vector<int> par(_size, -1);       // DFS 木の親（DFS 番号）
        std::vector<int> semi(_size, -1);      // 半支配点（DFS 番号）
        std::vector<int> idom_ord(_size, -1);  // idom（DFS 番号）
        std::vector<int> uf(_size, -1);        // union-find の親
        std::vector<int> mn(_size);            // パス上で semi 最小の頂点
        std::vector<std::vector<int>> bucket(_size);

        // root からの DFS で番号付けする（明示スタックで非再帰化）。
        // stack には (頂点, 親の DFS 番号) を積む。同じ頂点が複数回積まれても、最後に積んだもの
        // （= 最後に訪れた隣接頂点からのもの）が先に取り出されるので、DFS 木になる。
        // 支配木は DFS の訪問順に依らないので、隣接辺は前から積む。
        // 同時に、到達可能な頂点の間の逆辺を (終点, 始点の DFS 番号) として集める。
        std::vector<std::pair<int, int>> stk, redges;
        stk.emplace_back(_root, -1);
        while (!stk.empty()) {
            auto [v, p] = stk.back();
            stk.pop_back();
            if (ord[v] != -1) continue;
            int t = rev.size();
            ord[v] = t;
            par[t] = p;
            rev.emplace_back(v);
            uf[t] = mn[t] = semi[t] = t;
            for (auto &&e : g[v]) {
                int w = e.to();
                redges.emplace_back(w, t);
                if (ord[w] == -1) stk.emplace_back(w, t);
            }
        }

        int m = rev.size();
        // 前駆の DFS 番号を頂点ごとにまとめる（到達可能な頂点から出る辺だけを集めてある）
        internal::Csr<int> radj(_size, redges);

        // semi[v] 最小の頂点を返す経路圧縮付き find（明示スタックで非再帰化）
        std::vector<int> path;
        auto eval = [&](int v) -> int {
            path.clear();
            while (uf[v] != v) {
                path.emplace_back(v);
                v = uf[v];
            }
            // 根 v に向かって巻き戻しながら mn を更新し、経路圧縮する
            for (auto it = path.rbegin(); it != path.rend(); ++it) {
                int u = *it;
                if (semi[mn[uf[u]]] < semi[mn[u]]) mn[u] = mn[uf[u]];
                uf[u] = v;
            }
            return v;
        };

        // DFS 番号の大きい順に半支配点を確定させる
        for (int t = m - 1; t >= 1; --t) {
            int v = rev[t];
            for (int s : radj[v]) {
                eval(s);
                semi[t] = std::min(semi[t], semi[mn[s]]);
            }
            bucket[semi[t]].emplace_back(t);

            // 親へ向けて bucket を処理
            int p = par[t];
            for (int s : bucket[p]) {
                eval(s);
                idom_ord[s] = (semi[mn[s]] < p) ? mn[s] : p;
            }
            bucket[p].clear();

            // t を DFS 木の親に連結
            uf[t] = p;
        }

        // idom を DFS 番号順に確定
        for (int t = 1; t < m; ++t) {
            if (idom_ord[t] != semi[t]) idom_ord[t] = idom_ord[idom_ord[t]];
        }

        _idom[_root] = _root;
        for (int t = 1; t < m; ++t) _idom[rev[t]] = rev[idom_ord[t]];
    }
};
