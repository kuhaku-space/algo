#pragma once
#include <cassert>
#include <cstdint>
#include <vector>

/// @brief 第1種・第2種スターリング数 mod 小さい素数 p を、n, k が巨大（~1e18）でも求める
/// @details $(x)_n\equiv(x^p-x)^q(x)_r\pmod p$ と、
/// その双対にあたる基底展開の周期性を利用する。
struct StirlingSmallPLargeN {
    /// @brief 法pに対する計算テーブルを構築する
    /// @param _p 小さい素数
    /// @complexity 時間・空間ともに $O(p^2)$
    explicit StirlingSmallPLargeN(unsigned _p) : p(_p), fact(_p), finv(_p), s1_rows(_p), s2_rows(_p) {
        assert(p >= 2);
        fact[0] = 1;
        for (unsigned i = 1; i < p; ++i) fact[i] = (unsigned)((std::uint64_t)fact[i - 1] * i % p);
        finv[p - 1] = mod_pow(fact[p - 1], p - 2);
        for (unsigned i = p - 1; i >= 1; --i) finv[i - 1] = (unsigned)((std::uint64_t)finv[i] * i % p);

        // s(i,j) = s(i-1,j-1) - (i-1) s(i-1,j)
        s1_rows[0] = {1};
        for (unsigned i = 1; i < p; ++i) {
            s1_rows[i].assign(i + 1, 0);
            for (unsigned j = 0; j <= i; ++j) {
                std::uint64_t v = 0;
                if (j > 0) v += s1_rows[i - 1][j - 1];
                if (j < i) v += (std::uint64_t)(p - (i - 1) % p) % p * s1_rows[i - 1][j] % p;
                s1_rows[i][j] = (unsigned)(v % p);
            }
        }

        // S(i,j) = S(i-1,j-1) + j S(i-1,j)
        s2_rows[0] = {1};
        for (unsigned i = 1; i < p; ++i) {
            s2_rows[i].assign(i + 1, 0);
            for (unsigned j = 0; j <= i; ++j) {
                std::uint64_t v = 0;
                if (j > 0) v += s2_rows[i - 1][j - 1];
                if (j < i) v += (std::uint64_t)j * s2_rows[i - 1][j] % p;
                s2_rows[i][j] = (unsigned)(v % p);
            }
        }
    }

    /// @brief 符号付き第1種スターリング数 $s(n,k)\bmod p$ を返す
    /// @param n 行番号。0以上
    /// @param k 列番号。範囲外では0を返す
    /// @complexity $O(\log_p n)$
    unsigned stirling1(std::int64_t n, std::int64_t k) const {
        if (k < 0 || k > n) return 0;
        std::int64_t i = n / (std::int64_t)p;
        std::int64_t j = n % (std::int64_t)p;
        if (i > k) return 0;
        std::int64_t d = (std::int64_t)p - 1;
        std::int64_t a = (k - i) / d;
        std::int64_t b = (k - i) % d;
        if (b == 0 && j > 0) {
            b += d;
            a -= 1;
        }
        if (a < 0 || i < a || b > j) return 0;
        unsigned x = binom_lucas(i, a);
        unsigned y = s1_rows[(std::size_t)j][(std::size_t)b];
        unsigned res = (unsigned)((std::uint64_t)x * y % p);
        if ((i + a) % 2 != 0 && res) res = p - res;
        return res;
    }

    /// @brief 第2種スターリング数 $S(n,k)\bmod p$ を返す
    /// @param n 行番号。0以上
    /// @param k 列番号。範囲外では0を返す
    /// @complexity $O(\log_p n)$
    unsigned stirling2(std::int64_t n, std::int64_t k) const {
        if (k < 0 || k > n) return 0;
        if (n < (std::int64_t)p) return s2_rows[(std::size_t)n][(std::size_t)k];
        std::int64_t i = k / (std::int64_t)p;
        std::int64_t j = k % (std::int64_t)p;
        if (n < i) return 0;
        std::int64_t d = (std::int64_t)p - 1;
        std::int64_t a = (n - i) / d;
        std::int64_t b = (n - i) - d * a;
        if (b == 0) {
            b += d;
            a -= 1;
        }
        if (a < 0 || j > b) return 0;
        if (b < d) return (unsigned)((std::uint64_t)binom_lucas(a, i) * s2_rows[(std::size_t)b][(std::size_t)j] % p);
        if (j == 0) return binom_lucas(a, i - 1);
        return (unsigned)((std::uint64_t)binom_lucas(a, i) * s2_rows[(std::size_t)d][(std::size_t)j] % p);
    }

  private:
    unsigned p;
    std::vector<unsigned> fact, finv;
    std::vector<std::vector<unsigned>> s1_rows, s2_rows;

    unsigned mod_pow(unsigned base, unsigned exp) const {
        std::uint64_t res = 1, b = base % p;
        while (exp) {
            if (exp & 1) res = res * b % p;
            b = b * b % p;
            exp >>= 1;
        }
        return (unsigned)res;
    }

    // 0 <= n,k < p の範囲での C(n,k) mod p
    unsigned binom_small(unsigned n, unsigned k) const {
        if (k > n) return 0;
        return (unsigned)((std::uint64_t)fact[n] * finv[k] % p * finv[n - k] % p);
    }

    // Lucas の定理による C(n,k) mod p（n,k は巨大でもよい）
    unsigned binom_lucas(std::int64_t n, std::int64_t k) const {
        if (k < 0 || k > n) return 0;
        std::uint64_t res = 1;
        while (k > 0) {
            unsigned ni = (unsigned)(n % p), ki = (unsigned)(k % p);
            if (ki > ni) return 0;
            res = res * binom_small(ni, ki) % p;
            n /= p;
            k /= p;
        }
        return (unsigned)res;
    }
};
