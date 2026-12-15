#pragma once
#include <algorithm>
#include <cassert>
#include <compare>
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>
#include "polynomial/convolution.hpp"

/// @brief 多倍長整数
/// @details 内部は基数 $\mathrm{BASE} = 10^6$ のリトルエンディアン配列で保持する。
///          各桁は $[0, \mathrm{BASE})$ の非負整数で、最上位桁（末尾）が $0$ となる
///          冗長表現を持たない（値 $0$ は `{0}` のみ）。符号は `sign` が表す
///          （負なら true）。ゼロは常に `sign == false` に正規化される。
/// @see https://qiita.com/square1001/items/1aa12e04934b6e749962
/// @see http://yamatyuu.net/computer/program/long/div/index.html
struct BigInt {
    /// 1 桁が表す基数。10 進 6 桁。
    /// @complexity コンパイル時定数で実行時計算量はない
    static constexpr int BASE = 1'000'000;
    /// BASE の 10 進桁数。入出力の整形に使う。
    /// @complexity コンパイル時定数で実行時計算量はない
    static constexpr int BASE_DIGITS = 6;
    /// 除数（または逆数を求める数）がこの桁数以下なら、Newton 法を使わず筆算の除算にする。
    /// @complexity コンパイル時定数で実行時計算量はない
    static constexpr int DIV_NAIVE_THRESHOLD = 64;
    /// 乗算で 2 素数 NTT（`convolution_ll2`）を使える、短い方の因数の最大桁数。
    /// 畳み込みの各係数は高々 $(\mathrm{BASE}-1)^2 \cdot \min(n, m)$ なので、これが
    /// $\mathrm{MOD1} \cdot \mathrm{MOD3}$（約 $3.5 \times 10^{17}$）未満となる $\min(n, m)$ の上限。
    /// これを超える巨大乗算のみ 3 素数版（`convolution_ll`）へ落とす。
    /// @complexity コンパイル時定数で実行時計算量はない
    static constexpr int MUL_2PRIME_MAX_LEN = 354659;
    /// 短い方の因数がこの桁数以下なら、乗算を NTT ではなく筆算で行う。
    /// @complexity コンパイル時定数で実行時計算量はない
    static constexpr int MUL_NAIVE_THRESHOLD = 160;

    /// @brief 0を構築する
    /// @complexity $O(1)$
    BigInt() : data(1, 0), sign(false) {}

    /// @brief 64bit整数から構築する
    /// @complexity 桁数を $n$ として $O(n)$
    explicit BigInt(std::int64_t x) : data(), sign(x < 0) {
        // INT64_MIN を -x で反転すると UB になるため、符号なしで絶対値を取る。
        std::uint64_t u = sign ? -(std::uint64_t)x : (std::uint64_t)x;
        do {
            data.emplace_back(int(u % BASE));
            u /= BASE;
        } while (u);
        normalize();
    }
    /// @brief 10進文字列から構築する
    /// @complexity 文字列長を $n$ として $O(n)$
    explicit BigInt(const std::string &s) : data(), sign(false) {
        int start = 0;
        if (!s.empty() && (s[0] == '-' || s[0] == '+')) {
            sign = (s[0] == '-');
            start = 1;
        }
        assert((int)s.size() > start && "BigInt: empty numeric string");
        // 下位 BASE_DIGITS 桁ずつまとめて 1 桁に詰める。
        for (int i = (int)s.size(); i > start; i -= BASE_DIGITS) {
            int from = std::max(start, i - BASE_DIGITS);
            int x = 0;
            for (int j = from; j < i; ++j) {
                assert('0' <= s[j] && s[j] <= '9' && "BigInt: non-digit character");
                x = x * 10 + (s[j] - '0');
            }
            data.emplace_back(x);
        }
        normalize();
    }
    /// @brief 基数BASEの桁列と符号から構築する
    /// @complexity 桁数を $n$ として $O(n)$
    explicit BigInt(const std::vector<int> &v, bool flag = false) : data(v), sign(flag) {
        if (data.empty()) data.emplace_back(0);
        carry();
        normalize();
    }

