#pragma once
#include <algorithm>
#include <vector>

/// @brief merge-sort tree
/// @details 根の整列済み列と、各段で「左の子から来た要素数」の累積だけを持つ（fractional cascading）。
///          根で 1 回二分探索した位置を子へ $O(1)$ で引き継ぐので、各クエリは $O(\log n)$ になる。
template <class T>
struct merge_sort_tree {
    /// @brief 空のmerge-sort treeを構築する
    /// @complexity $O(1)$
    merge_sort_tree() = default;

    /// @brief 列からmerge-sort treeを構築する
    /// @complexity 要素数を $n$ として時間・空間ともに $O(n\log n)$
    template <class U>
    explicit merge_sort_tree(const std::vector<U> &v) : _n(v.size()), _log(0) {
        while ((1 << _log) < _n) ++_log;
        std::vector<T> cur(v.begin(), v.end()), nxt(_n);
        from_left.assign(_log, std::vector<int>(_n + 1, 0));
        // 段 d の節点は幅 2^(_log - d) の区間。深い段から順に左右の子の列を併合する
        for (int d = _log - 1; d >= 0; --d) {
            const int w = 1 << (_log - d);
            auto &c = from_left[d];
            for (int s = 0; s < _n; s += w) {
                int i = s, j = std::min(_n, s + w / 2), k = s;
                const int im = j, jm = std::min(_n, s + w);
                while (k < jm) {
                    const bool left = j == jm || (i < im && !(cur[j] < cur[i]));
                    c[k + 1] = c[k] + left;
                    nxt[k++] = left ? cur[i++] : cur[j++];
                }
            }
            std::swap(cur, nxt);
        }
        sorted = std::move(cur);
    }

    /// count i s.t. `(0 <= i < r) && v[i] == x`
    /// @complexity $O(\log n)$
    int rank(int r, T x) const { return rank(0, r, x); }

    /// count i s.t. `(l <= i < r) && v[i] == x`
    /// @complexity $O(\log n)$
    int rank(int l, int r, T x) const {
        const int lo = std::lower_bound(sorted.begin(), sorted.end(), x) - sorted.begin();
        const int hi = std::upper_bound(sorted.begin() + lo, sorted.end(), x) - sorted.begin();
        return count(l, r, lo, hi);
    }

    /// count i s.t. `(l <= i < r) && (v[i] < upper)`
    /// @complexity $O(\log n)$
    int range_freq(int l, int r, T upper) const {
        return count(l, r, 0, std::lower_bound(sorted.begin(), sorted.end(), upper) - sorted.begin());
    }

    /// count i s.t. `(l <= i < r) && (lower <= v[i] < upper)`
    /// @complexity $O(\log n)$
    int range_freq(int l, int r, T lower, T upper) const { return range_freq(l, r, upper) - range_freq(l, r, lower); }

  private:
    int _n = 0, _log = 0;
    std::vector<T> sorted;
    // from_left[d][i]: 段 d で、整列後の位置 i より前にあって左の子から来た要素の数（段全体の累積）
    std::vector<std::vector<int>> from_left;

    // 位置 [l, r) のうち、根の整列済み列で位置 [lo, hi) に入る要素の数。
    // 右端 r と左端 l の 2 本の経路を同じループで下り、メモリアクセスを重ねる。
    int count(int l, int r, int lo, int hi) const {
        struct State {
            int s, lo, hi, res;
            bool done;
        };
        State a{0, lo, hi, 0, false}, b{0, lo, hi, 0, false};
        auto step = [&](State &st, int e, int d) {
            if (st.done) return;
            if (st.lo == st.hi || e <= st.s) {
                st.done = true;
                return;
            }
            const int w = 1 << (_log - d);
            if (e >= st.s + w || e >= _n) {
                st.res += st.hi - st.lo, st.done = true;
                return;
            }
            // 節点の先頭 p 個のうち左の子から来たものが、左の子での先頭の個数になる
            const int *c = from_left[d].data() + st.s;
            const int base = c[0], ll = c[st.lo] - base, lh = c[st.hi] - base, mid = st.s + w / 2;
            if (e <= mid) {
                st.lo = ll, st.hi = lh;
            } else {
                st.res += lh - ll, st.lo -= ll, st.hi -= lh, st.s = mid;
            }
        };
        for (int d = 0; !(a.done && b.done); ++d) step(a, r, d), step(b, l, d);
        return a.res - b.res;
    }
};
