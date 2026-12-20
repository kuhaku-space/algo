#pragma once
#include "internal/internal_mo.hpp"

/// @brief Mo's algorithm (rollback)
/// @see https://ei1333.hateblo.jp/entry/2017/09/11/211011
/// @see https://snuke.hatenablog.com/entry/2016/07/01/000000
struct RollbackMo : internal::MoBase {
    /// @brief 長さnの列に対するrollback Moを構築する
    /// @complexity $O(1)$
    RollbackMo(int _n) : MoBase(_n) {}

    /// @brief 左右共通の追加処理とロールバックで全クエリを実行する
    /// @complexity クエリ数を $q$ として、整列は $O(q\log q)$、
    /// コールバック呼び出しは $O((n+q)\sqrt q)$ 回
    template <class F, class G, class H, class I>
    void solve(F add, G save, H load, I answer) {
        return solve(add, add, save, load, answer);
    }
    /// @brief 左右別の追加処理とロールバックで全クエリを実行する
    /// @complexity クエリ数を $q$ として、整列は $O(q\log q)$、
    /// コールバック呼び出しは $O((n+q)\sqrt q)$ 回
    template <class F, class G, class H, class I, class J>
    void solve(F add_left, G add_right, H save, I load, J answer) {
        int width = block_width();
        auto order = sorted_order([&](int a, int b) -> bool {
            if (query_left[a] / width != query_left[b] / width) return query_left[a] < query_left[b];
            return query_right[a] < query_right[b];
        });

        auto initial = save();
        for (auto &&idx : order) {
            if (query_right[idx] - query_left[idx] < width) {
                for (int i = query_left[idx]; i < query_right[idx]; i++) add_right(i);
                answer(idx);
                load(initial);
            }
        }

        int cur_right = 0, last_block = -1;
        for (auto idx : order) {
            if (query_right[idx] - query_left[idx] < width) continue;
            int block = query_left[idx] / width;
            if (block != last_block) {
                load(initial);
                last_block = block;
                cur_right = (block + 1) * width;
            }
            while (cur_right < query_right[idx]) add_right(cur_right++);
            auto snapshot = save();
            for (int j = (block + 1) * width - 1; j >= query_left[idx]; --j) add_left(j);
            answer(idx);
            load(snapshot);
        }
    }
};
