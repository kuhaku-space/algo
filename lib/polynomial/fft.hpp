#pragma once
#include <bit>
#include <cassert>
#include <cmath>
#include <complex>
#include <concepts>
#include <cstdint>
#include <numbers>
#include <type_traits>
#include <vector>

/// @file
/// @brief FFT・実数畳み込み
/// @details 複素 FFT による実数列の変換・逆変換と、整数列・実数列の畳み込みを提供する。

namespace fft {

/// FFT で扱える最大長は $2^{\mathrm{FFT\_MAX\_LOG}}$。
/// @complexity コンパイル時定数で実行時計算量はない
static constexpr int FFT_MAX_LOG = 30;

/// @brief 複素 FFT (in-place, 反復 Cooley-Tukey)
/// @details 順変換の出力（逆変換の入力）はビット反転順に並ぶ。
/// @param a 長さが 2 冪の複素数列
/// @param inv true なら逆変換 (1/N でスケーリングする)
/// @complexity 列長を $N$ として $O(N\log N)$
void _fft(std::vector<std::complex<double>> &a, bool inv) {
    int N = int(a.size());
    if (N <= 1) return;
    assert(std::has_single_bit<unsigned>(N) && "FFT length must be a power of two.");
    assert(N <= (1 << FFT_MAX_LOG) && "FFT length exceeds 2^FFT_MAX_LOG.");

    // 回転因子 roots[s] = e^{iθ(s)}、θ(0) = 0、θ(2^k + s) = θ(s) + π / 2^(k+1)（s < 2^k）。
    // 順変換の各段で先頭から s 番目のブロックに掛ける値で、長さによらないので必要な分だけ伸ばして使い回す。
    static std::vector<std::complex<double>> roots = {1.0};
    while (int(roots.size()) < N / 2) {
        const int k = roots.size();
        const std::complex<double> u = std::polar(1.0, std::numbers::pi / (2.0 * k));
        roots.resize(2 * k);
        for (int s = 0; s < k; ++s) roots[k + s] = roots[s] * u;
    }

    // std::complex の乗算は NaN の検査が入って遅いので、実部と虚部を直接計算する。
    if (!inv) {
        for (int t = N / 2; t >= 1; t >>= 1) {
            for (int i = 0, s = 0; i < N; i += t * 2, ++s) {
                const double wr = roots[s].real(), wi = roots[s].imag();
                for (int l = i; l < i + t; ++l) {
                    const double cr = a[l].real(), ci = a[l].imag();
                    const double xr = a[l + t].real(), xi = a[l + t].imag();
                    const double dr = xr * wr - xi * wi, di = xr * wi + xi * wr;
                    a[l] = {cr + dr, ci + di}, a[l + t] = {cr - dr, ci - di};
                }
            }
        }
    } else {
        for (int t = 1; t < N; t <<= 1) {
            for (int i = 0, s = 0; i < N; i += t * 2, ++s) {
                const double wr = roots[s].real(), wi = -roots[s].imag();
                for (int l = i; l < i + t; ++l) {
                    const double cr = a[l].real(), ci = a[l].imag();
                    const double dr = a[l + t].real(), di = a[l + t].imag();
                    const double xr = cr - dr, xi = ci - di;
                    a[l] = {cr + dr, ci + di}, a[l + t] = {xr * wr - xi * wi, xr * wi + xi * wr};
                }
            }
        }
        const double c = 1.0 / N;
        for (auto &e : a) e = {e.real() * c, e.imag() * c};
    }
}

/// @brief FFT による畳み込み
/// @tparam T 算術型 (整数型なら結果を最近接整数へ丸める)
/// @param a 入力多項式の係数列
/// @param b 入力多項式の係数列
/// @return `std::vector<T>` a と b の畳み込み (長さ a.size() + b.size() - 1)
/// @complexity 出力長を $N$ として $O(N\log N)$
template <class T>
requires std::is_arithmetic_v<T>
std::vector<T> convolution(const std::vector<T> &a, const std::vector<T> &b) {
    if (a.empty() || b.empty()) return {};
    int n = int(a.size() + b.size()) - 1;
    int N = std::bit_ceil<unsigned>(n);

    std::vector<std::complex<double>> va(N);
    for (int i = 0; i < int(a.size()); ++i) va[i] = std::complex<double>(a[i]);
    _fft(va, false);
    if (&a == &b) {
        // 自己畳み込みでは順変換が 1 回で済む。
        for (auto &e : va) e *= e;
    } else {
        std::vector<std::complex<double>> vb(N);
        for (int i = 0; i < int(b.size()); ++i) vb[i] = std::complex<double>(b[i]);
        _fft(vb, false);
        for (int i = 0; i < N; ++i) va[i] *= vb[i];
    }
    _fft(va, true);

    std::vector<T> res(n);
    if constexpr (std::is_integral_v<T>)
        for (int i = 0; i < n; ++i) res[i] = T(std::llround(va[i].real()));
    else
        for (int i = 0; i < n; ++i) res[i] = T(va[i].real());
    return res;
}

/// @brief 任意 mod 畳み込み（実数 FFT を 15bit 分割で 3 回適用）
/// @details 係数を上位 15bit / 下位 15bit に分けて $a = a_1 \cdot 2^{15} + a_0$ とし、
///          $a_1 b_1$、$a_0 b_0$、$(a_1 + a_0)(b_1 + b_0)$ の 3 回の畳み込みから復元する。
///          `double` の精度の範囲（$\mathrm{mod}^2 \times$ 長さ が約 $2^{53}$ 以下）で正しい。
/// @tparam T 整数型
/// @param a 入力多項式の係数列（$[0, \mathrm{mod})$ を想定）
/// @param b 入力多項式の係数列 ([0, mod) を想定)
/// @param mod 出力を取る法 (NTT-friendly でなくてよい)
/// @return `std::vector<T>` a と b の畳み込みを mod で取った値 (長さ a.size() + b.size() - 1)
/// @complexity 出力長を $N$ として $O(N\log N)$
template <std::integral T>
std::vector<T> convolution_mod(const std::vector<T> &a, const std::vector<T> &b, T mod) {
    if (a.empty() || b.empty()) return {};
    int n = int(a.size()), m = int(b.size());
    int N = std::bit_ceil<unsigned>(n + m - 1);

    // 各係数を上位 a1 = (a >> 15) と下位 a0 = (a & (2^15 - 1)) に分割し、複素 FFT にかける。
    std::vector<std::complex<double>> a1(N), a0(N), b1(N), b0(N);
    for (int i = 0; i < n; ++i) {
        a1[i] = std::complex<double>(double(a[i] >> 15));
        a0[i] = std::complex<double>(double(a[i] & ((1 << 15) - 1)));
    }
    for (int i = 0; i < m; ++i) {
        b1[i] = std::complex<double>(double(b[i] >> 15));
        b0[i] = std::complex<double>(double(b[i] & ((1 << 15) - 1)));
    }
    _fft(a1, false), _fft(a0, false), _fft(b1, false), _fft(b0, false);

    // x = a1*b1, z = a0*b0, y = (a1+a0)(b1+b0) - x - z = a1*b0 + a0*b1。
    std::vector<std::complex<double>> x(N), y(N), z(N);
    for (int i = 0; i < N; ++i) {
        x[i] = a1[i] * b1[i];
        z[i] = a0[i] * b0[i];
        y[i] = (a1[i] + a0[i]) * (b1[i] + b0[i]) - x[i] - z[i];
    }
    _fft(x, true), _fft(y, true), _fft(z, true);

    // 結果 = x*2^30 + y*2^15 + z (各段で mod を取り、オーバーフローを避ける)。
    static constexpr std::uint64_t MASK15 = 1 << 15;
    const std::uint64_t umod = std::uint64_t(mod);
    std::vector<T> res(n + m - 1);
    for (int i = 0; i < n + m - 1; ++i) {
        std::uint64_t xi = std::uint64_t(std::llround(x[i].real())) % umod;
        std::uint64_t yi = std::uint64_t(std::llround(y[i].real())) % umod;
        std::uint64_t zi = std::uint64_t(std::llround(z[i].real())) % umod;
        // ((xi * 2^15 + yi) * 2^15 + zi) mod。各乗算は < mod * 2^15 < 2^64。
        std::uint64_t r = (((xi * MASK15 + yi) % umod) * MASK15 + zi) % umod;
        res[i] = T(r);
    }
    return res;
}

}  // namespace fft
