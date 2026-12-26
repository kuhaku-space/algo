#pragma once
#include <algorithm>
#include <cassert>
#include <cstddef>
#include <limits>
#include <utility>
#include <vector>

/// @file
/// @brief 最大流 (MaxFlow)
/// @details Dinic 法と push-relabel 法を組み合わせて有向グラフの最大流を求める。辺追加時に返る ID から
///          容量・現在流量を取得または変更でき、最大流計算後の残余グラフから最小カットも復元できる。
/// @note 容量は非負、`change_edge` では `0 <= flow <= cap` が必要。
/// @note `flow` は残余グラフを更新する。複数回呼ぶと、その時点から追加で流せた量を返す。
/// @note 最大流計算後の `min_cut(s)` が返す true 側が始点側の最小カットになる。
/// @note 辺を追加した後の最初の `flow` は、残余グラフの再構築に $O(V+E)$ かかる。
/// @note 自己ループと多重辺を追加できる。無向容量辺が必要なら両方向の辺を別々に追加する。
/// @code
/// #include <iostream>
/// #include "flow/max_flow.hpp"
///
/// int main() {
///     MaxFlow<long long> graph(4);
///     graph.add_edge(0, 1, 3);
///     graph.add_edge(0, 2, 2);
///     graph.add_edge(1, 3, 2);
///     graph.add_edge(2, 3, 4);
///
///     std::cout << graph.flow(0, 3) << '\n';
///     for (bool side : graph.min_cut(0)) std::cout << side;
///     std::cout << '\n';
/// }
/// @endcode

/// @brief 最大流
template <class Cap>
struct MaxFlow {
    /// @brief 0頂点のグラフを構築する
    /// @complexity $O(1)$
    MaxFlow() : MaxFlow(0) {}

    /// @brief n頂点0辺のグラフを構築する
    /// @complexity $O(n)$
    explicit MaxFlow(int _n) : n(_n), start(_n + 1) {}

    /// @brief 頂点数を返す
    /// @complexity $O(1)$
    int size() const { return n; }

    /// @brief 容量capの有向辺を追加して辺IDを返す
    /// @complexity 償却 $O(1)$
    int add_edge(int from, int to, Cap cap) {
        assert(0 <= from && from < n);
        assert(0 <= to && to < n);
        assert(0 <= cap);
        int m = int(edge_list.size());
        edge_list.push_back(Edge{from, to, cap, Cap(0)});
        return m;
    }

    /// @brief 追加した辺の現在状態
    /// @complexity 各フィールドへのアクセスは $O(1)$
    struct Edge {
        /// @brief 辺の始点と終点
        /// @complexity $O(1)$ で参照可能
        int from, to;
        /// @brief 辺の容量と現在の流量
        /// @complexity $O(1)$ で参照可能
        Cap cap, flow;
    };

    /// @brief 指定した辺の現在状態を返す
    /// @complexity $O(1)$
    Edge get_edge(int i) const {
        assert(0 <= i && i < int(edge_list.size()));
        Edge res = edge_list[i];
        if (i < int(pos.size())) {
            const auto &e = g[pos[i]];
            res.flow = g[e.rev].cap;
            res.cap = e.cap + res.flow;
        }
        return res;
    }
    /// @brief 全辺の現在状態を追加順で返す
    /// @complexity 辺数を $E$ として $O(E)$
    std::vector<Edge> edges() const {
        int m = int(edge_list.size());
        std::vector<Edge> result;
        result.reserve(m);
        for (int i = 0; i < m; ++i) result.emplace_back(get_edge(i));
        return result;
    }
    /// @brief 辺の容量と現在流量を変更する
    /// @complexity $O(1)$
    void change_edge(int i, Cap new_cap, Cap new_flow) {
        assert(0 <= i && i < int(edge_list.size()));
        assert(0 <= new_flow && new_flow <= new_cap);
        if (i < int(pos.size())) {
            auto &e = g[pos[i]];
            e.cap = new_cap - new_flow;
            g[e.rev].cap = new_flow;
        } else {
            edge_list[i].cap = new_cap;
            edge_list[i].flow = new_flow;
        }
    }

    /// @brief sからtへ流せるだけ流して追加流量を返す
    /// @complexity 頂点数を $V$、辺数を $E$ として、多重辺がなければ $O(V^2\sqrt E)$
    Cap flow(int s, int t) { return flow(s, t, std::numeric_limits<Cap>::max()); }

