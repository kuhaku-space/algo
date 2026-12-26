#pragma once
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstddef>
#include <functional>
#include <limits>
#include <numeric>
#include <optional>
#include <queue>
#include <type_traits>
#include <utility>
#include <vector>
#include "internal/internal_csr.hpp"

/// @brief 最小費用流
/// @details 有向辺からなるグラフに対し、最小費用流と流量・最小費用の折れ線を主双対法で計算する。
/// 最短路を求めるたびに、同じ費用の経路へまとめて流す。
/// 負コストの辺も扱える（負閉路は不可）。`flow`・`slope` は何回でも呼べ、2回目以降は
/// その時点の流れを保ったまま追加で流した量と追加の費用を返す。
/// @note 残余グラフに負コストの辺があるとき（負コスト辺がある、または既に流している）は、
/// 呼び出しごとに初期ポテンシャルを Bellman-Ford 法で求めるため $O(nm)$ が加わる。
/// @tparam Cap 容量の型
/// @tparam Cost コストの型
template <class Cap, class Cost>
struct MinCostFlow {
    /// @brief 0頂点のグラフを構築する
    /// @complexity $O(1)$
    MinCostFlow() : n(0) {}

    /// @brief n頂点0辺のグラフを構築する
    /// @param n 頂点数
    /// @complexity $O(1)$
    explicit MinCostFlow(int _n) : n(_n) {}

    /// @brief 頂点数を返す
    /// @return 頂点数
    /// @complexity $O(1)$
    int size() const { return n; }

    /// @brief 容量と単位流量あたりのコストを持つ有向辺を追加する
    /// @param from 始点。$0\le from<n$
    /// @param to 終点。$0\le to<n$
    /// @param cap 非負の容量
    /// @param cost 単位コスト。負でもよいが、負閉路を作ってはならない
    /// @return 追加した辺のID
    /// @complexity 償却 $O(1)$
    int add_edge(int from, int to, Cap cap, Cost cost) {
        assert(0 <= from && from < n);
        assert(0 <= to && to < n);
        assert(0 <= cap);
        int m = int(_edges.size());
        _edges.emplace_back(from, to, cap, 0, cost);
        return m;
    }

    /// @brief 追加した辺の現在状態
    /// @details `from`、`to`、容量 `cap`、現在の流量 `flow`、
    /// 単位流量あたりのコスト `cost` を保持する。
    /// @complexity 構築・各フィールドへのアクセスは $O(1)$
    struct Edge {
        /// @brief 辺の始点と終点
        /// @complexity $O(1)$ で参照可能
        int from, to;
        /// @brief 辺の容量と現在の流量
        /// @complexity $O(1)$ で参照可能
        Cap cap, flow;
        /// @brief 単位流量あたりのコスト
        /// @complexity $O(1)$ で参照可能
        Cost cost;

        /// @brief 辺の状態を構築する
        /// @param _from 始点
        /// @param _to 終点
        /// @param _cap 容量
        /// @param _flow 現在の流量
        /// @param _cost 単位流量あたりのコスト
        /// @complexity $O(1)$
        constexpr Edge(int _from, int _to, Cap _cap, Cap _flow, Cost _cost)
            : from(_from), to(_to), cap(_cap), flow(_flow), cost(_cost) {}
    };

    /// @brief 指定した辺の現在状態を返す
    /// @param i `add_edge` が返した辺ID
    /// @return i番目に追加した辺の現在状態
    /// @complexity $O(1)$
    Edge get_edge(int i) const {
        int m = int(_edges.size());
        assert(0 <= i && i < m);
        return _edges[i];
    }

    /// @brief 全辺の現在状態を追加順で返す
    /// @return 辺状態の列
    /// @complexity 追加した辺数を $m$ として $O(m)$
    std::vector<Edge> edges() const { return _edges; }

    /// @brief sからtへ流せるだけ流し、流量と最小費用を返す
    /// @param s 始点
    /// @param t 終点。sとは異なる頂点
    /// @return 追加で流した量と追加の最小費用の組
    /// @complexity 流量を $F$、頂点数を $n$、辺数を $m$ として
    /// $O(F(n+m)\log(n+m))$。残余グラフに負コストの辺があれば $O(nm)$ が加わる
    std::pair<Cap, Cost> flow(int s, int t) { return flow(s, t, std::numeric_limits<Cap>::max()); }

