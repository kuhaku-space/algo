#pragma once
#include <algorithm>
#include <bit>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>
#include "algebra/monoid.hpp"
#include "internal/internal_element_reference.hpp"

/// @file
/// @brief 領域木 (RangeTree)
/// @details `build` 前に登録した点だけを持ち、点更新と矩形積を $O(\log^2 n)$ で処理する。
/// @note `M::op` は可換であること（矩形内の点を $x$・$y$ の順に並べずに掛け合わせる）。
/// @note 非 const の `operator()(x, y)` は `Reference` プロキシを返し、`rt(x, y) = v`・`rt(x, y) += v`・
///       `chmax(rt(x, y), v)` と書ける。`+=` は `set(x, y, get(x, y) + v)` と同じで、`M::op` ではなく値の型の `+`
///       を使う。
/// @note 書き込みは登録点に限る（未登録点への書き込みは `assert` で落ちる）。読み出しは未登録点なら単位元を返す。
/// @code
/// #include <iostream>
/// #include "data_structure/range_tree.hpp"
///
/// int main() {
///     RangeTree<monoid::Add<long long>> rt;
///     rt.add(1, 2);
///     rt.add(3, 4);
///     rt.build();
///     rt(1, 2) += 5;
///     rt(3, 4) = 7;
///     rt(1, 2) += 1;
///     std::cout << rt.prod(0, 0, 2, 5) << '\n';  // 6
///     std::cout << rt.prod(0, 0, 5, 5) << '\n';  // 13
/// }
/// @endcode

/// @brief 領域木
/// @tparam M 可換モノイド
/// @tparam T 座標の型
// x 順の木の各ノードが持つ点を y 順に並べた列を、段ごとに 1 本の配列にまとめる。子での位置は rank で求めるので
// （fractional cascading）、y の二分探索は根で 1 回だけ行う。
template <monoid_type M, class T = int>
struct RangeTree {
  private:
    using point_type = std::pair<T, T>;
    using value_type = typename M::value_type;
    using VT = value_type;

  public:
    /// @brief 座標(x,y)の要素として振る舞うproxy。値への変換・代入・`+=`・`chmax` / `chmin` ができる
    /// @complexity 各操作は $O(\log^2 n)$（値の読み出しだけなら $O(\log n)$）
    using Reference = internal::ElementReference<RangeTree, VT, T, T>;

    /// @brief 空の領域木を構築する
    /// @complexity $O(1)$
    RangeTree() = default;

    /// @brief build前に使用する座標を登録する
    /// @complexity 償却 $O(1)$
    void add(T x, T y) { pts.emplace_back(x, y); }

    /// @brief 登録した座標から領域木を構築する
    /// @complexity 登録点数を $n$ として時間・空間ともに $O(n\log n)$
    void build() {
        std::sort(pts.begin(), pts.end());
        pts.erase(std::unique(pts.begin(), pts.end()), pts.end());
        n = pts.size();
        log = std::countr_zero(std::bit_ceil(unsigned(std::max(n, 1))));
        xs.resize(n);
        for (int i = 0; i < n; ++i) xs[i] = pts[i].first;

        // 根の列: 葉番号を (y, 葉番号) の順に並べる。葉番号は (x, y) 順なので (y, x) 順と同じ。
        std::vector<int> ord(n), nxt(n);
        {
            std::vector<std::pair<T, int>> yi(n);
            for (int i = 0; i < n; ++i) yi[i] = {pts[i].second, i};
            std::sort(yi.begin(), yi.end());
            ys.resize(n);
            pos.resize(n);
            for (int p = 0; p < n; ++p) ys[p] = yi[p].first, ord[p] = yi[p].second, pos[ord[p]] = p;
        }
        // 段 d のノードは葉 [a, a + 2^(log-d)) を持ち、その点は段 d の列の位置 [a, min(a + 2^(log-d), n)) に並ぶ。
        // 左の子へ行く点にビットを立て、各ノード内で安定に分配して次の段の列を作る。
        words = (n >> 5) + 1;
        lefts.assign(std::size_t(words) * log, LeftWord{});
        for (int d = 0; d < log; ++d) {
            int w = 1 << (log - d), h = w >> 1;
            LeftWord *lw = lefts.data() + std::size_t(words) * d;
            for (int a = 0; a < n; a += w) {
                int b = std::min(a + w, n), wl = a, wr = a + h;
                for (int p = a; p < b; ++p) {
                    if (ord[p] & h) nxt[wr++] = ord[p];
                    else lw[p >> 5].bits |= 1u << (p & 31), nxt[wl++] = ord[p];
                }
            }
            for (int k = 1; k < words; ++k) lw[k].sum = lw[k - 1].sum + std::popcount(lw[k - 1].bits);
            std::swap(ord, nxt);
        }
        offs.assign(1, 0);
        for (int j = 0; j <= log / LB; ++j) offs.push_back(offs.back() + ((n + (1 << (LB * j)) - 1) >> (LB * j)));
        data.assign(offs.back() * (log + 1), M::id());
    }

    /// @brief 登録点の値を設定する
    /// @complexity $O(\log^2 n)$
    void set(T x, T y, value_type val) {
        int i = index(x, y);
        assert(i != -1);
        int p = pos[i];
        for (int d = 0; d < log; ++d) {
            int h = 1 << (log - d - 1), a = i & ~(2 * h - 1);
            node_set(d, a, std::min(2 * h, n - a), p - a, val);
            // 先頭の a 個はどのノードでも半数が左の子へ行くので、位置 a までの左の個数は a / 2
            int zp = rank0(d, p) - a / 2;
            p = i & h ? a + h + (p - a) - zp : a + zp;
        }
        data[offs.back() * log + i] = std::move(val);
    }

