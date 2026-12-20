#pragma once
#include <array>
#include <bit>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <type_traits>

/// @file
/// @brief 疑似乱数生成器 SplitMix64・xoroshiro128++・xorshift128・xoshiro128++

namespace internal {

/// @brief 疑似乱数生成器の共通部分（CRTP）
/// @details 派生型は `constexpr result_type operator()()` で `state` を進めて値を返す。
/// @tparam Derived 派生型
/// @tparam State 内部状態の型
/// @tparam Result 生成結果の型（32 bit か 64 bit の符号なし整数）
template <class Derived, class State, std::unsigned_integral Result>
requires(std::numeric_limits<Result>::digits == 32 || std::numeric_limits<Result>::digits == 64)
struct RandomEngineBase {
    /// @brief 内部状態の型
    /// @complexity 型エイリアスで実行時計算量はない
    using state_type = State;

    /// @brief 生成結果の型
    /// @complexity 型エイリアスで実行時計算量はない
    using result_type = Result;

    /// @brief 生成しうる最小値を返す
    /// @complexity $O(1)$
    static constexpr result_type min() noexcept { return std::numeric_limits<result_type>::min(); }

    /// @brief 生成しうる最大値を返す
    /// @complexity $O(1)$
    static constexpr result_type max() noexcept { return std::numeric_limits<result_type>::max(); }

    /// @brief 状態が等しいか返す
    /// @complexity $O(1)$
    constexpr bool operator==(const RandomEngineBase &) const noexcept = default;

    /// @brief 現在の状態を返す
    /// @complexity $O(1)$
    constexpr state_type serialize() const noexcept { return state; }

    /// @brief 保存した状態を復元する
    /// @complexity $O(1)$
    constexpr void deserialize(const state_type &data) noexcept { state = data; }

    /// @brief a以上b以下の整数を偏りなく生成する（Lemire の方法）
    /// @return result_type [a, b]
    /// @complexity 期待 $O(1)$
    constexpr result_type rand_range(result_type a, result_type b) noexcept {
        constexpr int digits = std::numeric_limits<result_type>::digits;
        using wide_type = std::conditional_t<digits == 32, std::uint64_t, unsigned __int128>;
        if (a == min() && b == max()) return generate();
        const result_type s = b - a + 1;
        wide_type m = wide_type(generate()) * s;
        if (result_type(m) < s) {
            const result_type threshold = result_type(-s) % s;
            while (result_type(m) < threshold) m = wide_type(generate()) * s;
        }
        return a + result_type(m >> digits);
    }

    /// @brief 0.0以上1.0未満の浮動小数点数を生成
    /// @return double [0, 1)
    /// @complexity $O(1)$
    constexpr double random() noexcept {
        if constexpr (std::numeric_limits<result_type>::digits == 64) return (generate() >> 11) * 0x1.0p-53;
        else return generate() * 0x1.0p-32;
    }

  protected:
    state_type state;

    constexpr RandomEngineBase(const state_type &_state) noexcept : state(_state) {}

  private:
    constexpr result_type generate() noexcept { return static_cast<Derived &>(*this)(); }
};

}  // namespace internal

/// @brief 疑似乱数生成器 SplitMix64
/// @details 周期：$2^{64}$。単体でも、他の乱数生成器へ状態列を供給するシード生成器としても使う。
/// @complexity すべての操作が $O(1)$、長さNのseed列生成は $O(N)$
struct SplitMix64 : internal::RandomEngineBase<SplitMix64, std::uint64_t, std::uint64_t> {
    /// @brief 既定seedで構築する
    /// @complexity $O(1)$
    constexpr SplitMix64() noexcept : RandomEngineBase(1234567890) {}

    /// @brief 指定seedで構築する
    /// @complexity $O(1)$
    constexpr SplitMix64(std::uint64_t seed) noexcept : RandomEngineBase(seed) {}

    /// @brief 次の64bit乱数を返す
    /// @complexity $O(1)$
    constexpr result_type operator()() noexcept {
        std::uint64_t z = (state += 0x9e3779b97f4a7c15);
        z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9;
        z = (z ^ (z >> 27)) * 0x94d049bb133111eb;
        return z ^ (z >> 31);
    }