    /// @brief sからtへ上限まで流し、流量と最小費用を返す
    /// @param s 始点
    /// @param t 終点。sとは異なる頂点
    /// @param flow_limit 流量の上限
    /// @return 追加で流した量と追加の最小費用の組
    /// @complexity 実際の流量を $F$、頂点数を $n$、辺数を $m$ として
    /// $O(F(n+m)\log(n+m))$。残余グラフに負コストの辺があれば $O(nm)$ が加わる
    std::pair<Cap, Cost> flow(int s, int t, Cap flow_limit) { return solve(s, t, flow_limit, true).back(); }

    /// @brief 流量と最小費用の関係を表す折れ線を返す
    /// @details 最初の要素は $(0,0)$。連続する3点が同一直線上にならないよう圧縮される。
    /// 最後の要素は最大流量とその最小費用である。流量・費用はこの呼び出しで追加した分を表す。
    /// @param s 始点
    /// @param t 終点。sとは異なる頂点
    /// @return 折れ線の頂点を流量・最小費用の組で並べた列
    /// @complexity 最大流量を $F$、頂点数を $n$、辺数を $m$ として
    /// $O(F(n+m)\log(n+m))$。残余グラフに負コストの辺があれば $O(nm)$ が加わる
    std::vector<std::pair<Cap, Cost>> slope(int s, int t) { return slope(s, t, std::numeric_limits<Cap>::max()); }

    /// @brief 流量上限までの流量と最小費用の関係を表す折れ線を返す
    /// @details 最初の要素は $(0,0)$。連続する3点が同一直線上にならないよう圧縮される。
    /// 最後の要素は最大流量とflow_limitの小さい方に対する最小費用である。
    /// 流量・費用はこの呼び出しで追加した分を表す。
    /// @param s 始点
    /// @param t 終点。sとは異なる頂点
    /// @param flow_limit 流量の上限
    /// @return 折れ線の頂点を流量・最小費用の組で並べた列
    /// @complexity 実際の流量を $F$、頂点数を $n$、辺数を $m$ として
    /// $O(F(n+m)\log(n+m))$。残余グラフに負コストの辺があれば $O(nm)$ が加わる
    std::vector<std::pair<Cap, Cost>> slope(int s, int t, Cap flow_limit) { return solve(s, t, flow_limit, false); }

  private:
    int n;
    std::vector<Edge> _edges;

    struct InternalEdge {
        int to, rev;
        Cap cap;
        Cost cost;

        constexpr InternalEdge() : to(), rev(), cap(), cost() {}
        constexpr InternalEdge(int _to, int _rev, Cap _cap, Cost _cost) : to(_to), rev(_rev), cap(_cap), cost(_cost) {}
    };

    // total_only なら、折れ線の途中の点を省いてよい（最初と最後の点だけが正しい）。
    std::vector<std::pair<Cap, Cost>> solve(int s, int t, Cap flow_limit, bool total_only) {
        assert(0 <= s && s < n);
        assert(0 <= t && t < n);
        assert(s != t);

        int m = int(_edges.size());
        std::vector<int> edge_idx(m);

        auto g = [&]() {
            std::vector<int> degree(n), redge_idx(m);
            std::vector<std::pair<int, InternalEdge>> elist;
            elist.reserve(2 * m);
            for (int i = 0; i < m; ++i) {
                auto e = _edges[i];
                edge_idx[i] = degree[e.from]++;
                redge_idx[i] = degree[e.to]++;
                elist.emplace_back(e.from, InternalEdge(e.to, -1, e.cap - e.flow, e.cost));
                elist.emplace_back(e.to, InternalEdge(e.from, -1, e.flow, -e.cost));
            }
            auto _g = internal::Csr<InternalEdge>(n, elist);
            for (int i = 0; i < m; ++i) {
                auto e = _edges[i];
                edge_idx[i] += _g.start[e.from];
                redge_idx[i] += _g.start[e.to];
                _g.elist[edge_idx[i]].rev = redge_idx[i];
                _g.elist[redge_idx[i]].rev = edge_idx[i];
            }
            return _g;
        }();

        auto result = slope(g, s, t, flow_limit, total_only);

        for (int i = 0; i < m; i++) {
            auto e = g.elist[edge_idx[i]];
            _edges[i].flow = _edges[i].cap - e.cap;
        }

        return result;
    }

