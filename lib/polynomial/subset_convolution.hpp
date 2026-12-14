#pragma once
#include <algorithm>
#include <bit>
#include <vector>

/// @brief 部分集合畳み込み $c[S]=\sum_{T\subseteq S}a[T]b[S\setminus T]$ を求める
/// @param a 1つ目の集合関数
/// @param b 2つ目の集合関数
/// @return 部分集合畳み込み。入力長を含む最小の2の冪まで0で補われる
/// @complexity 出力長を $N=2^n$ として $O(n^2N)$
template <class T>
std::vector<T> subset_convolution(const std::vector<T> &a, const std::vector<T> &b) {
    const int n = std::bit_ceil(std::max(a.size(), b.size()));
    const int k = std::countr_zero<unsigned>(n), w = k + 1;
    // f[i * w + j] は |T| = j の T ⊆ i についての和（ランク付きゼータ変換）。
    // i の部分集合しか足さないので j <= popcount(i) の成分だけが非零になる。
    std::vector<T> f(n * w, T()), g(n * w, T());
    for (int i = 0; i < (int)a.size(); ++i) f[i * w + std::popcount((unsigned)i)] = a[i];
    for (int i = 0; i < (int)b.size(); ++i) g[i * w + std::popcount((unsigned)i)] = b[i];
    for (int p = 1; p < n; p <<= 1) {
        for (int i = 0; i < n; ++i) {
            if (i & p) continue;
            const int c = std::popcount((unsigned)i);
            T *fs = &f[i * w], *fd = &f[(i | p) * w], *gs = &g[i * w], *gd = &g[(i | p) * w];
            for (int j = 0; j <= c; ++j) fd[j] += fs[j], gd[j] += gs[j];
        }
    }
    // 各点の積。最後に読むのは h[S][|S|] だけで、メビウス変換は上位集合へしか流れないので
    // h[i][r] は r >= popcount(i) の成分だけ求めればよい。結果は f に上書きする。
    std::vector<T> h(w);
    for (int i = 0; i < n; ++i) {
        const int c = std::popcount((unsigned)i);
        T *fi = &f[i * w], *gi = &g[i * w];
        for (int r = c; r <= k; ++r) {
            T sum = T();
            for (int q = std::max(0, r - c); q <= std::min(r, c); ++q) sum += fi[r - q] * gi[q];
            h[r] = sum;
        }
        for (int r = c; r <= k; ++r) fi[r] = h[r];
    }
    // ランク付きメビウス変換。行き先 i | p で必要なのは r >= popcount(i) + 1 の成分だけ。
    for (int p = 1; p < n; p <<= 1) {
        for (int i = 0; i < n; ++i) {
            if (i & p) continue;
            const int c = std::popcount((unsigned)i);
            T *fs = &f[i * w], *fd = &f[(i | p) * w];
            for (int j = c + 1; j <= k; ++j) fd[j] -= fs[j];
        }
    }
    std::vector<T> res(n);
    for (int i = 0; i < n; ++i) res[i] = f[i * w + std::popcount((unsigned)i)];
    return res;
}