    /// @brief rhsを加算する
    /// @complexity 最大桁数を $n$ として $O(n)$
    BigInt &operator+=(const BigInt &rhs) {
        if (sign == rhs.sign) {
            add(data, rhs.data);
        } else if (abs_less_or_eq_data(data, rhs.data)) {
            // |this| <= |rhs| なので符号は rhs に従う。
            std::vector<int> t = rhs.data;
            sub(t, data);
            data = std::move(t);
            sign = rhs.sign;
        } else {
            sub(data, rhs.data);
        }
        normalize();
        return *this;
    }
    /// @brief rhsを減算する
    /// @complexity 最大桁数を $n$ として $O(n)$
    BigInt &operator-=(const BigInt &rhs) {
        // -rhs のコピーを作らないよう、符号を反転したものとして加算する
        if (sign != rhs.sign) {
            add(data, rhs.data);
        } else if (abs_less_or_eq_data(data, rhs.data)) {
            // |this| <= |rhs| なので符号は -rhs に従う。
            std::vector<int> t = rhs.data;
            sub(t, data);
            data = std::move(t);
            sign = !rhs.sign;
        } else {
            sub(data, rhs.data);
        }
        normalize();
        return *this;
    }

    /// @brief rhsを乗算する
    /// @complexity n桁の乗算時間を $M(n)$ として $O(M(n))$
    BigInt &operator*=(const BigInt &rhs) {
        sign ^= rhs.sign;
        mul(data, rhs.data);
        normalize();
        return *this;
    }
    /// @brief 64bit整数を乗算する
    /// @complexity $O(M(n))$
    BigInt &operator*=(std::int64_t rhs) { return *this *= BigInt(rhs); }

    /// @brief rhsで除算する
    /// @complexity $O(M(n))$
    BigInt &operator/=(const BigInt &rhs) {
        auto [q, r] = divmod(*this, rhs);
        return *this = q;
    }
    /// @brief rhsによる剰余へ更新する
    /// @complexity $O(M(n))$
    BigInt &operator%=(const BigInt &rhs) {
        auto [q, r] = divmod(*this, rhs);
        return *this = r;
    }
    /// @brief 64bit整数で除算する
    /// @complexity $O(M(n))$
    BigInt &operator/=(std::int64_t rhs) { return *this /= BigInt(rhs); }

    /// @brief 64bit整数による剰余へ更新する
    /// @complexity $O(M(n))$
    BigInt &operator%=(std::int64_t rhs) { return *this %= BigInt(rhs); }

    /// @brief 符号を反転した値を返す
    /// @complexity $O(n)$
    BigInt operator-() const {
        BigInt res = *this;
        if (!res.is_zero()) res.sign = !res.sign;
        return res;
    }
    /// @brief 和を返す
    /// @complexity $O(n)$
    BigInt operator+(const BigInt &rhs) const { return BigInt(*this) += rhs; }

    /// @brief 差を返す
    /// @complexity $O(n)$
    BigInt operator-(const BigInt &rhs) const { return BigInt(*this) -= rhs; }

    /// @brief 積を返す
    /// @complexity $O(M(n))$
    BigInt operator*(const BigInt &rhs) const { return BigInt(*this) *= rhs; }

    /// @brief 64bit整数との積を返す
    /// @complexity $O(M(n))$
    BigInt operator*(std::int64_t rhs) const { return BigInt(*this) *= rhs; }

    /// @brief 商を返す
    /// @complexity $O(M(n))$
    BigInt operator/(const BigInt &rhs) const { return BigInt(*this) /= rhs; }

    /// @brief 剰余を返す
    /// @complexity $O(M(n))$
    BigInt operator%(const BigInt &rhs) const { return BigInt(*this) %= rhs; }

    /// @brief 等しいか返す
    /// @complexity $O(n)$
    bool operator==(const BigInt &rhs) const { return sign == rhs.sign && data == rhs.data; }

