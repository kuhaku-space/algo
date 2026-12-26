// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/min_cost_b_flow
#include <algorithm>
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>
#include "flow/min_cost_flow.hpp"

struct Edge {
    int from, to;
    std::int64_t lower, upper, cost;
};

std::string to_string(__int128 x) {
    if (x == 0) return "0";
    bool negative = x < 0;
    std::string res;
    for (; x != 0; x /= 10) res += char('0' + int(negative ? -(x % 10) : x % 10));
    if (negative) res += '-';
    std::reverse(res.begin(), res.end());
    return res;
}

int main(void) {
    int n, m;
    std::cin >> n >> m;
    std::vector<std::int64_t> b(n);
    for (auto &x : b) std::cin >> x;
    std::vector<Edge> edges(m);
    for (auto &[from, to, lower, upper, cost] : edges) std::cin >> from >> to >> lower >> upper >> cost;

    // 負コストの辺は先に上限まで流しておき、流量を減らす向きの辺（コストは正）として張る。
    int s = n, t = n + 1;
    MinCostFlow<std::int64_t, std::int64_t> mcf(n + 2);
    for (auto &[from, to, lower, upper, cost] : edges) {
        std::int64_t base = cost < 0 ? upper : lower;
        b[from] -= base;
        b[to] += base;
        if (cost < 0) mcf.add_edge(to, from, upper - lower, -cost);
        else mcf.add_edge(from, to, upper - lower, cost);
    }
    std::int64_t supply = 0, demand = 0;
    for (int v = 0; v < n; ++v) {
        if (b[v] > 0) {
            mcf.add_edge(s, v, b[v], 0);
            supply += b[v];
        } else if (b[v] < 0) {
            mcf.add_edge(v, t, -b[v], 0);
            demand -= b[v];
        }
    }
    if (supply != demand || mcf.flow(s, t, supply).first != supply) {
        std::cout << "infeasible" << '\n';
        return 0;
    }

    // 総費用は 64 bit に収まらないことがあるため、flow の返り値を使わずに流量から求める。
    __int128 z = 0;
    std::vector<std::int64_t> f(m);
    for (int i = 0; i < m; ++i) {
        auto &e = edges[i];
        std::int64_t flow = mcf.get_edge(i).flow;
        f[i] = e.cost < 0 ? e.upper - flow : e.lower + flow;
        z += (__int128)f[i] * e.cost;
    }

    // 最適なら残余グラフに負閉路がなく、全頂点を距離 0 の始点とした最短距離が双対変数になる。
    std::vector<std::int64_t> p(n);
    for (bool updated = true; updated;) {
        updated = false;
        for (int i = 0; i < m; ++i) {
            auto &e = edges[i];
            if (f[i] < e.upper && p[e.from] + e.cost < p[e.to]) {
                p[e.to] = p[e.from] + e.cost;
                updated = true;
            }
            if (f[i] > e.lower && p[e.to] - e.cost < p[e.from]) {
                p[e.from] = p[e.to] - e.cost;
                updated = true;
            }
        }
    }

    std::cout << to_string(z) << '\n';
    for (auto x : p) std::cout << x << '\n';
    for (auto x : f) std::cout << x << '\n';

    return 0;
}
