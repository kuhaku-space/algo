#pragma once
#include <algorithm>
#include <bit>
#include <cassert>
#include <map>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>
#include "algebra/monoid.hpp"
#include "data_structure/undo_union_find.hpp"

/// @brief 辺の追加・削除を先読みして処理するオフライン動的連結性
/// @details `add` / `erase` を時刻順に登録してから `build` と `solve` を呼ぶ。
/// `M` を指定すると各頂点に値を持たせ、`apply` で登録した値の更新を反映しながら、連結成分ごとの値の総積を
/// `prod` で求められる。
/// @tparam M 頂点の値の可換モノイド。`void` なら値を持たない
/// @code
/// #include <iostream>
/// #include <vector>
/// #include "algebra/monoid.hpp"
/// #include "data_structure/offline_dynamic_connectivity.hpp"
///
/// int main() {
///     // 時刻 0: 辺 (0, 1) を張る、時刻 1: 頂点 2 に 5 を足す、時刻 2: 辺 (1, 2) を張る、時刻 3: 辺 (0, 1) を消す
///     OfflineDynamicConnectivity<monoid::Add<long long>> dc(std::vector<long long>{1, 2, 3}, 4);
///     dc.add(0, 0, 1);
///     dc.apply(1, 2, 5);
///     dc.add(2, 1, 2);
///     dc.erase(3, 0, 1);
///     dc.build();
///     dc.solve([&](int t) { std::cout << t << ": " << dc.prod(0) << '\n'; });
///     // 0: 3, 1: 3, 2: 11, 3: 1
/// }
/// @endcode
/// @complexity 前処理はイベント数を $k$ として $O(k\log(k+q))$、
/// `solve` は $O((q+k\log q)\log n)$（コールバックの実行時間を除く）
template <class M = void>
requires std::is_void_v<M> || monoid_type<M>
struct OfflineDynamicConnectivity {
  private:
    static constexpr bool has_value = !std::is_void_v<M>;
    struct NoValue {
        using value_type = std::monostate;
    };
    using T = typename std::conditional_t<has_value, M, NoValue>::value_type;

  public:
    /// @brief `n` 頂点・`q` 時刻の問い合わせを処理するオブジェクトを作る
    /// @details `M` を指定したときの頂点の値は `M::id()`
    /// @complexity $O(n+q)$
    OfflineDynamicConnectivity(int n, int q) : _q(q), uf(n) {
        _size = std::bit_ceil<unsigned>(_q);
        seg = std::vector(_size << 1, std::vector<std::pair<int, int>>());
        if constexpr (has_value) {
            val = std::vector<T>(n, M::id());
            seg_val = std::vector(_size << 1, std::vector<std::pair<int, T>>());
        }
    }

    /// @brief 頂点 `i` の値を `a[i]` として、`q` 時刻の問い合わせを処理するオブジェクトを作る
    /// @complexity $O(n+q)$
    OfflineDynamicConnectivity(const std::vector<T> &a, int q)
    requires has_value
        : OfflineDynamicConnectivity(a.size(), q) {
        val = a;
    }

    /// @brief 時刻 `t` に無向辺 `(u, v)` を追加するイベントを登録する
    /// @complexity $O(\log k)$
    void add(int t, int u, int v) {
        auto p = std::minmax(u, v);
        mp[p].emplace_back(t, 0);
    }

    /// @brief 時刻 `t` に無向辺 `(u, v)` を削除するイベントを登録する
    /// @complexity $O(\log k)$
    void erase(int t, int u, int v) {
        auto p = std::minmax(u, v);
        mp[p].emplace_back(t, 1);
    }

    /// @brief 時刻 `t` に頂点 `v` の値を `M::op(値, x)` へ更新するイベントを登録する
    /// @details 更新は時刻 `t` 以降のすべての問い合わせに反映される
    /// @complexity $O(\log q)$
    void apply(int t, int v, const T &x)
    requires has_value
    {
        add_interval(t, _q, [&](int k) { seg_val[k].emplace_back(v, x); });
    }

