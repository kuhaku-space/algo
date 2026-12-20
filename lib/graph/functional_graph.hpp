#pragma once
#include <cstdint>
#include <utility>
#include <vector>
#include "graph/heavy_light_decomposition.hpp"
#include "internal/internal_csr.hpp"

/// @brief 各頂点の出次数が1のfunctional graph
/// @complexity 構築は $O(V)$、単一頂点の遷移・距離問合せは $O(\log V)$
struct FunctionalGraph {
    /// @brief 空のfunctional graphを構築する
    /// @complexity $O(1)$
    FunctionalGraph() = default;

    /// @brief 各頂点の遷移先toから構築する
    /// @details `_to` はコピーして保持するので、一時オブジェクトを渡してもよい。
    /// @complexity $O(V)$
    FunctionalGraph(std::vector<int> _to) : _size(_to.size()), to(std::move(_to)), _root(_size, -1), g(), hld() {
        for (int i = 0; i < _size; ++i) {
            int x = i;
            while (_root[x] == -1) {
                _root[x] = i;
                x = to[x];
            }
            int r = (_root[x] == i ? x : _root[x]);
            x = i;
            while (r != i && _root[x] == i) {
                _root[x] = r;
                x = to[x];
            }
        }
        std::vector<std::pair<int, int>> edges;
        edges.reserve(_size);
        for (int i = 0; i < _size; ++i) {
            if (_root[i] == i) edges.emplace_back(_size, i);
            else edges.emplace_back(to[i], i);
        }
        g = internal::Csr<int>(_size + 1, edges);
        hld = HeavyLightDecomposition(g, _size);
    }

    /// @brief 頂点数を返す
    /// @complexity $O(1)$
    constexpr int size() const { return _size; }

    /// @brief 頂点vからstep回遷移した頂点を返す
    /// @complexity $O(\log V)$
    int jump(int v, std::uint64_t step) const {
        int d = hld.get_depth(v);
        if (step <= (std::uint64_t)d - 1) return hld.jump(v, _size, step);
        v = _root[v];
        step -= d - 1;
        int bottom = to[v];
        int c = hld.get_depth(bottom);
        step %= c;
        if (step == 0) return v;
        return hld.jump(bottom, _size, step - 1);
    }

    /// @brief 全頂点からstep回遷移した頂点をまとめて返す
    /// @complexity $O(V)$
    std::vector<int> jump_all(std::uint64_t step) const {
        std::vector<int> res(_size, -1);
        std::vector<std::pair<int, int>> query;
        std::vector<std::pair<int, int>> edges;
        for (int v = 0; v < _size; ++v) {
            int d = hld.get_depth(v);
            int r = _root[v];
            if ((std::uint64_t)d - 1 > step) {
                edges.emplace_back(v, (int)query.size());
                query.emplace_back(v, step);
            } else {
                std::int64_t k = step - (d - 1);
                int bottom = to[r];
                int c = hld.get_depth(bottom);
                k %= c;
                if (k == 0) {
                    res[v] = r;
                    continue;
                }
                edges.emplace_back(bottom, (int)query.size());
                query.emplace_back(v, k - 1);
            }
        }
        internal::Csr<int> query_csr(_size, edges);

        // 反復 DFS（再帰だと長い鎖でスタックオーバーフローしうる）。
        // path は反転木の根から今の頂点までの道、pos は path[i] の子を走査する elist 上の位置。
        std::vector<int> path, pos;
        auto enter = [&](int v) {
            path.emplace_back(v);
            pos.emplace_back(g.start[v]);
            for (int id : query_csr[v]) res[query[id].first] = path[path.size() - 1 - query[id].second];
        };
        for (int u : g[_size]) {
            enter(u);
            while (!path.empty()) {
                int v = path.back();
                if (pos.back() < g.start[v + 1]) {
                    enter(g.elist[pos.back()++]);
                } else {
                    path.pop_back();
                    pos.pop_back();
                }
            }
        }
        return res;
    }

    /// @brief uからvへ到達するまでの遷移回数を返し、到達不能なら-1を返す
    /// @complexity $O(1)$
    int dist(int u, int v) const {
        if (_root[u] != _root[v]) return -1;
        int du = hld.get_depth(u), dv = hld.get_depth(v);
        // 反転木で v が u の祖先なら、木を上るだけで着く
        if (is_ancestor(v, u)) return du - dv;
        // そうでなければ根まで上ってから閉路を回るので、v は閉路上になければならない
        if (!in_cycle(v)) return -1;
        return du + cycle_length(u) - dv;
    }

    /// @brief uから0回以上の遷移でvへ到達できるか返す
    /// @details `u == v` なら `true`。`dist(u, v) != -1` と同値。
    /// @complexity $O(1)$
    bool reachable(int u, int v) const {
        if (_root[u] != _root[v]) return false;
        // 反転木で v が u の祖先なら木を上るだけで着き、そうでなければ v が閉路上にあれば着く
        return is_ancestor(v, u) || in_cycle(v);
    }

    /// @brief vが流入するサイクルの長さを返す
    /// @complexity $O(1)$
    int cycle_length(int v) const {
        v = _root[v];
        return hld.get_depth(to[v]);
    }

    /// @brief すべてのサイクルを頂点列として返す
    /// @complexity $O(V)$
    std::vector<std::vector<int>> get_cycles() const {
        std::vector<std::vector<int>> res;
        for (int v = 0; v < _size; ++v) {
            if (v == _root[v]) res.emplace_back(get_cycle(v));
        }
        return res;
    }

    /// @brief vが流入するサイクルの代表頂点を返す
    /// @complexity $O(1)$
    int root(int v) const { return _root[v]; }

    /// @brief 反転木上の深さを返す
    /// @complexity $O(1)$
    int depth(int v) const { return hld.get_depth(v); }

    /// @brief vがサイクル上にあるか返す
    /// @complexity $O(1)$
    bool in_cycle(int v) const {
        // 閉路は反転木の根 root(v) から to[root(v)] までの道になっている
        return is_ancestor(v, to[_root[v]]);
    }

    /// @brief 同じ反転木に属するuとvのLCAを返す
    /// @complexity $O(\log V)$
    int lca(int u, int v) const { return hld.lca(u, v); }

  private:
    int _size = 0;
    std::vector<int> to;
    std::vector<int> _root;
    internal::Csr<int> g;
    HeavyLightDecomposition hld;

    // 反転木で u が v の祖先（u == v を含む）か返す
    bool is_ancestor(int u, int v) const {
        auto [l, r] = hld.subtree(u);
        int x = hld.get(v);
        return l <= x && x < r;
    }

    std::vector<int> get_cycle(int v) const {
        std::vector<int> res(1, v);
        int u = to[v];
        while (u != v) res.emplace_back(u), u = to[u];
        return res;
    }
};