    // 残余グラフに負コストの辺があれば、s からの最短距離で双対変数を初期化する。
    // 双対変数は dual[t] = 0 となるよう正規化する。t に到達できなければ false を返す。
    bool init_dual(const internal::Csr<InternalEdge> &g, int s, int t, std::vector<std::pair<Cost, Cost>> &dual_dist) {
        if (std::none_of(g.elist.begin(), g.elist.end(), [](const InternalEdge &e) { return e.cap && e.cost < 0; }))
            return true;
        constexpr Cost inf = std::numeric_limits<Cost>::max();
        std::vector<Cost> dist(n, inf);
        std::vector<int> depth(n);
        std::vector<bool> in_queue(n);
        std::queue<int> que;
        dist[s] = 0;
        que.push(s);
        in_queue[s] = true;
        while (!que.empty()) {
            int v = que.front();
            que.pop();
            in_queue[v] = false;
            for (int i = g.start[v]; i < g.start[v + 1]; ++i) {
                const auto &e = g.elist[i];
                if (!e.cap || dist[v] + e.cost >= dist[e.to]) continue;
                dist[e.to] = dist[v] + e.cost;
                depth[e.to] = depth[v] + 1;
                assert(depth[e.to] < n && "negative cycle");
                if (!in_queue[e.to]) {
                    in_queue[e.to] = true;
                    que.push(e.to);
                }
            }
        }
        if (dist[t] == inf) return false;
        for (int v = 0; v < n; ++v) dual_dist[v].first = dist[v] == inf ? Cost(0) : dist[v] - dist[t];
        return true;
    }

