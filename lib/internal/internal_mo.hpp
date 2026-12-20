#pragma once
#include <algorithm>
#include <cmath>
#include <iostream>
#include <numeric>
#include <vector>

namespace internal {

/// @brief `Mo`・`RollbackMo` の共通部分（区間クエリの追加と並べ替え）
struct MoBase {
    /// @brief 標準入力からq個の区間を追加する
    /// @param q 読み込む区間の個数
    /// @param origin 入力の添字の起点（1-indexedなら1、0-indexedなら0）
    /// @param closed 入力が閉区間 $[l, r]$ ならtrue、半開区間 $[l, r)$ ならfalse
    /// @complexity $O(q)$
    void input(int q, int origin = 1, bool closed = false) {
        for (int i = 0; i < q; ++i) {
            int l, r;
            std::cin >> l >> r;
            add(l - origin, r - origin + closed);
        }
    }

    /// @brief 半開区間を追加する
    /// @complexity 償却 $O(1)$
    void add(int l, int r) {
        query_left.emplace_back(l);
        query_right.emplace_back(r);
    }

  protected:
    std::vector<int> query_left, query_right;
    int n;

    explicit MoBase(int _n) : n(_n) {}

    // クエリ数 q に対するブロック幅 n / sqrt(q)
    int block_width() const {
        int q = query_left.size();
        return std::max(1, int(n / std::sqrt(q)));
    }

    // クエリの添字を comp の順に並べて返す
    template <class Comp>
    std::vector<int> sorted_order(Comp comp) const {
        std::vector<int> order(query_left.size());
        std::iota(order.begin(), order.end(), 0);
        std::sort(order.begin(), order.end(), comp);
        return order;
    }
};

}  // namespace internal
