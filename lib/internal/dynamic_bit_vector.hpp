#pragma once
#include <algorithm>
#include <bit>
#include <cassert>
#include <cstdint>
#include <functional>
#include <utility>
#include <vector>
#include "random/xoroshiro128.hpp"

namespace internal {

/// @brief 動的完備辞書
/// @details 各ノードが最大 `CAP` ビットを持つ treap。挿入・削除は根から 1 回たどるだけで
///          その場で行い、ノードが満杯のときだけ半分に分けて新しいノードを木に挿入する。
///          ノードが疎になったら全体を作り直すので、ノード数は常に $O(n / \mathrm{CAP} + 1)$。
struct dynamic_bit_vector {
  private:
    static constexpr unsigned int W = 16;          // 1 ノードの語数
    static constexpr unsigned int CAP = 64 * W;    // 1 ノードのビット数の上限
    static constexpr unsigned int FILL = CAP / 2;  // 一括構築・分割後の 1 ノードのビット数

    struct node_t {
        node_t *ch[2] = {nullptr, nullptr};
        unsigned int cnt = 0, sum = 0;  // 部分木全体のビット数・1 の個数
        unsigned int len = 0, own = 0;  // このノードのビット数・1 の個数
        unsigned int priority = 0;
        std::uint64_t bits[W] = {};  // len 以降のビットは常に 0
    };
    using node_ptr = node_t *;

    static unsigned int count(node_ptr t) { return t ? t->cnt : 0; }
    static unsigned int ones(node_ptr t) { return t ? t->sum : 0; }

  public:
    dynamic_bit_vector() = default;
    dynamic_bit_vector(const dynamic_bit_vector &rhs) : root(clone(rhs.root)), nodes(rhs.nodes), gen(rhs.gen) {}
    dynamic_bit_vector(dynamic_bit_vector &&rhs) noexcept
        : root(std::exchange(rhs.root, nullptr)), nodes(std::exchange(rhs.nodes, 0)), gen(rhs.gen) {}
    dynamic_bit_vector &operator=(dynamic_bit_vector rhs) noexcept {
        std::swap(root, rhs.root);
        std::swap(nodes, rhs.nodes);
        std::swap(gen, rhs.gen);
        return *this;
    }
    ~dynamic_bit_vector() { destroy(root); }

    /// 先頭 n ビットが words で与えられる列で作り直す
    void build(const std::vector<std::uint64_t> &words, unsigned int n) {
        destroy(root);
        root = nullptr;
        nodes = (n + FILL - 1) / FILL;
        if (n == 0) return;
        std::vector<node_ptr> ptrs(nodes);
        for (unsigned int i = 0; i < nodes; ++i) {
            node_ptr t = new node_t();
            t->len = std::min(FILL, n - i * FILL);
            for (unsigned int j = 0; j * 64 < t->len; ++j) t->bits[j] = words[i * (FILL / 64) + j];
            if (t->len % 64) t->bits[(t->len - 1) / 64] &= (std::uint64_t(1) << (t->len % 64)) - 1;
            for (unsigned int j = 0; j < W; ++j) t->own += std::popcount(t->bits[j]);
            ptrs[i] = t;
        }
        // 平衡な形に組み、深さの浅い順に大きい乱数を割り当てて heap 条件を満たす
        std::vector<unsigned int> depth(nodes);
        root = build_balanced(ptrs, depth, 0, nodes, 0);
        std::vector<unsigned int> pri(nodes), order(nodes);
        for (auto &p : pri) p = random_priority();
        std::sort(pri.begin(), pri.end(), std::greater<>());
        for (unsigned int i = 0; i < nodes; ++i) order[i] = i;
        std::stable_sort(order.begin(), order.end(),
                         [&](unsigned int a, unsigned int b) { return depth[a] < depth[b]; });
        for (unsigned int i = 0; i < nodes; ++i) ptrs[order[i]]->priority = pri[i];
    }

    unsigned int size() const { return count(root); }

    bool operator[](unsigned int k) const { return get(k); }
    bool get(unsigned int k) const {
        assert(k < size());
        node_ptr t = root;
        while (true) {
            unsigned int c = count(t->ch[0]);
            if (k < c) {
                t = t->ch[0];
                continue;
            }
            k -= c;
            if (k < t->len) return t->bits[k / 64] >> (k % 64) & 1;
            k -= t->len;
            t = t->ch[1];
        }
    }