    /// @brief 大小を比較する
    /// @complexity $O(n)$
    std::strong_ordering operator<=>(const BigInt &rhs) const {
        if (sign != rhs.sign) return sign ? std::strong_ordering::less : std::strong_ordering::greater;
        // 同符号なら絶対値比較を 1 回の走査で行う。負同士は大小が反転する。
        if (data.size() != rhs.data.size()) {
            bool smaller = data.size() < rhs.data.size();
            return (smaller != sign) ? std::strong_ordering::less : std::strong_ordering::greater;
        }
        for (int i = (int)data.size() - 1; i >= 0; --i) {
            if (data[i] != rhs.data[i]) {
                bool smaller = data[i] < rhs.data[i];
                return (smaller != sign) ? std::strong_ordering::less : std::strong_ordering::greater;
            }
        }
        return std::strong_ordering::equal;
    }

    /// @brief 10進整数を入力する
    /// @complexity 入力文字数を $n$ として $O(n)$
    friend std::istream &operator>>(std::istream &is, BigInt &rhs) {
        std::string s;
        is >> s;
        rhs = BigInt(s);
        return is;
    }
    /// @brief 10進整数を出力する
    /// @complexity 出力文字数を $n$ として $O(n)$
    friend std::ostream &operator<<(std::ostream &os, const BigInt &rhs) { return os << rhs.to_string(); }

    /// @brief 10進文字列へ変換する
    /// @complexity 出力文字数を $n$ として $O(n)$
    std::string to_string() const {
        std::string s;
        if (sign) s.push_back('-');
        s += std::to_string(data.back());
        // 最上位以外は BASE_DIGITS 桁にゼロ埋めして、確保済みの領域へ下の桁から直接書く。
        std::size_t head = s.size();
        s.resize(head + (std::size_t)(size() - 1) * BASE_DIGITS);
        char *p = s.data() + s.size();
        for (int i = 0; i < size() - 1; ++i) {
            int x = data[i];
            for (int j = 0; j < BASE_DIGITS; ++j) *--p = char('0' + x % 10), x /= 10;
        }
        return s;
    }

    /// @brief 基数BASEでの桁数を返す
    /// @complexity $O(1)$
    int size() const { return (int)data.size(); }

    /// @brief 0か返す
    /// @complexity $O(1)$
    bool is_zero() const { return size() == 1 && data[0] == 0; }

    /// @brief 絶対値を返す
    /// @complexity $O(n)$
    BigInt abs() const {
        BigInt res = *this;
        res.sign = false;
        return res;
    }
    /// @brief 絶対値の比較 `|*this| < |rhs|` を返す
    /// @complexity $O(n)$
    bool abs_less(const BigInt &rhs) const { return abs_less_data(data, rhs.data); }

    /// @brief 商と余りを同時に返す
    /// @details `{*this / rhs, *this % rhs}` を返す。除算を 1 回で済ませられる。
    ///          余りは被除数 `*this` と同符号（truncation 方向、`operator%` と同じ規約）。
    /// @complexity $O(M(n))$
    std::pair<BigInt, BigInt> div_mod(const BigInt &rhs) const { return divmod(*this, rhs); }

    /// @brief 64bit整数による商と余りを同時に返す
    /// @complexity $O(M(n))$
    std::pair<BigInt, BigInt> div_mod(std::int64_t rhs) const { return divmod(*this, BigInt(rhs)); }

  private:
    std::vector<int> data;
    bool sign;

    /// 絶対値 (data 同士) の `<` 比較。
    static bool abs_less_data(const std::vector<int> &a, const std::vector<int> &b) {
        if (a.size() != b.size()) return a.size() < b.size();
        for (int i = (int)a.size() - 1; i >= 0; --i) {
            if (a[i] != b[i]) return a[i] < b[i];
        }
        return false;
    }
    static bool abs_less_or_eq_data(const std::vector<int> &a, const std::vector<int> &b) {
        return !abs_less_data(b, a);
    }

