#pragma once
#include <cmath>
#include <cstdint>
#include <functional>
#include <utility>
#include <vector>

namespace internal {

// 固定除数 p に対する floor(a / p) を、事前計算した M = floor(2^64 / p) で
// 乗算に置き換えて求める（Barrett 風）。a, p は非負で a < 2^63、p >= 2。
// M = floor(2^64/p) >= 2^64/p - 1 より q は真値か真値-1 なので補正は 1 回で十分。
inline long long fast_div(long long a, long long p, std::uint64_t M) {
    std::uint64_t q = (std::uint64_t)(((__uint128_t)M * (std::uint64_t)a) >> 64);
    if ((long long)(a - (long long)q * p) >= p) ++q;
    return (long long)q;
}

}  // namespace internal

/// @brief $f(p)$ の素数項 $\mathrm{coef} \cdot p^{\mathrm{pw}}$ を表す
///
/// $\mathrm{prefix}(x) = \sum_{i=1}^{x} i^{\mathrm{pw}}$（$\mathrm{pw}$ 乗和の閉じた式）を渡す。
/// @complexity 項の記述で実行時計算量はない
template <class T>
struct Min25Term {
    /// @brief この項の係数
    /// @complexity $O(1)$
    T coef;

    /// @brief 素数 $p$ の指数
    /// @complexity $O(1)$
    int pw;

    /// @brief $1$ から $x$ までの $\mathrm{pw}$ 乗和を返す関数
    /// @complexity 呼び出し側が与える関数に依存
    std::function<T(long long)> prefix;
};

/// @brief Min_25 篩：乗法的関数の累積和を計算する
///
/// 素数 $p$ での値 $f(p)$ が $p$ の多項式 $\sum \mathrm{coef} \cdot p^{\mathrm{pw}}$ で表せる
/// 乗法的関数 $f$ について、$S(N) = \sum_{i=1}^{N} f(i)$ を求める。素数冪での値 $f(p^e)$ は
/// `fpe` で与える。
/// @tparam T 値の型（modint 等）
/// @tparam Fpe `(long long p, int e, long long pe) -> T`。`pe` $= p^e$ で $f(p^e)$ を返す。
/// @complexity 構築は $O(N^{3/4}/\log N)$。`sum` は再帰で、理論上の上界は $O(N^{1-\epsilon})$ だが
/// $N \le 10^{13}$ 程度では構築と同程度（実測で $N^{3/4}/\log N$ に比例）
template <class T, class Fpe>
struct Min25Sieve {
    /// @brief 上限 `n`、素数項 `terms`、素数冪関数 `fpe` から構築する
    /// @complexity $O(N^{3/4}/\log N)$
    Min25Sieve(long long n, std::vector<Min25Term<T>> terms, Fpe fpe) : N(n), fpe(std::move(fpe)) { build(terms); }

    /// @brief $S(N) = \sum_{i=1}^{N} f(i)$
    /// @complexity $O(N^{1-\epsilon})$。$N \le 10^{13}$ 程度では実用上 $O(N^{3/4}/\log N)$ と同程度
    T sum() { return N <= 0 ? T(0) : N == 1 ? T(1) : T(1) + rec(N, 1, 0); }

    /// @brief $\sum_{p \le N} f(p)$（$p$ は素数）
    /// @complexity $O(1)$（構築時に計算済み）
    T prime_sum() const { return N < 2 ? T(0) : large[1]; }

  private:
    long long N, sq = 0;
    std::vector<long long> primes;
    std::vector<std::uint64_t> inv_p;  // inv_p[k] = ⌊2^64 / primes[k]⌋（Barrett 用）
    std::vector<T> fp1, fp2;           // fp1[k]=f(primes[k])、fp2[k]=f(primes[k]^2)（再帰のホットパス用）
    // psum[k] = Σ_{l<=k} f(primes[l])、
    // tail[k] = Σ_{l<k} (f(p_l^2) - f(p_l)·psum[l])（p^3 > n の区間で葉の定数部をまとめて足す）
    std::vector<T> psum, tail;
    // small[v] = Σ_{p<=v} f(p)（v <= sq）、large[i] = Σ_{p<=N/i} f(p)
    std::vector<T> small, large;
    Fpe fpe;

