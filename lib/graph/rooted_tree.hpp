#pragma once
#include <cassert>
#include <utility>
#include <vector>
#include "graph/graph.hpp"

/// @brief 根と親を持つ根付き木
/// @details `UndirectedListGraph<void>` に根と各頂点の親を持たせたもの。親と子を結ぶ無向辺を持つので、
/// そのままグラフとして木のアルゴリズムに渡せる。木を作るライブラリ（`cartesian_tree`・`dominator_tree`・
/// `centroid_decomposition_tree` など）はこの型で返す。
/// 根以外で親が $-1$ の頂点は、どの頂点とも辺を持たない孤立点になる（根から到達できない頂点を表す）。
/// @complexity 構築は $O(n)$、`root`・`parent` は $O(1)$
/// @code
/// #include <iostream>
/// #include <vector>
/// #include "graph/rooted_tree.hpp"
///
/// int main() {
///     // 根 0、0 の子が 1・2、1 の子が 3。頂点 4 は根から到達できない
///     std::vector<int> par = {-1, 0, 0, 1, -1};
///     RootedTree t(0, par);
///     std::cout << t.root() << ' ' << t.size() << '\n';
///     for (int v = 0; v < t.size(); ++v) std::cout << t.parent(v) << ' ' << t[v].size() << '\n';
/// }
/// @endcode
struct RootedTree : UndirectedListGraph<void> {
    /// @brief 頂点を持たない木を構築する。根は $-1$
    /// @complexity $O(1)$
    RootedTree() : UndirectedListGraph<void>(), _root(-1), _parent() {}

    /// @brief 根 `r` と親配列 `par` から木を構築する
    /// @details 頂点番号の昇順に、親を持つ各頂点 `v` について辺 (`par[v]`, `v`) を追加する。
    /// よって辺 ID は、親を持つ頂点に頂点番号の昇順で 0 から振ったものになる。
    /// @param r 根。頂点数が 0 なら $-1$、それ以外なら `par[r] == -1` であること（`assert` する）
    /// @param par 長さ $n$ の配列。`par[v]` は頂点 `v` の親で、根と根から到達できない頂点は $-1$
    /// @complexity $O(n)$
    RootedTree(int r, std::vector<int> par) : UndirectedListGraph<void>(par.size()), _root(r), _parent(std::move(par)) {
        int n = _parent.size();
        assert(n == 0 ? r == -1 : 0 <= r && r < n && _parent[r] == -1);
        for (int v = 0; v < n; ++v) {
            if (_parent[v] == -1) continue;
            assert(0 <= _parent[v] && _parent[v] < n);
            add_edge(_parent[v], v);
        }
    }

    /// @brief 根を返す。頂点数が 0 なら $-1$
    /// @complexity $O(1)$
    int root() const { return _root; }

    /// @brief 頂点 `v` の親を返す。根と根から到達できない頂点は $-1$
    /// @complexity $O(1)$
    int parent(int v) const {
        assert(0 <= v && v < size());
        return _parent[v];
    }

    /// @brief 親配列を返す。根と根から到達できない頂点は $-1$
    /// @complexity $O(1)$
    const std::vector<int> &parents() const { return _parent; }

  private:
    int _root;
    std::vector<int> _parent;
};