    /// @brief 登録したイベントから各辺が有効な時刻区間を構築する
    /// @complexity イベント数を $k$ として $O(k\log(k+q))$
    void build() {
        for (auto [p, v] : mp) {
            std::sort(v.begin(), v.end());
            int s = 0;
            int last = 0;
            for (auto q : v) {
                if (q.second == 0) {
                    if (s++ == 0) last = q.first;
                } else {
                    assert(s > 0);
                    if (--s == 0) add_edge_interval(last, q.first, p);
                }
            }
            if (s) add_edge_interval(last, _q, p);
        }
    }

    /// @brief 各時刻のグラフ状態を復元し、`query(t)` を呼ぶ
    /// @details `query(t)` の中では、時刻 `t` のイベントまで反映した状態を `same` / `prod` で参照できる
    /// @complexity $O((q+k\log q)\log n)$（`query` の実行時間を除く）
    template <class F>
    void solve(F &&query, int k = 1) {
        int state = uf.snapshot();
        [[maybe_unused]] int val_state = 0;
        if constexpr (has_value) val_state = history.size();
        for (auto [u, v] : seg[k]) unite(u, v);
        if constexpr (has_value) {
            for (auto &[v, x] : seg_val[k]) {
                int r = uf.root(v);
                history.emplace_back(r, val[r]);
                val[r] = M::op(val[r], x);
            }
        }
        if (k < _size) {
            solve(query, 2 * k);
            solve(query, 2 * k + 1);
        } else if (k < _size + _q) {
            query(k - _size);
        }
        if constexpr (has_value) {
            while ((int)history.size() > val_state) {
                val[history.back().first] = history.back().second;
                history.pop_back();
            }
        }
        uf.rollback(state);
    }

    /// @brief 現在復元中の時刻で `u`, `v` が連結なら true を返す
    /// @complexity $O(\log n)$
    bool same(int u, int v) const { return uf.same(u, v); }

    /// @brief 現在復元中の時刻で、`v` を含む連結成分の値の総積を返す
    /// @complexity $O(\log n)$
    T prod(int v) const
    requires has_value
    {
        return val[uf.root(v)];
    }

  private:
    int _q, _size;
    std::vector<std::vector<std::pair<int, int>>> seg;
    std::map<std::pair<int, int>, std::vector<std::pair<int, int>>> mp;
    UndoUnionFind uf;
    // 連結成分の代表が持つ値の総積と、巻き戻し用の (代表, 更新前の値) の履歴
    [[no_unique_address]] std::conditional_t<has_value, std::vector<T>, std::monostate> val;
    [[no_unique_address]] std::conditional_t<has_value, std::vector<std::pair<int, T>>, std::monostate> history;
    [[no_unique_address]] std::conditional_t<has_value, std::vector<std::vector<std::pair<int, T>>>, std::monostate>
        seg_val;

    void unite(int u, int v) {
        u = uf.root(u), v = uf.root(v);
        if (!uf.unite(u, v)) return;
        if constexpr (has_value) {
            if (uf.root(u) != u) std::swap(u, v);
            history.emplace_back(u, val[u]);
            val[u] = M::op(val[u], val[v]);
        }
    }

    // 時刻区間 [l, r) を覆うセグメント木のノードそれぞれに f(ノード) を呼ぶ
    template <class F>
    void add_interval(int l, int r, F f) {
        assert(0 <= l && l <= _q);
        assert(0 <= r && r <= _q);
        l += _size, r += _size;
        for (; l < r; l >>= 1, r >>= 1) {
            if (l & 1) f(l++);
            if (r & 1) f(--r);
        }
    }

    void add_edge_interval(int l, int r, std::pair<int, int> p) {
        add_interval(l, r, [&](int k) { seg[k].emplace_back(p); });
    }
};