    // x = ⌊N/d⌋ における Σ_{p<=x} f(p)。x > sq なら d <= sq なので large[d] を読む（除算不要）
    T prime_sum_at(long long x, long long d) const { return x <= sq ? small[x] : large[d]; }

    void build(std::vector<Min25Term<T>> &terms) {
        sq = (long long)std::sqrt((long double)N);
        while (sq > 0 && sq * sq > N) --sq;
        while ((sq + 1) * (sq + 1) <= N) ++sq;

        std::vector<bool> composite(sq + 1, false);
        for (long long i = 2; i <= sq; ++i) {
            if (composite[i]) continue;
            primes.emplace_back(i);
            for (long long j = i * i; j <= sq; j += i) composite[j] = true;
        }
        const std::size_t np = primes.size();
        inv_p.resize(np);
        fp1.resize(np);
        fp2.resize(np);
        for (std::size_t k = 0; k < np; ++k) {
            const long long p = primes[k];
            inv_p[k] = (std::uint64_t)((__uint128_t(1) << 64) / (std::uint64_t)p);
            fp1[k] = fpe(p, 1, p);
            fp2[k] = fpe(p, 2, p * p);
        }

        std::vector<long long> quot(sq + 1);
        for (long long i = 1; i <= sq; ++i) quot[i] = N / i;

        // pw == 0 の項は素数の個数 π(x) の定数倍なので、係数を合算して整数で篩う（剰余演算を省く）。
        // 小さい値側は π(v) <= v <= sq < 2^32 なので 32 bit で持ち、帯域を節約する。
        T coef0(0);
        std::vector<const Min25Term<T> *> tv;  // pw >= 1 の項
        for (const auto &term : terms) {
            if (term.pw == 0) coef0 += term.coef;
            else tv.push_back(&term);
        }
        const int m = (int)tv.size();
        std::vector<std::uint32_t> cs(sq + 1);
        std::vector<long long> cl(sq + 1);
        for (long long v = 1; v <= sq; ++v) cs[v] = (std::uint32_t)(v - 1);
        for (long long i = 1; i <= sq; ++i) cl[i] = quot[i] - 1;
        // pw >= 1 の項は項ごとに別配列で持つ（各ループが単純な 1 配列の更新になりベクトル化しやすい）。
        // gs[t][v] = Σ_{i<=v} i^pw、gl[t][i] = Σ_{i'<=N/i} i'^pw（合成数を篩い落とすと素数のみの和になる）
        std::vector<std::vector<T>> gs(m, std::vector<T>(sq + 1)), gl(m, std::vector<T>(sq + 1));
        for (int t = 0; t < m; ++t) {
            for (long long v = 1; v <= sq; ++v) gs[t][v] = tv[t]->prefix(v) - T(1);
            for (long long i = 1; i <= sq; ++i) gl[t][i] = tv[t]->prefix(quot[i]) - T(1);
        }

        // idx[i] = ⌊N/(i*p)⌋（i*p > sq の i について）。項が 2 つ以上のとき全項で共有する。
        std::vector<std::uint32_t> idx(m == 1 ? 0 : sq + 1);
        std::vector<T> pk(m);
        for (std::size_t k = 0; k < np; ++k) {
            const long long p = primes[k];
            const long long p2 = p * p;
            if (p2 > N) break;
            const long long lim = std::min(N / p2, sq);  // 値 N/i >= p^2 となる i の上限
            const long long c0 = (long long)k;           // 素数 < p の個数
            for (int t = 0; t < m; ++t) {
                T v = T(1);
                for (int e = 0; e < tv[t]->pw; ++e) v *= T(p);
                pk[t] = v;
            }
            // 大きい値側（N/i > sq になりうる）を i 昇順 = 値 降順 で更新。
            // i*p <= sq なら ⌊N/(i*p)⌋ は gl[i*p] にあり除算が要らない（i*p > i なので未更新の値を読む）。
            // i*p > sq なら ⌊N/(i*p)⌋ <= sq で、小さい値側（この素数ではまだ未更新）を読む。
            // ps = gs[t][p-1] は素数 < p の p^pw 和。
            const long long mid = std::min(lim, sq / p);
            const std::uint64_t M = inv_p[k];
            for (long long i = 1; i <= mid; ++i) cl[i] -= cl[i * p] - c0;
            for (int t = 0; t < m; ++t) {
                T *l = gl[t].data();
                const T c = pk[t], ps = gs[t][p - 1];
                for (long long i = 1; i <= mid; ++i) l[i] -= c * (l[i * p] - ps);
            }
            if (m == 1) {
                // 典型（π(x) と素数の pw 乗和）は項が 1 つなので、商・個数・項の更新を 1 ループにまとめる
                T *l = gl[0].data();
                const T *sm = gs[0].data();
                const T c = pk[0], ps = sm[p - 1];
                for (long long i = mid + 1; i <= lim; ++i) {
                    const long long q = internal::fast_div(quot[i], p, M);
                    cl[i] -= (long long)cs[q] - c0;
                    l[i] -= c * (sm[q] - ps);
                }
            } else {
                for (long long i = mid + 1; i <= lim; ++i) {
                    const long long q = internal::fast_div(quot[i], p, M);
                    idx[i] = (std::uint32_t)q;
                    cl[i] -= (long long)cs[q] - c0;
                }
                for (int t = 0; t < m; ++t) {
                    T *l = gl[t].data();
                    const T *sm = gs[t].data();
                    const T c = pk[t], ps = sm[p - 1];
                    for (long long i = mid + 1; i <= lim; ++i) l[i] -= c * (sm[idx[i]] - ps);
                }
            }
            // 小さい値側。⌊v/p⌋ = q が等しい v は差分も等しいので、q ごとにまとめて引く。
            // q < v なので gs[q] はこの素数での更新前の値のまま読める。
            for (long long q = sq / p; q >= p; --q) {
                const std::uint32_t d = cs[q] - (std::uint32_t)c0;
                const long long hi = std::min(sq, q * p + p - 1);
                for (long long v = q * p; v <= hi; ++v) cs[v] -= d;
            }
            for (int t = 0; t < m; ++t) {
                T *sm = gs[t].data();
                const T c = pk[t], ps = sm[p - 1];
                for (long long q = sq / p; q >= p; --q) {
                    const T d = c * (sm[q] - ps);
                    const long long hi = std::min(sq, q * p + p - 1);
                    for (long long v = q * p; v <= hi; ++v) sm[v] -= d;
                }
            }
        }

        small.assign(sq + 1, T(0));
        large.assign(sq + 1, T(0));
        for (long long v = 1; v <= sq; ++v) small[v] = coef0 * T((long long)cs[v]);
        for (long long i = 1; i <= sq; ++i) large[i] = coef0 * T(cl[i]);
        for (int t = 0; t < m; ++t) {
            const T c = tv[t]->coef;
            for (long long v = 1; v <= sq; ++v) small[v] += c * gs[t][v];
            for (long long i = 1; i <= sq; ++i) large[i] += c * gl[t][i];
        }

        psum.resize(np);
        tail.assign(np + 1, T(0));
        for (std::size_t k = 0; k < np; ++k) {
            psum[k] = small[primes[k]];
            tail[k + 1] = tail[k] + fp2[k] - fp1[k] * psum[k];
        }
    }