    std::vector<std::pair<Cap, Cost>> slope(internal::Csr<InternalEdge> &g, int s, int t, Cap flow_limit,
                                            bool total_only) {
        std::vector<std::pair<Cost, Cost>> dual_dist(n);
        std::vector<int> prev_e(n);
        std::vector<bool> vis(n);
        struct Q {
            Cost key;
            int to;
            constexpr Q(Cost _key, int _to) : key(_key), to(_to) {}
            constexpr bool operator<(Q r) const { return key > r.key; }
        };
        std::vector<int> que_min;
        std::vector<Q> que;
        if (!init_dual(g, s, t, dual_dist)) return {{Cap(0), Cost(0)}};
        // 最短路法の仕事量。走査した辺と頂点の数で、ヒープの操作は辺 8 本分とみなす。
        long long work = 0;
        auto dual_ref = [&]() {
            work += n;
            for (int i = 0; i < n; ++i) dual_dist[i].second = std::numeric_limits<Cost>::max();
            std::fill(vis.begin(), vis.end(), false);
            que_min.clear();
            que.clear();

            size_t heap_r = 0;

            dual_dist[s].second = 0;
            que_min.emplace_back(s);
            while (!que_min.empty() || !que.empty()) {
                int v;
                if (!que_min.empty()) {
                    v = que_min.back();
                    que_min.pop_back();
                } else {
                    while (heap_r < que.size()) {
                        ++heap_r;
                        std::push_heap(que.begin(), que.begin() + heap_r);
                    }
                    v = que.front().to;
                    std::pop_heap(que.begin(), que.end());
                    que.pop_back();
                    --heap_r;
                }
                if (vis[v]) continue;
                vis[v] = true;
                if (v == t) break;
                work += g.start[v + 1] - g.start[v];
                Cost dual_v = dual_dist[v].first, dist_v = dual_dist[v].second;
                for (int i = g.start[v]; i < g.start[v + 1]; ++i) {
                    const auto &e = g.elist[i];
                    if (!e.cap) continue;
                    Cost cost = e.cost - dual_dist[e.to].first + dual_v;
                    if (dual_dist[e.to].second - dist_v > cost) {
                        Cost dist_to = dist_v + cost;
                        dual_dist[e.to].second = dist_to;
                        prev_e[e.to] = e.rev;
                        if (dist_to == dist_v) que_min.emplace_back(e.to);
                        else que.emplace_back(dist_to, e.to), work += 8;
                    }
                }
            }
            if (!vis[t]) return false;

            for (int v = 0; v < n; ++v) {
                if (!vis[v]) continue;
                dual_dist[v].first -= dual_dist[t].second - dual_dist[v].second;
            }
            return true;
        };
        // 双対変数の更新後に、被約費用 0 の辺だけを使い、t から s に向かって up まで流す。
        // 費用 0 の閉路を回らないよう、探索中の頂点には入らない。各頂点は iter の続きから再開する。
        std::vector<int> iter(n);
        std::vector<bool> on_path(n);
        std::vector<int> path;
        auto augment = [&](Cap up) {
            Cap res = 0;
            int v = t;
            path.clear();
            on_path[t] = true;
            auto retreat = [&]() {
                on_path[v] = false;
                v = g.elist[g.elist[path.back()].rev].to;
                path.pop_back();
            };
            while (true) {
                if (v == s) {
                    Cap d = up - res;
                    for (int i : path) d = std::min(d, g.elist[g.elist[i].rev].cap);
                    std::size_t keep = path.size();
                    for (std::size_t k = path.size(); k-- > 0;) {
                        auto &e = g.elist[path[k]];
                        auto &re = g.elist[e.rev];
                        e.cap += d;
                        re.cap -= d;
                        if (!re.cap) keep = k;
                    }
                    res += d;
                    if (res == up) break;
                    while (path.size() > keep) retreat();
                }
                int &i = iter[v];
                for (; i < g.start[v + 1]; ++i) {
                    const auto &e = g.elist[i];
                    if (!on_path[e.to] && dual_dist[e.to].first - dual_dist[v].first == e.cost && g.elist[e.rev].cap)
                        break;
                }
                if (i < g.start[v + 1]) {
                    path.emplace_back(i);
                    v = g.elist[i].to;
                    on_path[v] = true;
                } else {
                    if (path.empty()) break;
                    retreat();
                    ++iter[v];
                }
            }
            while (!path.empty()) retreat();
            on_path[t] = false;
            return res;
        };
        Cap flow = 0;
        Cost cost = 0, prev_cost_per_flow = 0;
        bool first = true;
        std::vector<std::pair<Cap, Cost>> result = {{Cap(0), Cost(0)}};
        // ネットワーク単体法は多くの入力で桁違いに速いが、最悪計算量の保証がなく、細長いグラフでは最短路法より遅い。
        // どちらが速いかは事前に見分けられないので、最短路法と並行して少しずつ進め、流量の伸びが速ければ単体法に絞る。
        // 単体法は中断しても続きから再開でき、仕事量は最短路法の 8 倍までなので、全体は最短路法の定数倍に収まる。
        std::optional<NetworkSimplex> simplex;
        Cap simplex_base = 0;
        Cost simplex_base_cost = 0;
        long long next_trial =
            total_only ? 64 * ((long long)n + (long long)g.elist.size()) : std::numeric_limits<long long>::max();
        auto run_simplex = [&]() {
            if (!simplex) {
                Cap out = 0, in = 0;
                for (int i = g.start[s]; i < g.start[s + 1]; ++i)
                    out += std::min<Cap>(g.elist[i].cap, flow_limit - flow - out);
                for (int i = g.start[t]; i < g.start[t + 1]; ++i)
                    in += std::min<Cap>(g.elist[g.elist[i].rev].cap, flow_limit - flow - in);
                simplex.emplace(g, dual_dist, s, t, std::min(out, in));
                simplex_base = flow, simplex_base_cost = cost;
            }
            if (!simplex->valid) return false;
            // 単体法は流量が最大に達してからも費用を下げるために働くので、伸びが 1.5 倍以上のときだけ速いとみなす。
            const double rate = 1.5 * double(flow) / double(work);
            const long long slice = work / 8;
            long long limit = slice;
            while (!simplex->run(limit)) {
                if (limit >= 8 * work || double(simplex->flow()) < rate * double(limit)) return false;
                limit += slice;
            }
            return true;
        };
        // まとめて流せない間は、経路を探す間隔を広げて空振りを減らす。
        int interval = 1, wait = 0;
        while (flow < flow_limit) {
            if (work >= next_trial) {
                if (run_simplex()) {
                    simplex->apply(g);
                    result.emplace_back(simplex_base + simplex->flow(), simplex_base_cost + simplex->cost());
                    break;
                }
                next_trial = simplex->valid ? work + work / 2 : std::numeric_limits<long long>::max();
            }
            if (!dual_ref()) break;
            Cap c = flow_limit - flow;
            for (int v = t; v != s; v = g.elist[prev_e[v]].to) c = std::min(c, g.elist[g.elist[prev_e[v]].rev].cap);
            for (int v = t; v != s; v = g.elist[prev_e[v]].to) {
                auto &e = g.elist[prev_e[v]];
                e.cap += c;
                g.elist[e.rev].cap -= c;
            }
            // 同じ費用の経路が他にもあれば、最短路を求め直さずにまとめて流す。
            if (c < flow_limit - flow && --wait <= 0) {
                std::copy(g.start.begin(), g.start.end() - 1, iter.begin());
                Cap d = augment(flow_limit - flow - c);
                c += d;
                interval = d != 0 ? 1 : std::min(2 * interval, 32);
                wait = interval;
            }
            Cost d = -dual_dist[s].first;
            flow += c;
            cost += c * d;
            if (!first && prev_cost_per_flow == d) result.pop_back();
            result.emplace_back(flow, cost);
            prev_cost_per_flow = d;
            first = false;
        }
        return result;
    }

