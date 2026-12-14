#pragma once
#include <algorithm>
#include <cassert>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

/// @file
/// @brief DP の遷移元記録による経路復元 (PathRecorder)
/// @details DP の状態ごとに「最後に採用した遷移の遷移元」を記録し、終点から遷移元を辿って経路を復元する。
///          DP の値を更新した箇所で `set(to, from)` を呼ぶだけでよく、復元ループを問題ごとに書かずに済む。
/// @details 状態は $[0, n)$ の整数で表す。
///          多次元の DP では `i * (m + 1) + j` のように 1 次元に潰して渡す。
///          遷移元を持たない状態が始点になる。
/// @details 遷移にラベル（選んだ品物・文字など）を付けたいときは `Label` を指定する。
///          `set(to, from, label)` で記録し、`restore_labels` で取り出す。
/// @note 空間計算量は状態数 $n$ について $O(n)$ で、更新回数に依らない。
///       経路を値に相乗りさせる `Traced` はメモリが更新回数に比例するので、
///       状態数・更新回数が多い DP ではこちらを使う。
/// @note 状態を再び始点に戻す遷移（最大部分配列和の「ここから始め直す」など）では、
///       `reset(v)` で遷移元を消す。
/// @code
/// #include <iostream>
/// #include <string>
/// #include <vector>
/// #include "data_structure/path_recorder.hpp"
///
/// int main() {
///     // 最長共通部分列 (LCS) を 1 つ復元する
///     std::string s = "ABCBDAB", t = "BDCABA";
///     int n = s.size(), m = t.size();
///     auto id = [&](int i, int j) { return i * (m + 1) + j; };
///
///     std::vector<int> dp((n + 1) * (m + 1), 0);
///     PathRecorder rec((n + 1) * (m + 1));
///     for (int i = 1; i <= n; ++i) {
///         for (int j = 1; j <= m; ++j) {
///             if (s[i - 1] == t[j - 1]) {
///                 dp[id(i, j)] = dp[id(i - 1, j - 1)] + 1;
///                 rec.set(id(i, j), id(i - 1, j - 1));
///             } else if (dp[id(i - 1, j)] >= dp[id(i, j - 1)]) {
///                 dp[id(i, j)] = dp[id(i - 1, j)];
///                 rec.set(id(i, j), id(i - 1, j));
///             } else {
///                 dp[id(i, j)] = dp[id(i, j - 1)];
///                 rec.set(id(i, j), id(i, j - 1));
///             }
///         }
///     }
///
///     // 復元した状態列のうち、i と j が両方進んだ遷移が一致した文字
///     std::string lcs;
///     auto states = rec.restore(id(n, m));
///     for (int k = 1; k < (int)states.size(); ++k) {
///         if (states[k] - states[k - 1] == m + 2) lcs += s[states[k] / (m + 1) - 1];
///     }
///     std::cout << dp[id(n, m)] << ' ' << lcs << '\n';
/// }
/// @endcode

/// @brief DP の遷移元を記録して経路を復元する
/// @details 状態 $[0, n)$ ごとに遷移元を 1 つ持つ。
///          `set` は上書きなので、DP の値を更新するたびに呼べば、最後に採用した遷移が残る。
/// @tparam Label 遷移に付けるラベルの型。`void`（既定）ならラベルを持たない。
///               `void` 以外ではデフォルト構築とコピー構築を要求する。
template <class Label = void>
struct PathRecorder {
  private:
    static constexpr bool has_label = !std::is_void_v<Label>;
    using stored_label = std::conditional_t<has_label, Label, std::monostate>;
    using label_array = std::conditional_t<has_label, std::vector<stored_label>, std::monostate>;

  public:
    /// @brief ラベルの型（`Label = void` のときは `std::monostate`）
    /// @complexity 型エイリアスで実行時計算量はない
    using label_type = stored_label;

    /// @brief 状態数 0 で構築する
    /// @complexity $O(1)$
    PathRecorder() = default;

    /// @brief 状態数 `n` で構築する。すべての状態は遷移元を持たない（始点）
    /// @pre $n \ge 0$
    /// @complexity $O(n)$
    explicit PathRecorder(int n) : _prev(n, -1) {
        if constexpr (has_label) _label.resize(n);
    }

    /// @brief 状態数を返す
    /// @complexity $O(1)$
    int size() const { return _prev.size(); }

    /// @brief 状態 `to` の遷移元を `from` にする（以前の記録は上書きする）
    /// @pre $0 \le to, from < n$
    /// @complexity $O(1)$
    void set(int to, int from)
    requires(!has_label)
    {
        assert(0 <= to && to < size() && 0 <= from && from < size());
        _prev[to] = from;
    }

    /// @brief 状態 `to` の遷移元を `from`、その遷移のラベルを `label` にする（以前の記録は上書きする）
    /// @pre $0 \le to, from < n$
    /// @complexity $O(1)$
    void set(int to, int from, label_type label)
    requires has_label
    {
        assert(0 <= to && to < size() && 0 <= from && from < size());
        _prev[to] = from;
        _label[to] = std::move(label);
    }

    /// @brief 状態 `v` の遷移元を消し、始点に戻す
    /// @pre $0 \le v < n$
    /// @complexity $O(1)$
    void reset(int v) {
        assert(0 <= v && v < size());
        _prev[v] = -1;
    }

    /// @brief 状態 `v` の遷移元を返す。遷移元が無ければ `-1`
    /// @pre $0 \le v < n$
    /// @complexity $O(1)$
    int prev(int v) const {
        assert(0 <= v && v < size());
        return _prev[v];
    }

    /// @brief 状態 `v` へ入る遷移のラベルを返す
    /// @pre $0 \le v < n$ かつ `prev(v) != -1`
    /// @complexity $O(1)$
    const label_type &label(int v) const
    requires has_label
    {
        assert(0 <= v && v < size() && _prev[v] != -1);
        return _label[v];
    }

    /// @brief 始点から `goal` までの状態列を返す（両端を含む）
    /// @details `goal` から遷移元を辿り、遷移元を持たない状態を始点とする。
    ///          `goal` 自身が始点なら `{goal}` を返す。
    /// @pre $0 \le goal < n$。`goal` から辿った遷移元が閉路を作らないこと（`assert` で検出する）
    /// @complexity 経路の状態数を $L$ として $O(L)$
    std::vector<int> restore(int goal) const {
        assert(0 <= goal && goal < size());
        std::vector<int> res;
        for (int v = goal; v != -1; v = _prev[v]) {
            assert((int)res.size() < size());
            res.emplace_back(v);
        }
        std::reverse(res.begin(), res.end());
        return res;
    }

    /// @brief 始点から `goal` までの遷移のラベルを、遷移の順に返す
    /// @details 長さは `restore(goal).size() - 1` に等しい。`goal` 自身が始点なら空を返す。
    /// @pre $0 \le goal < n$。`goal` から辿った遷移元が閉路を作らないこと（`assert` で検出する）
    /// @complexity 経路の状態数を $L$ として $O(L)$
    std::vector<label_type> restore_labels(int goal) const
    requires has_label
    {
        assert(0 <= goal && goal < size());
        std::vector<label_type> res;
        for (int v = goal; _prev[v] != -1; v = _prev[v]) {
            assert((int)res.size() < size());
            res.emplace_back(_label[v]);
        }
        std::reverse(res.begin(), res.end());
        return res;
    }

  private:
    std::vector<int> _prev;
    [[no_unique_address]] label_array _label;
};