    // n = ⌊N/d⌋ 以下で最小素因数が primes[j] 以上の合成数・素数についての f の和（i=1 は含めない）。
    // 素数 p ごとの寄与は f(p^e)·(より大きい素因数からなる部分) ＋ f(p^{e+1})。
    // p^3 > n となる p（呼び出しの大半）は e=1 だけで子が葉（素数のみ）になるので、
    // 寄与 f(p)·(prime_sum(n/p) - psum[k]) + f(p^2) の定数部を tail の差でまとめて足し、
    // ループには f(p)·prime_sum(n/p) だけを残す。
    T rec(long long n, long long d, int j) {
        const int sz = (int)primes.size();
        // i が素数（primes[j] <= p <= n）の寄与
        T res = prime_sum_at(n, d) - (j == 0 ? T(0) : psum[j - 1]);
        int k = j;
        // p^3 <= n の区間：一般の処理（指数ループと、子が葉でなければ再帰）
        for (; k < sz; ++k) {
            const long long p = primes[k];
            const std::uint64_t M = inv_p[k];
            const long long np = internal::fast_div(n, p, M);  // n/p。pe*p<=n は pe<=np と同値
            if (p * p > np) break;                             // p^3 > n
            // 子 rec(nq, k+1) が葉になる閾値。次の素数が無ければ常にインライン（nq < n+1）。
            const long long next2 = (k + 1 < sz) ? primes[k + 1] * primes[k + 1] : n + 1;
            long long pe = p;   // p^e
            long long nq = np;  // n/p^e（e=1 で n/p）
            T fe = fp1[k];      // f(p)（事前計算）。持ち回して fpe 呼び出しを減らす
            const T ps = psum[k];
            for (int e = 1;; ++e) {
                const long long pe1 = pe * p;                          // p^{e+1}（pe <= np より n 以下）
                const T fe1 = (e == 1) ? fp2[k] : fpe(p, e + 1, pe1);  // f(p^{e+1})
                // nq >= next2 のときだけ非葉なので再帰、それ以外は葉をインライン。
                const T sub = (nq >= next2) ? rec(nq, d * pe, k + 1) : prime_sum_at(nq, d * pe) - ps;
                res += fe * sub + fe1;
                if (pe1 > np) break;  // 次の指数 e+1 は p^{e+2} > n となり打ち切り
                pe = pe1, fe = fe1;
                nq = internal::fast_div(nq, p, M);  // n/p^{e+1}
            }
        }
        // p^2 <= n < p^3 の区間。n/p は k について単調減少なので、large を読む区間と small を読む区間に分ける。
        const int kb = k;
        T acc(0);
        for (; k < sz; ++k) {
            const long long p = primes[k];
            const long long np = internal::fast_div(n, p, inv_p[k]);
            if (np <= sq) break;  // p <= sq < np なので p^2 <= n は成り立っている
            acc += fp1[k] * large[d * p];
        }
        for (; k < sz; ++k) {
            const long long p = primes[k];
            const long long np = internal::fast_div(n, p, inv_p[k]);
            if (p > np) break;  // p^2 > n
            acc += fp1[k] * small[np];
        }
        return res + acc + tail[k] - tail[kb];
    }
};

/// @brief Min_25 篩で $S(N) = \sum_{i=1}^{N} f(i)$ を計算する（型推論用ヘルパ）
/// @complexity 構築 $O(N^{3/4}/\log N)$ と `sum` $O(N^{1-\epsilon})$ の和
template <class T, class Fpe>
T min25_sum(long long n, std::vector<Min25Term<T>> terms, Fpe fpe) {
    return Min25Sieve<T, Fpe>(n, std::move(terms), std::move(fpe)).sum();
}

/// @brief $n$ 以下の素数の個数 $\pi(n)$ を返す
/// @complexity $O(n^{3/4}/\log n)$
std::int64_t prime_counting(std::int64_t n) {
    if (n < 2) return 0;
    auto fpe = [](long long, int, long long) { return std::int64_t(0); };
    return Min25Sieve<std::int64_t, decltype(fpe)>(n, {Min25Term<std::int64_t>{1, 0, nullptr}}, fpe).prime_sum();
}
