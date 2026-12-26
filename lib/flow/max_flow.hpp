#pragma once
#include <algorithm>
#include <cassert>
#include <cstddef>
#include <limits>
#include <utility>
#include <vector>

/// @file
/// @brief 最大流 (MaxFlow)
/// @details Dinic 法・EIBFS・push-relabel 法を順に試して有向グラフの最大流を求める。辺追加時に返る ID から
///          容量・現在流量を取得または変更でき、最大流計算後の残余グラフから最小カットも復元できる。
/// @see EIBFS: https://doi.org/10.1007/978-3-662-48350-3_52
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
        return res + preflow(s, t, flow_limit - res);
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

    // グラフ全体を passes 回走査する分の仕事量。
    long long work_of_passes(int passes) const { return passes * ((long long)n + (long long)g.size()); }

    // Dinic 法で流し、流量を flow に足す。流し切ったら true を返す。
    // 仕事量が上限を超えたら途中で諦めて false を返す（それまでの流れは残す）。
    // 簡単な入力ではこれが最も速いが、フェーズ数や 1 フェーズの増加路が増えると他の手法に大きく負けるため。
    bool dinic(int s, int t, Cap flow_limit, Cap &flow) {
        std::vector<int> level(n), iter(n), que(n), path;
        long long work = 0;
        const long long work_limit = work_of_passes(8);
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
        // t から s へレベルを下りながら経路を伸ばす。s に着いたら流し、飽和した辺のうち t に最も近いものまで戻る。
        auto augment = [&](Cap up) {
            Cap res = 0;
            int v = t;
            path.clear();
            while (work <= work_limit) {
                if (v == s) {
                    Cap d = up - res;
                    for (int i : path) d = std::min(d, g[g[i].rev].cap);
                    std::size_t keep = path.size();
                    for (std::size_t k = path.size(); k-- > 0;) {
                        auto &e = g[path[k]];
                        auto &re = g[e.rev];
                        e.cap += d;
                        re.cap -= d;
                        if (re.cap == 0) keep = k;
                    }
                    work += 2 * path.size();
                    res += d;
                    if (res == up) break;
                    v = g[g[path[keep]].rev].to;
                    path.resize(keep);
                }
                const int first = iter[v], last = start[v + 1];
                int i = first;
                for (; i < last; ++i) {
                    const auto &e = g[i];
                    if (level[e.to] >= 0 && level[e.to] < level[v] && g[e.rev].cap != 0) break;
                }
                iter[v] = i;
                work += i - first + 1;
                if (i < last) {
                    path.emplace_back(i);
                    v = g[i].to;
                } else {
                    level[v] = n;
                    if (path.empty()) break;
                    v = g[g[path.back()].rev].to;
                    path.pop_back();
                }
            }
            return res;
        };

        while (flow < flow_limit && bfs()) {
            std::copy(start.begin(), start.end() - 1, iter.begin());
            flow += augment(flow_limit - flow);
            if (work > work_limit) return flow == flow_limit;
        }
        return true;
    }

    // 現在の残余グラフに EIBFS と push-relabel 法で追加で流し、その流量を返す。
    Cap preflow(int s, int t, Cap flow_limit) {
        std::vector<Cap> excess(n);
        excess[s] = flow_limit;
        if (!eibfs(s, t, excess)) {
            // 残った余剰から push-relabel 法で続ける。s の余剰は出られる量まで減らす。
            Cap rest = std::exchange(excess[s], Cap(0));
            for (int i = start[s]; i < start[s + 1]; ++i) excess[s] += std::min<Cap>(g[i].cap, rest - excess[s]);
            discharge_all(t, excess);
        }
        Cap flow = excess[t];
        excess[s] = excess[t] = 0;
        // t に届かなかった余剰を s に戻し、プリフローをフローにする。
        if (std::any_of(excess.begin(), excess.end(), [](const Cap &x) { return x != 0; })) discharge_all(s, excess);
        return flow;
    }

    // EIBFS (Excesses Incremental Breadth-First Search) で excess の余剰を t へ流す。
    // 余剰を根とする森 S と t を根とする木 T を 1 段ずつ伸ばし、間の辺が見つかるたびに流して、切れた頂点をつなぎ直す。
    // S 側から出す量は根からの経路の残余容量で抑えるので、余剰が負の頂点はできず、常にプリフローになっている。
    // 余剰をこれ以上 t へ流せなくなったら true を返す。仕事量が上限を超えたら途中で諦めて false を返す。
    // 画像分割のような浅いグラフには強いが、s から t までが長いグラフでは push-relabel 法に大きく負けるため。
    bool eibfs(int s, int t, std::vector<Cap> &excess) {
        enum Side { free_side, source_side, sink_side };
        constexpr int none = -1, orphan = -2;
        struct Node {
            int side = free_side, dist = 0;
            int parent = none;  // 親への辺（g での位置）
            int iter = 0;       // これより前の辺は親の候補にならない
            int child = none, next = none, prev = none;
        };
        std::vector<Node> node(n);
        // depth は S・T の深さ。current・upper は深さがちょうど depth・depth + 1 になった頂点（古いものも残る）。
        int depth[3] = {}, growing = source_side;
        std::vector<int> current[3], upper[3];
        long long adoptions[3] = {};
        std::vector<int> orphans, pending, active;
        long long work = 0;
        const long long work_limit = work_of_passes(16);
        // 親をたどる 1 歩は飛び飛びのメモリを読むので、辺の走査より重く数える。
        constexpr int step_cost = 8;

        // v を side に置いたとき、v の辺 i の先を親にできる向きに容量が残っているか。
        auto residual = [&](int side, int i) { return (side == sink_side ? g[i].cap : g[g[i].rev].cap) != 0; };
        auto place = [&](int v, int side, int dist) {
            node[v].side = side;
            node[v].dist = dist;
            if (dist == depth[side]) current[side].emplace_back(v);
            else if (dist == depth[side] + 1) upper[side].emplace_back(v);
        };
        auto link = [&](int v, int i) {
            auto &p = node[g[i].to];
            node[v].parent = i;
            node[v].prev = none;
            node[v].next = p.child;
            if (p.child != none) node[p.child].prev = v;
            p.child = v;
        };
        auto cut = [&](int v) {
            const auto &x = node[v];
            if (x.parent >= 0) {
                if (x.prev != none) node[x.prev].next = x.next;
                else node[g[x.parent].to].child = x.next;
                if (x.next != none) node[x.next].prev = x.prev;
            }
            node[v].parent = orphan;
            orphans.emplace_back(v);
        };
        // 親を失った頂点を、同じ側の最も浅い頂点につなぎ直す。つなげなければ側から外し、余剰があれば S の根にする。
        auto adopt = [&]() {
            for (std::size_t k = 0; k < orphans.size() && work <= work_limit; ++k) {
                const int v = orphans[k];
                auto &x = node[v];
                const int side = x.side, first = x.iter, last = start[v + 1];
                ++adoptions[side];
                int i = first;
                for (; i < last; ++i) {
                    const auto &y = node[g[i].to];
                    if (y.side == side && y.dist == x.dist - 1 && residual(side, i)) break;
                }
                work += i - first + 1;
                x.iter = i;
                if (i < last) {
                    link(v, i);
                    continue;
                }
                int dist = depth[side] + (side == growing), parent = none;
                for (int j = start[v]; j < last; ++j) {
                    const auto &y = node[g[j].to];
                    if (y.side == side && y.dist < dist && g[j].to != v && residual(side, j)) dist = y.dist, parent = j;
                }
                work += last - start[v];
                for (int c = x.child; c != none; c = node[c].next) {
                    node[c].parent = orphan;
                    orphans.emplace_back(c);
                }
                x.child = none;
                if (parent != none) {
                    x.iter = parent;
                    place(v, side, dist + 1);
                    link(v, parent);
                } else {
                    x.parent = none;
                    x.iter = start[v];
                    if (excess[v] != 0) place(v, source_side, depth[source_side] + (growing == source_side));
                    else x.side = free_side;
                }
            }
            orphans.clear();
        };
        // T の頂点 v の余剰を、親をたどって流せるだけ流す。
        auto drain = [&](int v) {
            while (v != t && excess[v] != 0) {
                auto &e = g[node[v].parent];
                Cap d = std::min(excess[v], e.cap);
                e.cap -= d;
                g[e.rev].cap += d;
                excess[v] -= d;
                excess[e.to] += d;
                if (e.cap == 0) cut(v);
                if (excess[v] != 0) pending.emplace_back(v);
                work += step_cost;
                v = e.to;
            }
        };
        // S の頂点 v から T への辺 i に流す。
        auto augment = [&](int v, int i) {
            const int w = g[i].to;
            Cap d = g[i].cap;
            int root = v;
            while (node[root].parent >= 0) {
                const auto &e = g[node[root].parent];
                d = std::min(d, g[e.rev].cap);
                root = e.to;
                work += step_cost;
            }
            d = std::min(d, excess[root]);
            // 計算量を抑えるため、T に新しい余剰を作るのは s から流すときだけにする。
            if (root != s) {
                for (int x = w; x != t; x = g[node[x].parent].to)
                    d = std::min(d, g[node[x].parent].cap), work += step_cost;
            }
            excess[root] -= d;
            for (int x = v; x != root;) {
                auto &e = g[node[x].parent];
                auto &re = g[e.rev];
                re.cap -= d;
                e.cap += d;
                if (re.cap == 0) cut(x);
                x = e.to;
            }
            if (excess[root] == 0) cut(root);
            g[i].cap -= d;
            g[g[i].rev].cap += d;
            excess[w] += d;
            drain(w);
            adopt();
            while (!pending.empty() && work <= work_limit) {
                int x = pending.back();
                pending.pop_back();
                if (node[x].side != sink_side || excess[x] == 0) continue;
                drain(x);
                adopt();
            }
        };

        for (int v = 0; v < n; ++v) node[v].iter = start[v];
        if (excess[s] == 0) return true;
        place(s, source_side, 0);
        place(t, sink_side, 0);
        while (true) {
            // つなぎ直しの少ない側を伸ばす。
            growing = adoptions[source_side] <= adoptions[sink_side] ? source_side : sink_side;
            const int side = growing;
            active.clear();
            active.swap(current[side]);
            for (int v : active) {
                for (int i = start[v]; i < start[v + 1]; ++i) {
                    if (work > work_limit) return false;
                    // 流した結果、v が動いていることがある。
                    if (node[v].side != side || node[v].dist != depth[side]) break;
                    ++work;
                    const int w = g[i].to, j = g[i].rev;
                    if (node[w].side == side || !residual(side, j)) continue;
                    if (node[w].side == free_side) {
                        node[w].iter = start[w];
                        place(w, side, depth[side] + 1);
                        link(w, j);
                    } else {
                        if (side == source_side) augment(v, i);
                        else augment(w, j);
                        --i;  // まだ流せるかもしれないので、同じ辺を見直す
                    }
                }
            }
            ++depth[side];
            current[side].clear();
            for (int v : upper[side]) {
                if (node[v].side == side && node[v].dist == depth[side]) current[side].emplace_back(v);
            }
            upper[side].clear();
            if (current[side].empty()) return true;
        }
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