    /// a += b (絶対値同士の加算)。
    static void add(std::vector<int> &a, const std::vector<int> &b) {
        if (a.size() < b.size()) a.resize(b.size(), 0);
        int carry = 0;
        for (int i = 0; i < (int)a.size(); ++i) {
            a[i] += carry + (i < (int)b.size() ? b[i] : 0);
            carry = a[i] >= BASE;
            if (carry) a[i] -= BASE;
        }
        if (carry) a.emplace_back(1);
    }
    /// a -= b (a >= b >= 0 を前提とした絶対値の減算)。
    static void sub(std::vector<int> &a, const std::vector<int> &b) {
        int borrow = 0;
        for (int i = 0; i < (int)a.size(); ++i) {
            a[i] -= borrow + (i < (int)b.size() ? b[i] : 0);
            borrow = a[i] < 0;
            if (borrow) a[i] += BASE;
        }
        trim(a);
    }
    /// `a *= b` (絶対値同士の乗算)。短い方が MUL_NAIVE_THRESHOLD 桁以下なら筆算、それ以外は
    /// 真値を返す畳み込みを使う。短い方が MUL_2PRIME_MAX_LEN 桁以下なら 2 素数版 (convolution_ll2)
    /// で十分で、それを超える巨大乗算のみ 3 素数版 (convolution_ll) へフォールバックする。
    static void mul(std::vector<int> &a, const std::vector<int> &b) {
        if ((a.size() == 1 && a[0] == 0) || (b.size() == 1 && b[0] == 0)) {
            a.assign(1, 0);
            return;
        }
        if (b.size() == 1) return mul_small(a, b[0]);
        if (a.size() == 1) {
            int k = a[0];
            a = b;
            return mul_small(a, k);
        }
        std::size_t short_len = std::min(a.size(), b.size());
        if (short_len <= MUL_NAIVE_THRESHOLD) return mul_naive(a, b);
        std::vector<std::int64_t> x(a.begin(), a.end()), y(b.begin(), b.end());
        std::vector<std::int64_t> c = (short_len <= MUL_2PRIME_MAX_LEN) ? convolution_ll2(x, y) : convolution_ll(x, y);
        std::int64_t carry = 0;
        a.assign(c.size() + 1, 0);
        for (int i = 0; i < (int)c.size(); ++i) {
            std::int64_t cur = c[i] + carry;
            a[i] = int(cur % BASE);
            carry = cur / BASE;
        }
        a[c.size()] = int(carry);
        trim(a);
    }
    /// `a *= b` を筆算で行う。各係数は高々 $(\mathrm{BASE}-1)^2 \cdot$ MUL_NAIVE_THRESHOLD で溢れない。
    static void mul_naive(std::vector<int> &a, const std::vector<int> &b) {
        // 短い方 s を外側に回し、内側の長い方 l の走査をベクトル化できる形にする
        const std::vector<int> &s = a.size() <= b.size() ? a : b, &l = a.size() <= b.size() ? b : a;
        std::vector<std::uint64_t> c(a.size() + b.size(), 0);
        for (std::size_t i = 0; i < s.size(); ++i) {
            std::uint64_t si = s[i];
            std::uint64_t *ci = c.data() + i;
            for (std::size_t j = 0; j < l.size(); ++j) ci[j] += si * (std::uint32_t)l[j];
        }
        a.resize(c.size());
        std::uint64_t carry = 0;
        for (std::size_t i = 0; i < c.size(); ++i) {
            std::uint64_t cur = c[i] + carry;
            a[i] = int(cur % BASE);
            carry = cur / BASE;
        }
        trim(a);
    }
    /// `a *= k`（$0 \le k < \mathrm{BASE}$ のスカラ乗算、絶対値）。
    static void mul_small(std::vector<int> &a, int k) {
        if (k == 0) {
            a.assign(1, 0);
            return;
        }
        std::int64_t carry = 0;
        for (auto &d : a) {
            std::int64_t cur = (std::int64_t)d * k + carry;
            d = int(cur % BASE);
            carry = cur / BASE;
        }
        if (carry) a.emplace_back(int(carry));
    }