    /// [0, k) の 1 の個数
    unsigned int rank(unsigned int k) const {
        assert(k <= size());
        unsigned int res = 0;
        node_ptr t = root;
        while (k) {
            if (k == t->cnt) return res + t->sum;
            unsigned int c = count(t->ch[0]);
            if (k <= c) {
                t = t->ch[0];
                continue;
            }
            res += ones(t->ch[0]);
            k -= c;
            if (k <= t->len) return res + leaf_rank(t, k);
            res += t->own;
            k -= t->len;
            t = t->ch[1];
        }
        return res;
    }
    unsigned int rank(bool val, unsigned int k) const { return val ? rank(k) : k - rank(k); }

    /// 位置 k に f を挿入し、挿入前の [0, k) の 1 の個数を返す
    unsigned int insert(unsigned int k, bool f) {
        assert(k <= size());
        if (!root) {
            root = new node_t();
            root->priority = random_priority();
            nodes = 1;
        }
        const unsigned int pos = k;
        path.clear();
        node_ptr t = root;
        unsigned int res = 0;
        while (true) {
            path.emplace_back(t);
            unsigned int c = count(t->ch[0]);
            if (k < c) {
                t = t->ch[0];
                continue;
            }
            res += ones(t->ch[0]);
            k -= c;
            if (k <= t->len) break;
            res += t->own;
            k -= t->len;
            t = t->ch[1];
        }
        res += leaf_rank(t, k);
        if (t->len < CAP) {
            for (node_ptr p : path) ++p->cnt, p->sum += f;
            leaf_insert(t, k, f);
            return res;
        }
        // 満杯なので後半 FILL ビットを新しいノード u に移してから挿入する
        node_ptr u = new node_t();
        u->priority = random_priority();
        ++nodes;
        for (unsigned int j = 0; j < W / 2; ++j) u->bits[j] = t->bits[W / 2 + j], t->bits[W / 2 + j] = 0;
        u->len = CAP - FILL, t->len = FILL;
        u->own = 0;
        for (unsigned int j = 0; j < W / 2; ++j) u->own += std::popcount(u->bits[j]);
        t->own -= u->own;
        if (k <= FILL) leaf_insert(t, k, f);
        else leaf_insert(u, k - FILL, f);
        u->cnt = u->len, u->sum = u->own;
        // u を除いた状態で経路上の集計を直し、t の直後の位置に u を挿入する
        for (auto it = path.rbegin(); it != path.rend(); ++it) update(*it);
        root = insert_node(root, u, pos - k + t->len);
        return res;
    }

    /// 位置 k のビットを削除し、そのビットと [0, k) の 1 の個数を返す
    std::pair<bool, unsigned int> erase(unsigned int k) {
        assert(k < size());
        path.clear();
        node_ptr t = root;
        unsigned int res = 0;
        while (true) {
            path.emplace_back(t);
            unsigned int c = count(t->ch[0]);
            if (k < c) {
                t = t->ch[0];
                continue;
            }
            res += ones(t->ch[0]);
            k -= c;
            if (k < t->len) break;
            res += t->own;
            k -= t->len;
            t = t->ch[1];
        }
        res += leaf_rank(t, k);
        const bool f = t->bits[k / 64] >> (k % 64) & 1;
        for (node_ptr p : path) --p->cnt, p->sum -= f;
        leaf_erase(t, k);
        if (t->len == 0) {
            node_ptr m = merge(t->ch[0], t->ch[1]);
            if (path.size() == 1) root = m;
            else {
                node_ptr p = path[path.size() - 2];
                p->ch[p->ch[1] == t] = m;
            }
            delete t;
            --nodes;
        }
        // 平均のビット数が CAP / 8 を下回ったら作り直す（償却 O(1)）
        if ((unsigned long long)nodes * (CAP / 8) > (unsigned long long)size() + CAP) rebuild();
        return {f, res};
    }

  private:
    node_ptr root = nullptr;
    unsigned int nodes = 0;
    Xoroshiro128 gen;
    std::vector<node_ptr> path;

    unsigned int random_priority() { return gen() >> 32; }

    static unsigned int leaf_rank(node_ptr t, unsigned int k) {
        unsigned int res = 0, w = k / 64;
        for (unsigned int j = 0; j < w; ++j) res += std::popcount(t->bits[j]);
        if (k % 64) res += std::popcount(t->bits[w] & ((std::uint64_t(1) << (k % 64)) - 1));
        return res;
    }

