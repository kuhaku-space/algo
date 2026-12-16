#pragma once
#include <algorithm>
#include <cassert>
#include <concepts>
#include <iterator>
#include <map>
#include <optional>
#include <utility>

/// @file
/// @brief 互いに素な半開区間の集合
/// @code
/// #include <iostream>
/// #include "data_structure/range_set.hpp"
///
/// int main() {
///     RangeSet<int> rs;
///     rs.insert(0, 3);
///     rs.insert(5, 8);
///     rs.insert(3, 4);  // [0, 3) と接するので [0, 4) に併合される
///     rs.erase(6);      // [5, 8) が [5, 6) と [7, 8) に分かれる
///
///     for (auto [l, r] : rs) std::cout << '[' << l << ", " << r << ") ";
///     std::cout << '\n';
///     std::cout << rs.size() << ' ' << rs.length() << '\n';
///     std::cout << rs.contains(2) << ' ' << rs.contains(4) << '\n';
///     std::cout << rs.mex(0) << '\n';  // 0 以上で含まれない最小の値
///
///     // [2, 10) を追加し、新たに覆われた部分を列挙する
///     rs.insert(2, 10, [](int l, int r) { std::cout << '[' << l << ", " << r << ") "; });
///     std::cout << '\n';
///     // [3, 7) と交わる管理区間を列挙する
///     rs.erase(5, 6);
///     for (auto it = rs.lower_bound(3); it != rs.end() && it->first < 7; ++it)
///         std::cout << '[' << it->first << ", " << it->second << ") ";
///     std::cout << '\n';
///     // 0 以上で含まれない値を小さい方から 3 個追加し、追加した部分を列挙する
///     rs.fill(0, 3, [](int l, int r) { std::cout << '[' << l << ", " << r << ") "; });
///     std::cout << '\n';
/// }
/// @endcode

/// @brief 互いに素な半開区間の集合
/// @details 区間は接するものも併合して持つので、管理区間どうしは隙間を空けて並ぶ。
/// @tparam T 座標の型。比較・加減算ができること。1 点を扱う操作では `x + 1` も使う
/// @complexity 管理区間の個数を $q$ とする
template <class T>
struct RangeSet {
    /// @brief 管理区間 $[l, r)$ を `(l, r)` として左端の昇順にたどるイテレータ
    using const_iterator = std::map<T, T>::const_iterator;

    /// @brief 空の区間集合を構築する
    /// @complexity $O(1)$
    RangeSet() : intervals(), len() {}

    /// @brief 左端が最小の管理区間を指すイテレータを返す
    /// @complexity $O(1)$
    const_iterator begin() const { return intervals.begin(); }

    /// @brief 終端を指すイテレータを返す
    /// @complexity $O(1)$
    const_iterator end() const { return intervals.end(); }

    /// @brief 区間集合が空なら true を返す
    /// @complexity $O(1)$
    bool empty() const { return intervals.empty(); }

    /// @brief 管理区間の個数を返す
    /// @complexity $O(1)$
    int size() const { return intervals.size(); }

    /// @brief 区間集合が覆う長さの総和を返す
    /// @complexity $O(1)$
    T length() const { return len; }

    /// @brief すべての区間を削除する
    /// @complexity $O(q)$
    void clear() {
        intervals.clear();
        len = T();
    }

    /// @brief x を含む管理区間 $[l, r)$ を返す
    /// @return x がどの区間にも含まれなければ `std::nullopt`
    /// @complexity $O(\log q)$
    std::optional<std::pair<T, T>> get(T x) const {
        auto it = find(x);
        if (it == intervals.end()) return std::nullopt;
        return std::make_pair(it->first, it->second);
    }

    /// @brief x が区間集合に含まれるなら true を返す
    /// @complexity $O(\log q)$
    bool contains(T x) const { return find(x) != intervals.end(); }

    /// @brief $[l, r)$ 全体が区間集合に含まれるなら true を返す
    /// @details $l = r$ なら true を返す。
    /// @pre $l \le r$
    /// @complexity $O(\log q)$
    bool contains(T l, T r) const {
        assert(l <= r);
        if (l == r) return true;
        auto it = find(l);
        return it != intervals.end() && r <= it->second;
    }

    /// @brief x と y が同じ管理区間に含まれるなら true を返す
    /// @complexity $O(\log q)$
    bool same(T x, T y) const {
        auto it = find(x);
        return it != intervals.end() && it->first <= y && y < it->second;
    }

    /// @brief x を含むか x より右にある管理区間のうち、最も左のものを指すイテレータを返す
    /// @details 右端が x より大きい最初の管理区間を指す。無ければ `end()` を返す。
    ///          $[l, r)$ と交わる管理区間は、`lower_bound(l)` から左端が $r$ 未満の間たどれば列挙できる。
    /// @complexity $O(\log q)$
    const_iterator lower_bound(T x) const {
        auto it = intervals.upper_bound(x);
        if (it != intervals.begin() && x < std::prev(it)->second) --it;
        return it;
    }

    /// @brief x 以上で区間集合に含まれない最小の値を返す
    /// @complexity $O(\log q)$
    T mex(T x) const {
        auto it = find(x);
        return it == intervals.end() ? x : it->second;
    }

    /// @brief $[l, r)$ を追加し、重なる区間と接する区間を併合する
    /// @return 併合後に $[l, r)$ を含む管理区間。$l = r$ なら何もせず $[l, r)$ を返す
    /// @pre $l \le r$
    /// @complexity 併合で消える区間の個数を $k$ として $O(\log q + k)$
    std::pair<T, T> insert(T l, T r) {
        return insert(l, r, [](T, T) {});
    }

