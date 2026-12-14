#pragma once
#include <cassert>
#include <utility>
#include <vector>
#include "graph/graph.hpp"

/// @brief DSU on Tree
/// @tparam G グラフ型（`list_graph<T>` / `csr_graph<T>` のいずれでも可）
/// @complexity 前処理 $O(n+q)$、solveはcallback呼出し $O((n+q)\log n)$ 回
template <graph_type G>
struct dsu_on_tree {
    /// @brief 頂点ごとのquery列に対するDSU on Tree順序を構築する
    /// @complexity $O(n+q)$
    dsu_on_tree(const G &_g, const std::vector<int> &query, int r = 0)
        : g(_g), size(_g.size()), root(r), par(size, -1), sub(), euler(size), left(size), right(size),
          heavy_path(size, -1), query_order(query.size()), query_size(size) {
        if (size == 0) return;
        for (int x : query) ++query_size[x];
        sub = query_size;
        dfs_sz(root);
        if (size > 1) {
            int pos = 0, len = 0;
            dfs_hld(root, pos, len);
        }
        std::vector<int> cnt = left;
        for (int i = 0; i < (int)query.size(); ++i) query_order[cnt[query[i]]++] = i;
    }

    /// @brief 各頂点を1queryとしたDSU on Tree順序を構築する
    /// @complexity $O(n)$
    dsu_on_tree(const G &_g, int r = 0)
        : g(_g), size(_g.size()), root(r), par(size, -1), sub(size, 1), euler(size), left(size), right(size),
          heavy_path(size, -1), query_order(), query_size(size, 1) {
        if (size == 0) return;
        dfs_sz(root);
        if (size > 1) {
            int pos = 0, len = 0;
            dfs_hld(root, pos, len);
        }
        query_order = euler;
    }

    /// @brief query追加・頂点回答・状態clearのcallbackで全頂点を処理する
    /// @complexity callback呼出し $O((n+q)\log n)$ 回
    template <class F, class Clr, class H>
    void solve(F &rem, Clr &clear, H &query) {
        if (size == 0) return;
        // 反復版（再帰だと深い木でスタックオーバーフローしうる）。
        // 各フレームは light 子を走査する idx と heavy 再帰済みフラグ heavy_done を持つ。
        // light 子から戻った直後に clear()、heavy 子から戻った後に query/rem を行い、
        // 元の再帰と同じ呼び出し順序を再現する。
        struct frame {
            int v, idx;
            bool heavy_done, pending_clear;
            internal::adjacency_ref<G> adj;  // 1 回だけ評価した g[v]
        };
        std::vector<frame> stk;
        stk.reserve(size);
        stk.push_back({root, 0, false, false, {g, root}});
        while (!stk.empty()) {
            frame &f = stk.back();
            int v = f.v, hp = heavy_path[v];
            if (hp == -1) {
                for (int i = left[v]; i < right[v]; ++i) query(query_order[i]);
                rem(v);
                stk.pop_back();
                continue;
            }
            // 直前に light 子から戻っていれば、その都度 clear する
            if (f.pending_clear) {
                clear();
                f.pending_clear = false;
            }
            // light 子を順に処理（戻ってきたら上の pending_clear で clear）
            bool descended = false;
            while (f.idx < (int)f.adj.get().size()) {
                int u = f.adj.get()[f.idx++].to();
                if (u == par[v] || u == hp) continue;
                f.pending_clear = true;
                stk.push_back({u, 0, false, false, {g, u}});
                descended = true;
                break;
            }
            if (descended) continue;  // light 子の dsu へ降りる
            if (!f.heavy_done) {
                f.heavy_done = true;
                stk.push_back({hp, 0, false, false, {g, hp}});
                continue;
            }
            // heavy 子の処理完了後: 残り区間を query して rem
            for (int i = left[v]; i < left[hp]; ++i) query(query_order[i]);
            for (int i = right[hp]; i < right[v]; ++i) query(query_order[i]);
            rem(v);
            stk.pop_back();
        }
    }

  private:
    const G &g;
    int size, root;
    std::vector<int> par, sub, euler, left, right, heavy_path, query_order, query_size;

    // 反復 DFS（再帰だと深い木でスタックオーバーフローしうる）。
    // 帰りがけに部分木サイズを集計し、最大の子を heavy_path に記録する。
    void dfs_sz(int v) {
        // 各フレームは頂点・隣接走査位置と、1 回だけ評価した g[v] を持つ
        struct frame {
            int v, idx;
            internal::adjacency_ref<G> adj;
        };
        std::vector<frame> stk;
        stk.reserve(size);
        std::vector<int> max_sub(size, 0);
        stk.push_back({v, 0, {g, v}});
        while (!stk.empty()) {
            auto &[u, idx, adj] = stk.back();
            if (idx < (int)adj.get().size()) {
                int w = adj.get()[idx++].to();
                if (w == par[u]) continue;
                par[w] = u;
                stk.push_back({w, 0, {g, w}});
            } else {
                int p = par[u];
                stk.pop_back();
                if (p != -1) {
                    sub[p] += sub[u];
                    if (max_sub[p] < sub[u]) {
                        max_sub[p] = sub[u];
                        heavy_path[p] = u;
                    }
                }
            }
        }
    }

    // 反復 DFS（行きがけ順を保つ）。各頂点で heavy 子を先に、続いて light 子を
    // 左から処理する。pos / len の更新は行きがけ時に行う。
    void dfs_hld(int v, int &pos, int &len) {
        struct frame {
            int v, idx;
            bool entered;
            internal::adjacency_ref<G> adj;  // 1 回だけ評価した g[v]
        };
        std::vector<frame> stk;
        stk.reserve(size);
        stk.push_back({v, 0, false, {g, v}});
        while (!stk.empty()) {
            frame &f = stk.back();
            int u = f.v;
            if (!f.entered) {
                f.entered = true;
                euler[pos++] = u;
                left[u] = len;
                right[u] = len + sub[u];
                len += query_size[u];
                if (heavy_path[u] == -1) {
                    right[u] = len;
                    stk.pop_back();
                    continue;
                }
                // heavy 子を最初に処理する
                stk.push_back({heavy_path[u], 0, false, {g, heavy_path[u]}});
                continue;
            }
            // heavy 子の処理が終わった後、light 子を左から順に処理する
            int hp = heavy_path[u];
            bool descended = false;
            while (f.idx < (int)f.adj.get().size()) {
                int w = f.adj.get()[f.idx++].to();
                if (w == par[u] || w == hp) continue;
                stk.push_back({w, 0, false, {g, w}});
                descended = true;
                break;
            }
            if (!descended) stk.pop_back();
        }
    }
};