    // 残余グラフ g に、s から t へ flow_limit まで最小費用で追加で流すネットワーク単体法。途中で止めて再開できる。
    // t から s へ十分に安い辺を張った最小費用循環流とみなし、強可能な全域木を保つ。
    struct NetworkSimplex {
        // 誤差があると被約費用の符号が定まらず巡回しうるので、コストは整数に限る。
        static constexpr bool supported =
            !std::is_floating_point_v<Cap> && std::is_integral_v<Cost> && sizeof(Cost) <= sizeof(long long);

        bool valid = false;  // false なら、コストの型や大きさが対象外か、これ以上流せない

        // flow_limit は s から出る容量の和と t に入る容量の和を超えないこと（辺の容量としてあふれないようにするため）。
        // 初期木は、最短路法の双対変数 dual_dist[v].first を使って求めた t への最短路木とする。
        NetworkSimplex(const internal::Csr<InternalEdge> &g, const std::vector<std::pair<Cost, Cost>> &dual_dist, int s,
                       int t, Cap flow_limit) {
            if constexpr (supported) valid = build(g, dual_dist, s, t, flow_limit);
        }

        // 最適になったら true を返す。仕事量の累計が work_limit を超えたら false を返し、次の呼び出しで再開する。
        bool run(long long work_limit) {
            // 辺の組を block 組ずつ巡回し、各区間で被約費用が最小の向きを木に入れる。1 周して負の辺がなければ最適。
            while (scanned < total) {
                if (work > work_limit) return false;
                int enter = -1;
                long long best = 0;
                const int count = std::min(block, total - scanned);
                for (int k = 0; k < count; ++k) {
                    const auto &e = arcs[2 * position], &re = arcs[2 * position + 1];
                    const long long reduced = e.cost + potential[re.to] - potential[e.to];
                    if (reduced < best && e.cap != 0) best = reduced, enter = 2 * position;
                    else if (-reduced < best && re.cap != 0) best = -reduced, enter = 2 * position + 1;
                    if (++position == total) position = 0;
                }
                work += count;
                scanned += count;
                if (enter != -1) pivot(enter, best), scanned = 0;
            }
            return true;
        }

        // 作成時からの流量と費用。費用は最適になった後だけ正しい。
        Cap flow() const { return arcs.back().cap; }
        Cost cost() const { return Cost(total_cost() - initial_cost); }

        // 流れを g に書き込む。作成後に g に流した分は捨てる。
        void apply(internal::Csr<InternalEdge> &g) const {
            for (std::size_t i = 0; i < origin.size(); ++i) {
                auto &e = g.elist[origin[i]];
                e.cap = arcs[2 * i].cap;
                g.elist[e.rev].cap = arcs[2 * i + 1].cap;
            }
        }

