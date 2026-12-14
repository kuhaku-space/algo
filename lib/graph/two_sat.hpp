#pragma once
#include <cassert>
#include <utility>
#include <vector>
#include "graph/strongly_connected_components.hpp"
#include "internal/internal_csr.hpp"

/// @brief 2-SAT
/// @details 変数 $x_i$ を含意グラフの 2 頂点（$2i$ が偽、$2i+1$ が真）で表し、強連結成分分解で解く。
/// @complexity 変数数を $V$、節数を $C$ として構築 $O(V)$、求解 $O(V+C)$
struct TwoSat {
    /// @brief n変数の2-SATを構築する
    /// @complexity $O(V)$
    explicit TwoSat(int n) : _size(n), _answer(n) {}

    /// @brief 節 $(x_i = f) \lor (x_j = g)$ を追加する
    /// @complexity 償却 $O(1)$
    void add_clause(int i, bool f, int j, bool g) {
        assert(0 <= i && i < _size);
        assert(0 <= j && j < _size);
        // ¬(x_i = f) ⇒ (x_j = g) と ¬(x_j = g) ⇒ (x_i = f)
        edges.emplace_back(2 * i + !f, 2 * j + g);
        edges.emplace_back(2 * j + !g, 2 * i + f);
    }

    /// @brief 充足可能か判定し、可能なら `answer()` で解を取れるようにする
    /// @complexity $O(V+C)$
    bool satisfiable() {
        // strongly_connected_components の成分番号はトポロジカル順なので、後ろの成分にある側を真にすれば矛盾しない
        auto comp = strongly_connected_components(internal::Csr<int>(2 * _size, edges));
        for (int i = 0; i < _size; ++i) {
            if (comp[2 * i] == comp[2 * i + 1]) return false;
            _answer[i] = comp[2 * i] < comp[2 * i + 1];
        }
        return true;
    }

    /// @brief 直前の `satisfiable()` が `true` を返したときの各変数の真偽値を返す
    /// @complexity $O(1)$
    const std::vector<bool> &answer() const { return _answer; }

  private:
    int _size;
    std::vector<bool> _answer;
    std::vector<std::pair<int, int>> edges;
};