    /// data の各桁を [0, BASE) に繰り上げ・繰り下げ整形する。
    /// コンストラクタが冗長な (または範囲外の) 桁を受け取ったときに使う。
    void carry() {
        std::int64_t c = 0;
        for (int i = 0; i < (int)data.size(); ++i) {
            std::int64_t cur = (std::int64_t)data[i] + c;
            int r = int(cur % BASE);
            c = cur / BASE;
            if (r < 0) {
                r += BASE;
                --c;
            }
            data[i] = r;
        }
        while (c > 0) {
            data.emplace_back(int(c % BASE));
            c /= BASE;
        }
    }

    /// 最上位の余分な 0 桁を削る (最低 1 桁は残す)。
    static void trim(std::vector<int> &a) {
        while (a.size() > 1 && a.back() == 0) a.pop_back();
    }
    /// trim に加えてゼロの符号を正す。
    void normalize() {
        trim(data);
        if (is_zero()) sign = false;
    }

    /// a の [from, from+len) 桁を取り出す (範囲外は 0 埋め)。結果は trim 済み。
    static std::vector<int> slice(const std::vector<int> &a, int from, int len) {
        if (len <= 0) return {0};
        std::vector<int> r(len, 0);
        for (int i = 0; i < len; ++i) {
            int idx = from + i;
            if (0 <= idx && idx < (int)a.size()) r[i] = a[idx];
        }
        trim(r);
        return r;
    }
    /// $low + high \cdot \mathrm{BASE}^k$ を返す。`low` が $k$ 桁を超える分は `high` 側へ正しく繰り上がる。
    static std::vector<int> combine(const std::vector<int> &low, const std::vector<int> &high, int k) {
        // r = high << k に low を加算する (low の桁あふれも add が処理する)。
        std::vector<int> r;
        if (high.size() == 1 && high[0] == 0) {
            r.assign(1, 0);
        } else {
            r.assign(k, 0);
            r.insert(r.end(), high.begin(), high.end());
        }
        add(r, low);
        trim(r);
        return r;
    }

    /// 古典筆算除算 (Knuth Algorithm D)。(商, 余り) を絶対値で返す。
    /// lhs >= rhs > 0 を前提とする (呼び出し側で短絡済み)。
    static std::pair<std::vector<int>, std::vector<int>> divmod_classic(const std::vector<int> &lhs,
                                                                        const std::vector<int> &rhs) {
        // 正規化: 最上位桁が BASE/2 以上になるよう両者を同じ係数倍する。
        std::vector<int> u = lhs, v = rhs;
        int norm = BASE / (v.back() + 1);
        mul_small(u, norm);
        mul_small(v, norm);
        int n = (int)v.size(), m = (int)u.size() - n;
        if (m < 0) return {{0}, lhs};  // |lhs| < |rhs|
        u.resize(u.size() + 1, 0);
        std::vector<int> quot(m + 1, 0);
        for (int j = m; j >= 0; --j) {
            // 上位 2 桁から商の候補を見積もる。
            std::int64_t num = (std::int64_t)u[j + n] * BASE + u[j + n - 1];
            std::int64_t qhat = num / v[n - 1];
            std::int64_t rhat = num % v[n - 1];
            while (qhat >= BASE || (n >= 2 && qhat * v[n - 2] > rhat * BASE + u[j + n - 2])) {
                --qhat;
                rhat += v[n - 1];
                if (rhat >= BASE) break;
            }
            // u[j..j+n] -= qhat * v。t は負になりうる繰り下がり込みの値で、|t| < BASE^2 + BASE。
            // BASE * OFF を足して非負にしてから符号なしで割ると、定数除算 1 回で桁と繰り下がりが出る。
            constexpr std::uint64_t OFF = BASE + 2;
            std::int64_t t = 0;
            for (int i = 0; i < n; ++i) {
                t += (std::int64_t)u[j + i] - qhat * v[i];
                std::uint64_t w = (std::uint64_t)(t + (std::int64_t)(OFF * BASE));
                std::uint64_t q = w / BASE;
                u[j + i] = int(w - q * BASE);
                t = (std::int64_t)q - (std::int64_t)OFF;
            }
            std::int64_t top = (std::int64_t)u[j + n] + t;
            if (top < 0) {
                // 見積もりが 1 大きすぎた場合の補正: v を 1 回足し戻す。
                --qhat;
                std::int64_t add_carry = 0;
                for (int i = 0; i < n; ++i) {
                    add_carry += (std::int64_t)u[j + i] + v[i];
                    u[j + i] = int(add_carry % BASE);
                    add_carry /= BASE;
                }
                top += add_carry;
            }
            u[j + n] = int(top);
            quot[j] = int(qhat);
        }
        trim(quot);
        // 余り = 正規化後の u を norm で割って戻す。
        trim(u);
        div_small(u, norm);
        return {quot, u};
    }

