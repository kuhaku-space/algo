#pragma once
#include <algorithm>
#include <cstdint>
#include <vector>

/// @brief 二次元 kd-tree
/// @details 点を追加してから `build()` し、最近点距離と半開矩形内の点 ID を検索する。
/// `build()` 後に点を追加したときは、もう一度 `build()` するまで検索に反映されない。
/// 距離の二乗を `std::int64_t` で扱うため、座標の絶対値は $10^9$ 以下を想定する。
/// @complexity 構築は $O(n\log n)$。検索は平均 $O(\sqrt n+k)$、
/// 最悪 $O(n)$（$k$ は報告点数）
/// @see https://tjkendev.github.io/procon-library/cpp/range_query/kd-tree.html
struct KdTree {
  private:
    struct Item {
        int id;
        int x, y;
    };
    struct Node {
        int left, right;
        Item p;
    };

  public:
    /// @brief 空の kd-tree を作る
    /// @complexity $O(1)$
    KdTree() : points(), nodes(), root(-1) {}

    /// @brief 点 `(x, y)` を追加し、追加順の ID を割り当てる
    /// @complexity 償却 $O(1)$
    void add(int x, int y) {
        int id = this->points.size();
        this->points.push_back({id, x, y});
    }

    /// @brief 追加済みのすべての点から kd-tree を構築し直す
    /// @complexity $O(n\log n)$
    void build() {
        this->nodes.clear();
        this->nodes.reserve(this->points.size());
        this->root = this->build(0, this->points.size(), 0);
    }

    /// @brief 点 `(x, y)` から最近点までの距離の二乗を返す
    /// @details 木に点が 1 つもなければ `-1` を返す。
    /// @complexity 平均 $O(\sqrt n)$、最悪 $O(n)$
    std::int64_t nearest_squared_distance(int x, int y) const {
        std::int64_t r = -1;
        this->nearest_squared_distance(this->root, x, y, 0, r);
        return r;
    }

    /// @brief 半開矩形 $[x_l,x_r)\times[y_l,y_r)$ 内にある点の ID を順不同で返す
    /// @complexity 平均 $O(\sqrt n+k)$、最悪 $O(n)$（`k` は返す点数）
    std::vector<int> points_in_rectangle(int xl, int yl, int xr, int yr) const {
        std::vector<int> res;
        this->points_in_rectangle(this->root, xl, yl, xr, yr, 0, res);
        return res;
    }

  private:
    std::vector<Item> points;
    std::vector<Node> nodes;
    int root;

    // 深さが偶数の節点は y 座標、奇数の節点は x 座標で分割する。
    // 左の部分木の座標は分割点以下、右の部分木の座標は分割点以上になる。
    int build(int l, int r, int depth) {
        if (l == r) return -1;
        int mid = (l + r) >> 1;
        if (depth & 1) {
            std::nth_element(this->points.begin() + l, this->points.begin() + mid, this->points.begin() + r,
                             [](const Item &a, const Item &b) { return a.x < b.x; });
        } else {
            std::nth_element(this->points.begin() + l, this->points.begin() + mid, this->points.begin() + r,
                             [](const Item &a, const Item &b) { return a.y < b.y; });
        }
        int res = this->nodes.size();
        this->nodes.push_back({-1, -1, this->points[mid]});
        int left = this->build(l, mid, depth + 1);
        int right = this->build(mid + 1, r, depth + 1);
        this->nodes[res].left = left;
        this->nodes[res].right = right;
        return res;
    }

    void nearest_squared_distance(int idx, int x, int y, int depth, std::int64_t &r) const {
        if (idx == -1) return;
        const Node &node = this->nodes[idx];
        std::int64_t dx = std::int64_t(x) - node.p.x, dy = std::int64_t(y) - node.p.y;
        std::int64_t d = dx * dx + dy * dy;
        if (r == -1 || d < r) r = d;
        // 分割軸に沿った差。問い合わせ点と同じ側を先に探索し、反対側は分割線までの距離で枝刈りする
        std::int64_t diff = (depth & 1) ? dx : dy;
        int near = diff < 0 ? node.left : node.right;
        int far = diff < 0 ? node.right : node.left;
        this->nearest_squared_distance(near, x, y, depth + 1, r);
        if (diff * diff < r) this->nearest_squared_distance(far, x, y, depth + 1, r);
    }

    void points_in_rectangle(int idx, int xl, int yl, int xr, int yr, int depth, std::vector<int> &res) const {
        if (idx == -1) return;
        const Node &node = this->nodes[idx];
        const Item &p = node.p;
        if (xl <= p.x && p.x < xr && yl <= p.y && p.y < yr) res.push_back(p.id);
        int c = (depth & 1) ? p.x : p.y;
        int lo = (depth & 1) ? xl : yl;
        int hi = (depth & 1) ? xr : yr;
        if (lo <= c) this->points_in_rectangle(node.left, xl, yl, xr, yr, depth + 1, res);
        if (c < hi) this->points_in_rectangle(node.right, xl, yl, xr, yr, depth + 1, res);
    }
};
