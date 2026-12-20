#pragma once
#include "internal/internal_mo.hpp"

/// @brief Mo's algorithm
/// @see https://ei1333.hateblo.jp/entry/2017/09/11/211011
/// @see https://snuke.hatenablog.com/entry/2016/07/01/000000
struct Mo : internal::MoBase {
    /// @brief 長さnの列に対するMoを構築する
    /// @complexity $O(1)$
    Mo(int _n) : MoBase(_n), cur_left(0), cur_right(0) {}

    /// @brief 左右共通の追加・削除処理で全クエリを実行する
    /// @complexity クエリ数を $q$ として、整列は $O(q\log q)$、
    /// コールバック呼び出しは $O((n+q)\sqrt q)$ 回
    template <class F, class G, class H>
    void solve(F add, G del, H answer) {
        return solve(add, add, del, del, answer);
    }

    /// @brief 左右別の追加・削除処理で全クエリを実行する
    /// @complexity クエリ数を $q$ として、整列は $O(q\log q)$、
    /// コールバック呼び出しは $O((n+q)\sqrt q)$ 回
    template <class F, class G, class H, class I, class J>
    void solve(F add_left, G add_right, H del_left, I del_right, J answer) {
        int width = block_width();
        auto order = sorted_order([&](int a, int b) -> bool {
            if (query_left[a] / width != query_left[b] / width) return query_left[a] < query_left[b];
            return (query_left[a] / width % 2 == 0) ? (query_right[a] < query_right[b])
                                                    : (query_right[b] < query_right[a]);
        });
        for (int idx : order) {
            while (cur_left > query_left[idx]) add_left(--cur_left);
            while (cur_right < query_right[idx]) add_right(cur_right++);
            while (cur_left < query_left[idx]) del_left(cur_left++);
            while (cur_right > query_right[idx]) del_right(--cur_right);
            answer(idx);
        }
    }

  private:
    int cur_left, cur_right;
};