      private:
        // 辺 2i と 2i + 1 が互いに逆向き。始点は逆辺の終点で分かる。最後の組は t から s への辺。
        struct Arc {
            int to;
            Cap cap;
            long long cost;
        };
        std::vector<Arc> arcs;
        std::vector<int> origin;  // arcs[2i] に対応する g の辺
        // t を根とし、各頂点から根へ向かって容量が残る木（強可能な木）を保つ。
        std::vector<int> parent, up, depth, child, next, prev, stack;
        std::vector<long long> potential;
        int total = 0, block = 0, position = 0, scanned = 0;
        long long work = 0;
        unsigned long long initial_cost = 0;

        bool build(const internal::Csr<InternalEdge> &g, const std::vector<std::pair<Cost, Cost>> &dual_dist, int s,
                   int t, Cap flow_limit) {
            const int n = int(g.start.size()) - 1;
            // ポテンシャルの絶対値は、単純路の費用と t から s への辺の費用の和で抑えられる。
            long long max_cost = 0;
            constexpr long long safe = std::numeric_limits<long long>::max() / 8;
            for (const auto &e : g.elist) {
                if (!e.cap) continue;
                if (e.cost > safe / (n + 1) || e.cost < -safe / (n + 1)) return false;
                max_cost = std::max(max_cost, e.cost < 0 ? -(long long)e.cost : (long long)e.cost);
            }
            // s から到達できない頂点と t に到達できない頂点は、今後の増加路にも現れないので除く。
            std::vector<bool> reachable(n);
            stack = {s};
            reachable[s] = true;
            while (!stack.empty()) {
                int v = stack.back();
                stack.pop_back();
                for (int i = g.start[v]; i < g.start[v + 1]; ++i) {
                    const auto &e = g.elist[i];
                    if (e.cap && !reachable[e.to]) reachable[e.to] = true, stack.emplace_back(e.to);
                }
            }
            if (!reachable[t]) return false;
            // 被約費用は非負なので、t から辺を逆にたどるダイクストラ法で最短路木を作れる。
            constexpr long long inf = std::numeric_limits<long long>::max();
            std::vector<long long> dist(n, inf);
            std::vector<int> tree_edge(n, -1), order;
            std::vector<bool> in_tree(n);
            std::priority_queue<std::pair<long long, int>, std::vector<std::pair<long long, int>>, std::greater<>> que;
            dist[t] = 0;
            que.emplace(0, t);
            while (!que.empty()) {
                int v = que.top().second;
                que.pop();
                if (in_tree[v]) continue;
                in_tree[v] = true;
                order.emplace_back(v);
                for (int i = g.start[v]; i < g.start[v + 1]; ++i) {
                    const auto &e = g.elist[g.elist[i].rev];
                    int u = g.elist[i].to;
                    if (!e.cap || !reachable[u] || in_tree[u]) continue;
                    long long d = dist[v] + e.cost + dual_dist[u].first - dual_dist[v].first;
                    if (d < dist[u]) dist[u] = d, tree_edge[u] = g.elist[i].rev, que.emplace(d, u);
                }
            }
            std::vector<int> pairs;
            pairs.reserve(g.elist.size() / 2);
            for (int v = 0; v < n; ++v) {
                if (!in_tree[v]) continue;
                for (int i = g.start[v]; i < g.start[v + 1]; ++i) {
                    const auto &e = g.elist[i];
                    if (e.rev > i && e.to != v && in_tree[e.to]) pairs.emplace_back(i);
                }
            }
            // 同じ頂点の辺が並んでいると一度に見る辺が偏り、ピボットが増える。黄金比の刻みで散らして並べる。
            const int pair_count = int(pairs.size());
            long long step = std::max(1LL, (long long)(pair_count * 0.6180339887498949));
            while (std::gcd(step, (long long)pair_count) > 1) ++step;
            std::vector<int> arc_of(g.elist.size());  // origin の逆引き
            arcs.reserve(2 * (std::size_t(pair_count) + 1));
            origin.reserve(pair_count);
            long long index = 0;
            for (int k = 0; k < pair_count; ++k, index = (index + step) % pair_count) {
                const auto &e = g.elist[pairs[index]];
                const auto &re = g.elist[e.rev];
                arc_of[pairs[index]] = 2 * k;
                arc_of[e.rev] = 2 * k + 1;
                origin.emplace_back(pairs[index]);
                arcs.push_back({e.to, e.cap, (long long)e.cost});
                arcs.push_back({re.to, re.cap, -(long long)e.cost});
            }
            initial_cost = total_cost();
            const long long back_cost = -(max_cost * n + 1);
            arcs.push_back({s, flow_limit, back_cost});
            arcs.push_back({t, Cap(0), -back_cost});

            parent.assign(n, -1), up.assign(n, -1), depth.assign(n, 0);
            child.assign(n, -1), next.assign(n, -1), prev.assign(n, -1);
            potential.assign(n, 0);
            for (int v : order) {
                if (v == t) continue;
                int p = g.elist[tree_edge[v]].to;
                link(v, p, arc_of[tree_edge[v]]);
                depth[v] = depth[p] + 1;
                potential[v] = potential[p] - g.elist[tree_edge[v]].cost;
            }
            total = pair_count + 1;
            block = std::max(8, int(std::sqrt(double(total))));
            return true;
        }