    /// @brief $[l, r)$ を追加し、新たに覆われた部分区間 $[a, b)$ ごとに `f(a, b)` を呼ぶ
    /// @details `f` は $[l, r)$ のうち追加前に覆われていなかった極大な部分区間について、左から順に呼ばれる。
    /// @param f `f(a, b)` と呼べる関数。この区間集合を変更してはならない
    /// @return 併合後に $[l, r)$ を含む管理区間。$l = r$ なら何もせず $[l, r)$ を返す
    /// @pre $l \le r$
    /// @complexity 併合で消える区間の個数を $k$ として $O(\log q + k)$
    template <class F>
    requires std::invocable<F &, T, T>
    std::pair<T, T> insert(T l, T r, F f) {
        assert(l <= r);
        if (l == r) return std::make_pair(l, r);
        auto it = intervals.upper_bound(l);
        if (it != intervals.begin() && l <= std::prev(it)->second) --it;
        else it = intervals.emplace_hint(it, l, l);
        // 覆われていることが分かっている範囲の右端
        T c = std::max(l, it->second);
        for (auto nx = std::next(it); nx != intervals.end() && nx->first <= r;) {
            if (c < nx->first) f(c, nx->first);
            c = std::max(c, nx->second);
            r = std::max(r, nx->second);
            len -= nx->second - nx->first;
            nx = intervals.erase(nx);
        }
        if (c < r) f(c, r);
        if (it->second < r) {
            len += r - it->second;
            it->second = r;
        }
        return std::make_pair(it->first, it->second);
    }

    /// @brief 1 点 x を追加する
    /// @return 併合後に x を含む管理区間
    /// @complexity $O(\log q)$
    std::pair<T, T> insert(T x) { return insert(x, x + 1); }

    /// @brief x 以上で区間集合に含まれない値を、小さい方から k 個追加する
    /// @pre $k \ge 0$
    /// @complexity 併合で消える区間の個数を $m$ として $O(\log q + m)$
    void fill(T x, T k) {
        fill(x, k, [](T, T) {});
    }

    /// @brief x 以上で区間集合に含まれない値を小さい方から k 個追加し、追加した部分区間 $[a, b)$ ごとに `f(a, b)`
    /// を呼ぶ
    /// @details `f` は追加した値をまとめた極大な部分区間について、左から順に呼ばれる。
    ///          部分区間の長さの総和は k になる。$k = 0$ なら何もしない。
    /// @param f `f(a, b)` と呼べる関数。この区間集合を変更してはならない
    /// @pre $k \ge 0$
    /// @complexity 併合で消える区間の個数を $m$ として $O(\log q + m)$
    template <class F>
    requires std::invocable<F &, T, T>
    void fill(T x, T k, F f) {
        assert(T() <= k);
        if (k == T()) return;
        auto it = intervals.upper_bound(x);
        // cur は追加する値の直前で終わる管理区間。x の直前で終わる区間が無ければ空の [x, x) を作る
        auto cur = it;
        if (it != intervals.begin() && x <= std::prev(it)->second) --cur;
        else cur = intervals.emplace_hint(it, x, x);
        while (k > T()) {
            auto nx = std::next(cur);
            T a = cur->second;
            T b = nx == intervals.end() ? a + k : std::min(a + k, nx->first);
            f(a, b);
            len += b - a;
            k -= b - a;
            cur->second = b;
            if (nx != intervals.end() && b == nx->first) {
                cur->second = nx->second;
                intervals.erase(nx);
            }
        }
    }

    /// @brief $[l, r)$ を削除する。管理区間の一部だけにかかる場合は残りを分割して残す
    /// @pre $l \le r$
    /// @complexity 消える区間の個数を $k$ として $O(\log q + k)$
    void erase(T l, T r) {
        erase(l, r, [](T, T) {});
    }

    /// @brief $[l, r)$ を削除し、削除された部分区間 $[a, b)$ ごとに `f(a, b)` を呼ぶ
    /// @details `f` は $[l, r)$ のうち削除前に覆われていた極大な部分区間について、左から順に呼ばれる。
    /// @param f `f(a, b)` と呼べる関数。この区間集合を変更してはならない
    /// @pre $l \le r$
    /// @complexity 消える区間の個数を $k$ として $O(\log q + k)$
    template <class F>
    requires std::invocable<F &, T, T>
    void erase(T l, T r, F f) {
        assert(l <= r);
        if (l == r) return;
        auto it = intervals.upper_bound(l);
        if (it != intervals.begin()) {
            auto p = std::prev(it);
            if (l < p->second) {
                T pr = p->second;
                if (r < pr) {
                    f(l, r);
                    len -= r - l;
                    intervals.emplace_hint(it, r, pr);
                } else {
                    f(l, pr);
                    len -= pr - l;
                }
                if (p->first == l) intervals.erase(p);
                else p->second = l;
                if (r < pr) return;
            }
        }
        while (it != intervals.end() && it->first < r) {
            if (r < it->second) {
                T pr = it->second;
                f(it->first, r);
                len -= r - it->first;
                it = intervals.erase(it);
                intervals.emplace_hint(it, r, pr);
                return;
            }
            f(it->first, it->second);
            len -= it->second - it->first;
            it = intervals.erase(it);
        }
    }

    /// @brief 1 点 x を削除する
    /// @complexity $O(\log q)$
    void erase(T x) { erase(x, x + 1); }

  private:
    std::map<T, T> intervals;
    T len;

    // x を含む管理区間。無ければ end()
    const_iterator find(T x) const {
        auto it = lower_bound(x);
        return it != intervals.end() && it->first <= x ? it : intervals.end();
    }
};