    /// @brief sからtへflow_limitまで流して追加流量を返す
    /// @complexity 多重辺がなければ $O(V^2\sqrt E)$
    Cap flow(int s, int t, Cap flow_limit) {
        assert(0 <= s && s < n);
        assert(0 <= t && t < n);
        assert(s != t);

        if (pos.size() != edge_list.size()) build();
        Cap res = 0;
        if (dinic(s, t, flow_limit, res)) return res;
        return res + push_relabel(s, t, flow_limit - res);
    }

    /// @brief 残余グラフでsから到達可能な頂点集合を返す
    /// @complexity $O(V+E)$
    std::vector<bool> min_cut(int s) const {
        if (pos.size() != edge_list.size()) {
            auto graph = *this;
            graph.build();
            return graph.min_cut(s);
        }
        std::vector<bool> visited(n);
        std::vector<int> que;
        visited[s] = true;
        que.emplace_back(s);
        while (!que.empty()) {
            int v = que.back();
            que.pop_back();
            for (int i = start[v]; i < start[v + 1]; ++i) {
                const auto &e = g[i];
                if (e.cap != 0 && !visited[e.to]) {
                    visited[e.to] = true;
                    que.emplace_back(e.to);
                }
            }
        }
        return visited;
    }

  private:
    struct InternalEdge {
        int to, rev;
        Cap cap;
    };

    int n;
    // g に入っている辺（先頭 pos.size() 本）の容量と流量は g が正で、edge_list の値は古い。
    std::vector<Edge> edge_list;
    std::vector<int> pos;         // 辺 ID → g での位置
    std::vector<int> start;       // 頂点 v の辺は g の [start[v], start[v + 1])
    std::vector<InternalEdge> g;  // 残余グラフ（CSR）

    void build() {
        int m = int(edge_list.size());
        for (int i = 0; i < int(pos.size()); ++i) edge_list[i] = get_edge(i);
        start.assign(n + 1, 0);
        for (const auto &e : edge_list) ++start[e.from], ++start[e.to];
        for (int v = 0; v < n; ++v) start[v + 1] += start[v];
        pos.resize(m);
        g.resize(2 * std::size_t(m));
        for (int i = m - 1; i >= 0; --i) {
            const auto &e = edge_list[i];
            int a = --start[e.from], b = --start[e.to];
            g[a] = {e.to, b, e.cap - e.flow};
            g[b] = {e.from, a, e.flow};
            pos[i] = a;
        }
    }

    // Dinic 法で流し、流量を flow に足す。流し切ったら true を返す。
    // 走査量がグラフ全体の走査の定数回分を超えたら、フェーズの切れ目で諦めて false を返す。
    // 多くの入力は数フェーズで終わり push-relabel より速いが、フェーズ数が増えるグラフでは大きく負けるため。
    bool dinic(int s, int t, Cap flow_limit, Cap &flow) {
        std::vector<int> level(n), iter(n), que(n);
        long long work = 0;
        const long long work_limit = 64 * ((long long)n + (long long)g.size());
        auto bfs = [&]() {
            std::fill(level.begin(), level.end(), -1);
            level[s] = 0;
            int head = 0, tail = 0;
            que[tail++] = s;
            while (head < tail) {
                int v = que[head++];
                work += start[v + 1] - start[v] + 1;
                for (int i = start[v]; i < start[v + 1]; ++i) {
                    const auto &e = g[i];
                    if (e.cap == 0 || level[e.to] >= 0) continue;
                    level[e.to] = level[v] + 1;
                    if (e.to == t) return true;
                    que[tail++] = e.to;
                }
            }
            return false;
        };
        auto dfs = [&](auto self, int v, Cap up) -> Cap {
            if (v == s) return up;
            Cap res = 0;
            int level_v = level[v], first = iter[v];
            for (int &i = iter[v]; i < start[v + 1]; ++i) {
                auto &e = g[i];
                if (level[e.to] < 0 || level_v <= level[e.to]) continue;
                auto &re = g[e.rev];
                if (re.cap == 0) continue;
                Cap d = self(self, e.to, std::min<Cap>(up - res, re.cap));
                if (d <= 0) continue;
                e.cap += d;
                re.cap -= d;
                res += d;
                if (res == up) {
                    work += i - first + 1;
                    return res;
                }
            }
            work += start[v + 1] - first + 1;
            level[v] = n;
            return res;
        };

        while (flow < flow_limit) {
            if (work > work_limit) return false;
            if (!bfs()) break;
            std::copy(start.begin(), start.end() - 1, iter.begin());
            Cap f = dfs(dfs, t, flow_limit - flow);
            if (f <= 0) break;
            flow += f;
        }
        return true;
    }