        // 残余容量で測った費用の総和の符号を変えたもの。途中の和があふれても差は合うよう、符号なしで計算する。
        unsigned long long total_cost() const {
            unsigned long long res = 0;
            for (std::size_t i = 0; i < origin.size(); ++i)
                res -= (unsigned long long)arcs[2 * i].cap * (unsigned long long)arcs[2 * i].cost;
            return res;
        }

        void link(int v, int p, int arc) {
            parent[v] = p;
            up[v] = arc;
            next[v] = child[p];
            prev[v] = -1;
            if (next[v] != -1) prev[next[v]] = v;
            child[p] = v;
        }

        void cut(int v) {
            if (prev[v] != -1) next[prev[v]] = next[v];
            else child[parent[v]] = next[v];
            if (next[v] != -1) prev[next[v]] = prev[v];
        }

        // 被約費用が reduced（負）の辺 enter を木に入れる。
        void pivot(int enter, long long reduced) {
            int from = arcs[enter ^ 1].to, to = arcs[enter].to;
            // 閉路は lca → from → to → lca。詰まる辺のうち、この順で最後のものを木から外す（強可能性を保つ）。
            Cap d = arcs[enter].cap;
            int leave = -1;
            bool leave_from = false;
            int a = from, b = to;
            while (a != b) {
                ++work;
                if (depth[a] >= depth[b]) {
                    if (arcs[up[a] ^ 1].cap < d) d = arcs[up[a] ^ 1].cap, leave = a, leave_from = true;
                    a = parent[a];
                } else {
                    if (arcs[up[b]].cap <= d) d = arcs[up[b]].cap, leave = b, leave_from = false;
                    b = parent[b];
                }
            }
            if (d != 0) {
                arcs[enter].cap -= d;
                arcs[enter ^ 1].cap += d;
                for (int v = from; v != a; v = parent[v]) arcs[up[v] ^ 1].cap -= d, arcs[up[v]].cap += d;
                for (int v = to; v != a; v = parent[v]) arcs[up[v]].cap -= d, arcs[up[v] ^ 1].cap += d;
            }
            if (leave == -1) return;
            // 外した辺より下の部分木を、追加する辺の端点を根にしてつなぎ直す。
            int v = leave_from ? from : to, p = leave_from ? to : from;
            int arc = leave_from ? enter : enter ^ 1;
            const int top = v;
            while (true) {
                int old_parent = parent[v], old_up = up[v];
                cut(v);
                link(v, p, arc);
                if (v == leave) break;
                p = v, v = old_parent, arc = old_up ^ 1;
            }
            const long long shift = leave_from ? -reduced : reduced;
            stack.emplace_back(top);
            while (!stack.empty()) {
                int u = stack.back();
                stack.pop_back();
                ++work;
                potential[u] += shift;
                depth[u] = depth[parent[u]] + 1;
                for (int c = child[u]; c != -1; c = next[c]) stack.emplace_back(c);
            }
        }
    };
};