    static void leaf_insert(node_ptr t, unsigned int k, bool f) {
        const unsigned int w = k / 64, off = k % 64;
        for (unsigned int j = t->len / 64; j > w; --j) t->bits[j] = (t->bits[j] << 1) | (t->bits[j - 1] >> 63);
        const std::uint64_t low = (std::uint64_t(1) << off) - 1, x = t->bits[w];
        t->bits[w] = (x & low) | (std::uint64_t(f) << off) | ((x & ~low) << 1);
        ++t->len, t->own += f;
    }

    static void leaf_erase(node_ptr t, unsigned int k) {
        const unsigned int w = k / 64, off = k % 64, last = (t->len - 1) / 64;
        const std::uint64_t low = (std::uint64_t(1) << off) - 1, x = t->bits[w];
        t->own -= x >> off & 1;
        t->bits[w] = (x & low) | ((x >> 1) & ~low);
        for (unsigned int j = w; j < last; ++j) {
            t->bits[j] |= t->bits[j + 1] << 63;
            t->bits[j + 1] >>= 1;
        }
        --t->len;
    }

    static node_ptr update(node_ptr t) {
        t->cnt = count(t->ch[0]) + t->len + count(t->ch[1]);
        t->sum = ones(t->ch[0]) + t->own + ones(t->ch[1]);
        return t;
    }

    static node_ptr merge(node_ptr l, node_ptr r) {
        if (!l || !r) return l ? l : r;
        if (l->priority > r->priority) {
            l->ch[1] = merge(l->ch[1], r);
            return update(l);
        }
        r->ch[0] = merge(l, r->ch[0]);
        return update(r);
    }

    // 先頭 p ビットとそれ以降に分ける。p はノードの境界でなければならない
    static std::pair<node_ptr, node_ptr> split(node_ptr t, unsigned int p) {
        if (!t) return {nullptr, nullptr};
        unsigned int c = count(t->ch[0]);
        if (p <= c) {
            auto [l, r] = split(t->ch[0], p);
            t->ch[0] = r;
            return {l, update(t)};
        }
        assert(p >= c + t->len);
        auto [l, r] = split(t->ch[1], p - c - t->len);
        t->ch[1] = l;
        return {update(t), r};
    }

    // ノードの境界 p に単独ノード u を挿入する
    static node_ptr insert_node(node_ptr t, node_ptr u, unsigned int p) {
        if (!t) return u;
        if (u->priority > t->priority) {
            auto [l, r] = split(t, p);
            u->ch[0] = l, u->ch[1] = r;
            return update(u);
        }
        unsigned int c = count(t->ch[0]);
        if (p <= c) t->ch[0] = insert_node(t->ch[0], u, p);
        else t->ch[1] = insert_node(t->ch[1], u, p - c - t->len);
        return update(t);
    }

    static node_ptr build_balanced(const std::vector<node_ptr> &ptrs, std::vector<unsigned int> &depth, unsigned int l,
                                   unsigned int r, unsigned int d) {
        if (l == r) return nullptr;
        unsigned int m = (l + r) / 2;
        depth[m] = d;
        node_ptr t = ptrs[m];
        t->ch[0] = build_balanced(ptrs, depth, l, m, d + 1);
        t->ch[1] = build_balanced(ptrs, depth, m + 1, r, d + 1);
        return update(t);
    }

    // 全ビットを詰め直して平衡な木を作り直す
    void rebuild() {
        const unsigned int n = size();
        std::vector<std::uint64_t> words((n + 63) / 64 + 1, 0);
        unsigned int pos = 0;
        collect(root, words, pos);
        build(words, n);
    }

    static void collect(node_ptr t, std::vector<std::uint64_t> &words, unsigned int &pos) {
        if (!t) return;
        collect(t->ch[0], words, pos);
        for (unsigned int j = 0; j * 64 < t->len; ++j) {
            const std::uint64_t x = t->bits[j];
            const unsigned int w = pos / 64, off = pos % 64;
            words[w] |= x << off;
            if (off) words[w + 1] |= x >> (64 - off);
            pos += std::min(64u, t->len - j * 64);
        }
        collect(t->ch[1], words, pos);
    }

    static node_ptr clone(node_ptr t) {
        if (!t) return nullptr;
        node_ptr u = new node_t(*t);
        u->ch[0] = clone(t->ch[0]);
        u->ch[1] = clone(t->ch[1]);
        return u;
    }

    static void destroy(node_ptr t) {
        if (!t) return;
        destroy(t->ch[0]);
        destroy(t->ch[1]);
        delete t;
    }
};

}  // namespace internal