    // 現在の残余グラフに push-relabel 法で追加で流し、その流量を返す。
    Cap push_relabel(int s, int t, Cap flow_limit) {
        std::vector<Cap> excess(n);
        for (int i = start[s]; i < start[s + 1]; ++i) excess[s] += std::min<Cap>(g[i].cap, flow_limit - excess[s]);
        discharge_all(t, excess);
        Cap flow = excess[t];
        excess[t] = 0;
        // t に届かなかった余剰を s に戻し、プリフローをフローにする。
        discharge_all(s, excess);
        return flow;
    }

    // sink に到達できる余剰をすべて sink へ流す。最高ラベル優先で、gap と global relabeling を使う。
    void discharge_all(int sink, std::vector<Cap> &excess) {
        std::vector<int> height(n), iter(n), que(n);
        // 高さごとの頂点の双方向リスト。高さ d の番兵は n + d で、n 以上の値が終端を表す。
        std::vector<int> next(2 * std::size_t(n)), prev(2 * std::size_t(n));
        // 高さごとの、余剰を持つ頂点のスタック。
        std::vector<int> active_head(n), active_next(n);
        int highest_active = 0, highest = 0;
        long long work = 0;
        const long long work_limit = 4LL * n + 2 * (long long)g.size();

        auto insert = [&](int v) {
            int head = n + height[v];
            next[v] = next[head];
            prev[v] = head;
            if (next[v] < n) prev[next[v]] = v;
            next[head] = v;
            highest = std::max(highest, height[v]);
        };
        auto erase = [&](int v) {
            next[prev[v]] = next[v];
            if (next[v] < n) prev[next[v]] = prev[v];
        };
        auto activate = [&](int v) {
            active_next[v] = active_head[height[v]];
            active_head[height[v]] = v;
            highest_active = std::max(highest_active, height[v]);
        };
        // 高さを残余グラフでの sink までの距離にする。到達できない頂点は高さ n とし、以後扱わない。
        auto global_relabel = [&]() {
            std::fill(height.begin(), height.end(), n);
            std::fill(active_head.begin(), active_head.end(), -1);
            std::fill(next.begin() + n, next.end(), n);
            highest_active = highest = 0;
            work = 0;
            height[sink] = 0;
            int head = 0, tail = 0;
            que[tail++] = sink;
            while (head < tail) {
                int v = que[head++];
                iter[v] = start[v];
                if (v != sink) {
                    insert(v);
                    if (excess[v] > 0) activate(v);
                }
                for (int i = start[v]; i < start[v + 1]; ++i) {
                    const auto &e = g[i];
                    if (height[e.to] != n || g[e.rev].cap == 0) continue;
                    height[e.to] = height[v] + 1;
                    que[tail++] = e.to;
                }
            }
        };
        auto push = [&](int v) {
            int first = iter[v];
            for (int &i = iter[v]; i < start[v + 1]; ++i) {
                auto &e = g[i];
                if (e.cap == 0 || height[e.to] != height[v] - 1) continue;
                Cap d = std::min(excess[v], e.cap);
                e.cap -= d;
                g[e.rev].cap += d;
                if (excess[e.to] == 0 && e.to != sink) activate(e.to);
                excess[e.to] += d;
                excess[v] -= d;
                if (excess[v] == 0) break;
            }
            work += iter[v] - first + 1;
        };
        auto relabel = [&](int v) {
            int old = height[v];
            erase(v);
            height[v] = n;
            if (next[n + old] == n) {
                // 高さ old の頂点がなくなったので、それより高い頂点は sink に到達できない。
                for (int d = old + 1; d <= highest; ++d) {
                    for (int u = next[n + d]; u < n; u = next[u]) height[u] = n;
                    next[n + d] = n;
                    active_head[d] = -1;
                }
                highest = old - 1;
                return;
            }
            for (int i = start[v]; i < start[v + 1]; ++i) {
                if (g[i].cap != 0 && height[g[i].to] + 1 < height[v]) {
                    height[v] = height[g[i].to] + 1;
                    iter[v] = i;
                }
            }
            work += start[v + 1] - start[v] + 12;
            if (height[v] < n) insert(v);
        };

        global_relabel();
        while (true) {
            while (highest_active > 0 && active_head[highest_active] == -1) --highest_active;
            if (highest_active == 0) break;
            int v = active_head[highest_active];
            active_head[highest_active] = active_next[v];
            while (true) {
                push(v);
                if (excess[v] == 0) break;
                relabel(v);
                if (height[v] == n) break;
            }
            if (work > work_limit) global_relabel();
        }
    }
};