    /// @brief 登録点(x,y)を参照・代入できるproxyを返す
    /// @complexity $O(1)$
    Reference operator()(T x, T y) { return Reference(*this, x, y); }

    /// @brief 点(x,y)の値を返し、未登録なら単位元を返す
    /// @complexity $O(\log n)$
    value_type operator()(T x, T y) const { return get(x, y); }

    /// @brief 半開矩形 $[x_l,x_r)\times[y_l,y_r)$ のモノイド積を返す
    /// @complexity $O(\log^2 n)$
    value_type prod(T xl, T yl, T xr, T yr) const {
        int l = std::lower_bound(xs.begin(), xs.end(), xl) - xs.begin();
        int r = std::lower_bound(xs.begin(), xs.end(), xr) - xs.begin();
        int pl = std::lower_bound(ys.begin(), ys.end(), yl) - ys.begin();
        int pr = std::lower_bound(ys.begin(), ys.end(), yr) - ys.begin();
        if (l >= r || pl >= pr) return M::id();
        return prod(0, 0, pl, pr, l, r);
    }

    /// @brief 登録点の値を返し、未登録なら単位元を返す
    /// @complexity $O(\log n)$
    value_type get(T x, T y) const {
        int i = index(x, y);
        return i != -1 ? data[offs.back() * log + i] : M::id();
    }

  private:
    int n = 0, log = 0;
    std::vector<point_type> pts;
    std::vector<T> xs, ys;
    // pos[i]: 葉 i の根の列での位置
    std::vector<int> pos;
    // 段 d の列の位置 p の点が左の子へ行くかを、ビット列と累積和を 32 個ずつ組にして持つ（rank でキャッシュミスを 1
    // 回にする）
    struct LeftWord {
        std::uint32_t sum = 0, bits = 0;
    };
    int words = 0;
    std::vector<LeftWord> lefts;
    // 各ノードは、自分の列を葉とする B 分木を持つ（親は子 B 個の積）。B 個の子を 1
    // キャッシュラインに収め、更新・積で触る ラインを減らす。段 d の木の高さ j の層は data[offs.back() * d + offs[j],
    // ...) に、全ノードの分を並べて置く。 葉 [a, a + 2^(log-d)) のノードの層 j は a / B^j から始まり、B^j
    // が葉の数以下の層までを持つ。
    static constexpr int B = std::bit_floor(std::max<std::size_t>(2, 64 / sizeof(VT)));
    static constexpr int LB = std::countr_zero(unsigned(B));
    std::vector<std::size_t> offs;
    std::vector<VT> data;

    int index(T x, T y) const {
        int i = std::lower_bound(pts.begin(), pts.end(), point_type{x, y}) - pts.begin();
        return i < n && pts[i] == point_type{x, y} ? i : -1;
    }

    // 段 d の列の位置 [0, k) で左の子へ行く点の数
    int rank0(int d, int k) const {
        const LeftWord &lw = lefts[std::size_t(words) * d + (k >> 5)];
        return lw.sum + std::popcount(lw.bits & ((1u << (k & 31)) - 1));
    }

    VT fold(const VT *v, int l, int r) const {
        VT res = M::id();
        for (int k = l; k < r; ++k) res = M::op(res, v[k]);
        return res;
    }

    // 段 d の葉 [a, a + len) のノードの、列の局所位置 p の値を val にする
    void node_set(int d, int a, int len, int p, const VT &val) {
        VT *base = data.data() + offs.back() * d;
        VT *v = base + a;
        v[p] = val;
        for (int j = 1, top = (log - d) / LB; j <= top; ++j) {
            VT *u = base + offs[j] + (a >> (LB * j));
            int q = p >> LB, lo = q << LB;
            u[q] = fold(v, lo, std::min(lo + B, len));
            v = u, p = q, len = (len + B - 1) >> LB;
        }
    }

    // 段 d の葉 [a, a + w) のノードの、列の局所位置 [l, r) の積
    VT node_prod(int d, int a, int l, int r) const {
        const VT *base = data.data() + offs.back() * d;
        VT res = M::id();
        for (int j = 0, top = (log - d) / LB;; ++j) {
            const VT *v = base + offs[j] + (a >> (LB * j));
            int gl = (l + B - 1) >> LB, gr = r >> LB;
            if (j == top || gl >= gr) return M::op(res, fold(v, l, r));
            res = M::op(res, M::op(fold(v, l, gl << LB), fold(v, gr << LB, r)));
            l = gl, r = gr;
        }
    }

    // 段 d の葉 [a, a + 2^(log-d)) のノードで、列の位置 [pl, pr)（空でない）のうち葉 [l, r) にある点の積
    VT prod(int d, int a, int pl, int pr, int l, int r) const {
        int w = 1 << (log - d);
        if (l <= a && a + w <= r) return node_prod(d, a, pl - a, pr - a);
        int h = w >> 1, m = a + h;
        int zl = rank0(d, pl) - a / 2, zr = rank0(d, pr) - a / 2;
        VT res = M::id();
        if (l < m && zl < zr) res = prod(d + 1, a, a + zl, a + zr, l, r);
        if (m < r && pl - zl < pr - zr) res = M::op(res, prod(d + 1, m, m + (pl - a) - zl, m + (pr - a) - zr, l, r));
        return res;
    }
};