    /// (商, 余り) を返す。余りは被除数と同符号 (truncation 方向)。
    static std::pair<BigInt, BigInt> divmod(const BigInt &lhs, const BigInt &rhs) {
        assert(!rhs.is_zero() && "BigInt: division by zero");
        if (abs_less_data(lhs.data, rhs.data)) return {BigInt(), lhs};

        std::vector<int> q, r;
        if ((int)rhs.data.size() == 1) {
            // 1 桁除数は O(n) のスカラ除算で済ませる。
            q = lhs.data;
            r = {div_small(q, rhs.data[0])};
        } else if ((int)rhs.data.size() <= DIV_NAIVE_THRESHOLD) {
            // 除数が小さいときは古典除算の方が速い。
            std::tie(q, r) = divmod_classic(lhs.data, rhs.data);
        } else {
            std::tie(q, r) = divmod_newton(lhs.data, rhs.data);
        }
        BigInt qq(q, lhs.sign ^ rhs.sign);
        BigInt rr(r, lhs.sign);
        return {qq, rr};
    }

    /// `x` を下位 `s` 桁分だけ右シフトする (`x / BASE^s`)。結果は trim 済み。
    static std::vector<int> shift_down(const std::vector<int> &x, int s) { return slice(x, s, (int)x.size() - s); }

    /// `b`（$L$ 桁、最上位桁は非 0）に対し $\lfloor \mathrm{BASE}^{2L} / b \rfloor$ の近似 $X$ を返す。
    /// 上位 $h = \lfloor L/2 \rfloor + 2$ 桁の逆数から Newton 法 1 回で精度を倍にする。
    /// 相対誤差は $\mathrm{BASE}^{1-h}$ 程度から 2 乗で縮むので、$X$ は真値より高々数小さいだけになる。
    static std::vector<int> reciprocal(const std::vector<int> &b) {
        int L = (int)b.size();
        if (L <= DIV_NAIVE_THRESHOLD) {
            std::vector<int> num(2 * L + 1, 0);
            num[2 * L] = 1;
            return divmod_classic(num, b).first;
        }
        int h = L / 2 + 2;
        std::vector<int> xh = reciprocal(std::vector<int>(b.end() - h, b.end()));
        // X = xh * BASE^(L-h) + xh * e / BASE^(2h)、ただし e = BASE^(L+h) - b * xh（符号付き）
        std::vector<int> t = xh;
        mul(t, b);
        std::vector<int> pw(L + h + 1, 0);
        pw[L + h] = 1;
        bool neg = abs_less_data(pw, t);
        std::vector<int> e = neg ? t : pw;
        sub(e, neg ? pw : t);
        mul(e, xh);
        std::vector<int> d = shift_down(e, 2 * h);
        std::vector<int> x(L - h, 0);
        x.insert(x.end(), xh.begin(), xh.end());
        if (!neg) {
            add(x, d);
        } else if (abs_less_data(d, x)) {
            sub(x, d);
        } else {
            x.assign(1, 0);
        }
        trim(x);
        return x;
    }