    /// @brief N個の64bit seedを生成する
    /// @complexity $O(N)$
    template <std::size_t N>
    constexpr std::array<std::uint64_t, N> generate_seed_sequence() noexcept {
        std::array<std::uint64_t, N> seeds = {};
        for (auto &seed : seeds) seed = operator()();
        return seeds;
    }
};

/// @brief 疑似乱数生成器 xoroshiro128++
/// @complexity すべての操作が $O(1)$
struct Xoroshiro128 : internal::RandomEngineBase<Xoroshiro128, std::array<std::uint64_t, 2>, std::uint64_t> {
    /// @brief 既定seedで構築する
    /// @complexity $O(1)$
    constexpr Xoroshiro128() noexcept : RandomEngineBase(SplitMix64{}.generate_seed_sequence<2>()) {}

    /// @brief 指定seedで構築する
    /// @complexity $O(1)$
    constexpr Xoroshiro128(std::uint64_t seed) noexcept
        : RandomEngineBase(SplitMix64{seed}.generate_seed_sequence<2>()) {}

    /// @brief 次の64bit乱数を返す
    /// @complexity $O(1)$
    constexpr result_type operator()() noexcept {
        const std::uint64_t s0 = state[0];
        std::uint64_t s1 = state[1];
        const std::uint64_t result = std::rotl(s0 + s1, 17) + s0;
        s1 ^= s0;
        state[0] = std::rotl(s0, 49) ^ s1 ^ (s1 << 21), state[1] = std::rotl(s1, 28);
        return result;
    }
};

/// @brief 疑似乱数生成器 xorshift128
/// @complexity すべての操作が $O(1)$
struct Xorshift128 : internal::RandomEngineBase<Xorshift128, std::array<std::uint32_t, 4>, std::uint32_t> {
    /// @brief 既定seedで構築する
    /// @complexity $O(1)$
    constexpr Xorshift128() noexcept : RandomEngineBase({123456789, 362436069, 521288629, 88675123}) {}

    /// @brief 指定seedで構築する
    /// @complexity $O(1)$
    constexpr Xorshift128(std::uint64_t seed) noexcept : RandomEngineBase({}) {
        SplitMix64 split_mix{seed};
        for (auto &s : state) s = static_cast<std::uint32_t>(split_mix());
    }

    /// @brief 次の32bit乱数を返す
    /// @complexity $O(1)$
    constexpr result_type operator()() noexcept {
        std::uint32_t t = (state[0] ^ (state[0] << 11));
        state[0] = state[1], state[1] = state[2], state[2] = state[3];
        return state[3] = (state[3] ^ (state[3] >> 19)) ^ (t ^ (t >> 8));
    }
};

/// @brief 疑似乱数生成器 xoshiro128++
/// @complexity すべての操作が $O(1)$
struct Xoshiro128 : internal::RandomEngineBase<Xoshiro128, std::array<std::uint32_t, 4>, std::uint32_t> {
    /// @brief 既定seedで構築する
    /// @complexity $O(1)$
    constexpr Xoshiro128() noexcept : RandomEngineBase({}) {
        SplitMix64 split_mix{};
        for (auto &s : state) s = static_cast<std::uint32_t>(split_mix());
    }

    /// @brief 指定seedで構築する
    /// @complexity $O(1)$
    constexpr Xoshiro128(std::uint64_t seed) noexcept : RandomEngineBase({}) {
        SplitMix64 split_mix{seed};
        for (auto &s : state) s = static_cast<std::uint32_t>(split_mix());
    }

    /// @brief 次の32bit乱数を返す
    /// @complexity $O(1)$
    constexpr result_type operator()() noexcept {
        const std::uint32_t result = std::rotl(state[0] + state[3], 7) + state[0];
        const std::uint32_t t = state[1] << 9;
        state[2] ^= state[0];
        state[3] ^= state[1];
        state[1] ^= state[2];
        state[0] ^= state[3];
        state[2] ^= t;
        state[3] = std::rotl(state[3], 11);
        return result;
    }
};
