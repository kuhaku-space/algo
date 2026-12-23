#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>
#include "data_structure/coordinate_compression.hpp"
#include "data_structure/union_find.hpp"
#include "geometry/geometry.hpp"

/// @file
/// @brief マンハッタン距離最小全域木 (Manhattan Minimum Spanning Tree)

/// @brief 点集合 `ps` 上のマンハッタン距離最小全域木の辺集合 `(u, v, cost)` を返す
/// @complexity 点数を $n$ として $O(n\log n)$
template <class T>
auto manhattan_minimum_spanning_tree(const Points<T> &ps) {
    using Cost = std::conditional_t<std::is_integral_v<T>, std::int64_t, T>;
    int n = ps.size();
    if (n <= 1) return std::vector<std::tuple<int, int, Cost>>{};
    struct Edge {
        Cost w;
        int u, v;
        bool operator<(const Edge &rhs) const { return w < rhs.w; }
    };
    std::vector<Edge> cand;
    cand.reserve(n * 4);
    std::vector<Point<Cost>> pts(n);
    for (int i = 0; i < n; ++i) pts[i] = Point<Cost>(ps[i].x, ps[i].y);
    std::vector<int> ord(n);
    for (int dir = 0; dir < 4; ++dir) {
        if (dir == 1 || dir == 3) {
            for (auto &p : pts) std::swap(p.x, p.y);
        } else if (dir == 2) {
            for (auto &p : pts) p.x = -p.x;
        }
        for (int i = 0; i < n; ++i) ord[i] = i;
        std::sort(ord.begin(), ord.end(), [&](int i, int j) {
            if (pts[i].x != pts[j].x) return pts[i].x > pts[j].x;
            return pts[i].y > pts[j].y;
        });
        std::vector<Cost> diffs(n);
        for (int i = 0; i < n; ++i) diffs[i] = -(pts[i].y - pts[i].x);
        CoordinateCompression<Cost> cd(diffs);
        int m = cd.size();
        const Cost inf = std::numeric_limits<Cost>::max();
        std::vector<std::pair<Cost, int>> bit(m + 1, {inf, -1});
        auto update = [&](int idx, std::pair<Cost, int> val) {
            for (++idx; idx <= m; idx += idx & -idx) {
                if (val.first < bit[idx].first) bit[idx] = val;
            }
        };
        auto query = [&](int idx) {
            std::pair<Cost, int> res = {inf, -1};
            for (++idx; idx > 0; idx -= idx & -idx) {
                if (bit[idx].first < res.first) res = bit[idx];
            }
            return res;
        };
        for (int i : ord) {
            int pos = cd.get(-(pts[i].y - pts[i].x));
            auto [val, j] = query(pos);
            if (j != -1) {
                Cost w =
                    std::abs(static_cast<Cost>(ps[i].x) - ps[j].x) + std::abs(static_cast<Cost>(ps[i].y) - ps[j].y);
                cand.push_back({w, i, j});
            }
            update(pos, {pts[i].x + pts[i].y, i});
        }
    }
    std::sort(cand.begin(), cand.end());
    UnionFind uf(n);
    std::vector<std::tuple<int, int, Cost>> res;
    res.reserve(n - 1);
    for (const auto &e : cand) {
        if (uf.unite(e.u, e.v)) res.emplace_back(e.u, e.v, e.w);
    }
    return res;
}