    /// 除数が大きいときの除算。lhs >= rhs > 0、|rhs| > DIV_NAIVE_THRESHOLD を前提とする。
    /// 商が除数より十分短いなら両者の下位桁を落として商を見積もり、余りから厳密に補正する。
    static std::pair<std::vector<int>, std::vector<int>> divmod_newton(const std::vector<int> &lhs,
                                                                       const std::vector<int> &rhs) {
        int n = (int)rhs.size(), ql = (int)lhs.size() - n + 1;
        int s = n - std::min(n, ql + 2);
        if (s == 0) return divmod_newton_exact(lhs, rhs);
        // 下位 s 桁を落とした商は真の商より高々 2 程度大きいだけなので、余りを見て補正する
        std::vector<int> bt = shift_down(rhs, s);
        std::vector<int> q = (int)bt.size() <= DIV_NAIVE_THRESHOLD ? divmod_classic(shift_down(lhs, s), bt).first
                                                                   : divmod_newton_exact(shift_down(lhs, s), bt).first;
        return fix_quotient(lhs, rhs, std::move(q));
    }

    /// 商の近似 q から `{lhs / rhs, lhs % rhs}` を求める。q の誤差 1 につき $O(|\mathrm{rhs}|)$ の補正を 1 回行う。
    static std::pair<std::vector<int>, std::vector<int>> fix_quotient(const std::vector<int> &lhs,
                                                                      const std::vector<int> &rhs, std::vector<int> q) {
        std::vector<int> qb = q;
        mul(qb, rhs);
        if (abs_less_data(lhs, qb)) {
            // q が大きすぎる: qb - lhs を rhs ずつ減らし、負に転じたら余りが決まる
            sub(qb, lhs);
            while (true) {
                sub(q, std::vector<int>{1});
                if (!abs_less_data(rhs, qb)) {
                    std::vector<int> r = rhs;
                    sub(r, qb);
                    return {q, r};
                }
                sub(qb, rhs);
            }
        }
        std::vector<int> r = lhs;
        sub(r, qb);
        while (!abs_less_data(r, rhs)) {
            sub(r, rhs);
            add(q, std::vector<int>{1});
        }
        return {q, r};
    }

    /// 逆数を 1 回求め、被除数を上位から |rhs| 桁ずつ商に変える。lhs >= rhs > 0 を前提とする。
    static std::pair<std::vector<int>, std::vector<int>> divmod_newton_exact(const std::vector<int> &lhs,
                                                                             const std::vector<int> &rhs) {
        int n = (int)rhs.size();
        std::vector<int> x = reciprocal(rhs);  // ≈ BASE^(2n) / rhs
        int t = ((int)lhs.size() + n - 1) / n;
        std::vector<int> rem{0}, q((std::size_t)t * n, 0);
        for (int i = t - 1; i >= 0; --i) {
            // cur = rem * BASE^n + 次の n 桁 (< rhs * BASE^n なので商は n 桁以下)
            std::vector<int> cur = combine(slice(lhs, i * n, n), rem, n);
            // 下位 n-1 桁を落として逆数を掛ける。誤差は高々数なので fix_quotient で直る
            std::vector<int> qi = shift_down(cur, n - 1);
            mul(qi, x);
            qi = shift_down(qi, n + 1);
            auto [qq, rr] = fix_quotient(cur, rhs, std::move(qi));
            // qq < BASE^n なので i 番目のブロックへそのまま置ける（前のブロックへ繰り上がらない）
            std::copy(qq.begin(), qq.end(), q.begin() + (std::size_t)i * n);
            rem = std::move(rr);
        }
        trim(q);
        return {q, rem};
    }

    /// data /= k (`0 < k < BASE` のスカラ除算、絶対値)。余りを返す。
    static int div_small(std::vector<int> &data, int k) {
        std::int64_t rem = 0;
        for (int i = (int)data.size() - 1; i >= 0; --i) {
            std::int64_t cur = rem * BASE + data[i];
            data[i] = int(cur / k);
            rem = cur % k;
        }
        trim(data);
        return int(rem);
    }
};
