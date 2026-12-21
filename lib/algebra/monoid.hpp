#pragma once
#include <algorithm>
#include <array>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <numeric>
#include <optional>
#include <type_traits>
#include <utility>
#include <vector>
#include "algebra/identity.hpp"
#include "number_theory/hash_int.hpp"

/// @file
/// @brief モノイドとモノイド作用
/// @details 要件を表す concept（`monoid_type`・`acts_on` など）はグローバルに、具体的なモノイド
///          （`monoid::Add` など）・作用 `monoid::Action`・冪 `monoid::pow` は名前空間 `monoid` に置く。

/// @brief モノイドの要件
/// @details 値型 `value_type`、単位元 `id()`、二項演算 `op()` を持つこと。
/// @tparam M 判定対象の型
/// @complexity コンパイル時制約で実行時計算量はない
template <class M>
concept monoid_type = requires {
    typename M::value_type;
    { M::id() } -> std::same_as<typename M::value_type>;
    {
        M::op(std::declval<const typename M::value_type &>(), std::declval<const typename M::value_type &>())
    } -> std::same_as<typename M::value_type>;
};

/// @brief 冪等なモノイドか（任意の `x` で `op(x, x) == x`）
/// @details `static constexpr bool idempotent = true;` を持つモノイドを冪等とみなす。`SparseTable` のように区間を
///          重ねて覆うデータ構造が要求する。
/// @tparam M 判定対象の型
/// @complexity コンパイル時制約で実行時計算量はない
template <class M>
concept idempotent_monoid = monoid_type<M> && requires { requires bool(M::idempotent); };

/// @brief 作用素モノイド `M` が集合 `U` に作用するか
/// @details モノイドに加えて作用 `M::act(作用素, 値)` を持つこと。`act` は関数テンプレートでも非テンプレートでもよい。
///          `U` はモノイドでなくてよい（`discrete_log_acted` の状態など）。
/// @tparam M 作用素モノイド
/// @tparam U 作用させる値の型
/// @complexity コンパイル時制約で実行時計算量はない
template <class M, class U>
concept acts_on_set = monoid_type<M> && requires(const typename M::value_type &m, const U &x) {
    { M::act(m, x) } -> std::convertible_to<U>;
};

namespace monoid {

/// @brief 作用素モノイド `F` のモノイド `S` への作用
/// @details 遅延セグ木などは作用をこの型の `act` で呼ぶ。組み込みの作用素モノイドは `act` を持たず、作用の条件を満たす
///          組だけを部分特殊化で定義する（このヘッダの末尾）。特殊化の無い組は `acts_on` を満たさないので、
///          `LazySegmentTree<monoid::Add<T>, monoid::Add<T>>` のような誤った組み合わせはコンパイルエラーになる。
///          自作の作用素モノイドが `act` を持てば、既定ではそれを `S` の値にそのまま使う。特殊化は `F` と `S` の
///          どちらの定義にも手を入れずに足せる。`act(F::op(a, b), x) == act(a, act(b, x))` と
///          `act(a, S::op(x, y)) == S::op(act(a, x), act(a, y))` を満たすこと。
/// @tparam F 作用素モノイド
/// @tparam S 作用されるモノイド
/// @complexity `F::act` 1 回
template <class F, class S>
struct Action {
    /// @brief 値 `x` に作用素 `a` を作用させる
    /// @complexity `F::act` 1 回
    static constexpr typename S::value_type act(const typename F::value_type &a, const typename S::value_type &x)
    requires acts_on_set<F, typename S::value_type>
    {
        return F::act(a, x);
    }
};

}  // namespace monoid

/// @brief 作用素モノイド `F` がモノイド `S` に作用するか
/// @details `monoid::Action<F, S>::act` を呼べること。遅延セグ木では `F::op` が作用素の合成、
///          `monoid::Action<F, S>::act` が値への作用を表す。
/// @tparam F 作用素モノイド
/// @tparam S 作用されるモノイド
/// @complexity コンパイル時制約で実行時計算量はない
template <class F, class S>
concept acts_on =
    monoid_type<F> && monoid_type<S> && requires(const typename F::value_type &a, const typename S::value_type &x) {
        { monoid::Action<F, S>::act(a, x) } -> std::convertible_to<typename S::value_type>;
    };

/// @brief `F` が `void`（作用なし）か、モノイド `S` に作用する作用素モノイドか
/// @details 遅延伝播を省略できるデータ構造の作用素の型引数に使う。`void` なら遅延伝播なし。
/// @tparam F 作用素モノイドまたは `void`
/// @tparam S 作用されるモノイド
/// @complexity コンパイル時制約で実行時計算量はない
template <class F, class S>
concept optional_acts_on = std::is_void_v<F> || acts_on<F, S>;

namespace monoid {

/// @brief モノイド `M` における $x^k$（`x` を `k` 個並べた積）を返す
/// @details `k == 0` なら単位元を返す。非可換でもよい（`x` の冪どうしは可換）。
/// @tparam M モノイド
/// @complexity `M::op` を $O(\log k)$ 回
template <monoid_type M>
constexpr typename M::value_type pow(typename M::value_type x, std::uint64_t k) {
    typename M::value_type res = M::id();
    while (k) {
        if (k & 1) res = M::op(res, x);
        k >>= 1;
        if (k) x = M::op(x, x);
    }
    return res;
}

/// @brief 区間の和と長さの組
/// @details `RangeSum` の値型。`Add`・`Mul`・`Update`・`Affine` の作用は区間長を考慮して和を更新する。
///          既定値と `T` 1 つからの構築は長さ 1 の要素になる（単位元は長さ 0 の `RangeSum::id()`）。
/// @tparam T 和と長さの型
/// @complexity 各演算 $O(1)$
template <class T>
struct RangeSumValue {
    /// @brief 区間の和
    /// @complexity メンバ変数で実行時計算量はない
    T sum;
    /// @brief 区間の長さ
    /// @complexity メンバ変数で実行時計算量はない
    T len;

    /// @brief 和 `_sum`、長さ `_len` の組を作る
    /// @complexity $O(1)$
    constexpr RangeSumValue(const T &_sum = T(0), const T &_len = T(1)) : sum(_sum), len(_len) {}

    /// @brief 和と長さがともに等しいかを返す
    /// @complexity $O(1)$
    friend constexpr bool operator==(const RangeSumValue &, const RangeSumValue &) = default;
};

/// @brief 区間長つきの和モノイド
/// @details 値は `monoid::RangeSumValue<T>`。`LazySegmentTree<monoid::RangeSum<T>, monoid::Add<T>>`
/// のように作用素と組み合わせると、
///          区間加算・区間乗算・区間代入・区間アフィン変換と区間和を扱える。各要素は長さ 1 で初期化すること
///          （`LazySegmentTree(n, T(0))` など）。
/// @tparam T 和と長さの型
/// @complexity 各演算 $O(1)$
template <class T>
struct RangeSum {
    /// @brief 値型
    /// @complexity 型エイリアスで実行時計算量はない
    using value_type = RangeSumValue<T>;
    /// @brief 和 0、長さ 0 の単位元を返す
    /// @complexity $O(1)$
    static constexpr value_type id() { return value_type(T(0), T(0)); }
    /// @brief 長さ `n` の区間の初期値（和 0）を返す
    /// @details `DynamicLazySegmentTree` が未構築の区間の値に使う。
    /// @complexity $O(1)$
    static constexpr value_type id(std::int64_t n) { return value_type(T(0), T(n)); }
    /// @brief 和と長さをそれぞれ足す
    /// @complexity $O(1)$
    static constexpr value_type op(const value_type &lhs, const value_type &rhs) {
        return value_type(lhs.sum + rhs.sum, lhs.len + rhs.len);
    }
};

/// @brief 最小値とその個数の組
/// @details `MinCount` の値型。`T` 1 つからの構築は個数 1 の要素になる。
/// @tparam T 値の型
/// @tparam C 個数の型（長さなどの重みでもよい）
/// @complexity 各演算 $O(1)$
template <class T, class C = T>
struct MinCountValue {
    /// @brief 最小値
    /// @complexity メンバ変数で実行時計算量はない
    T min;
    /// @brief 最小値を取る要素の個数（重みの和）
    /// @complexity メンバ変数で実行時計算量はない
    C count;

    /// @brief 最小値 `_min`、個数 `_count` の組を作る
    /// @complexity $O(1)$
    constexpr MinCountValue(const T &_min = T(0), const C &_count = C(1)) : min(_min), count(_count) {}

    /// @brief 最小値と個数がともに等しいかを返す
    /// @complexity $O(1)$
    friend constexpr bool operator==(const MinCountValue &, const MinCountValue &) = default;
};

/// @brief 最小値とその個数のモノイド
/// @details 値は `monoid::MinCountValue<T, C>`。`LazySegmentTree<monoid::MinCount<T, C>, monoid::Add<T>>` で区間加算と
///          「区間の最小値と、それを取る要素の個数」を扱える。単位元の最小値は型の最大値なので、`Add` を作用させる
///          要素は単位元以外で初期化すること。
/// @tparam T 値の型
/// @tparam C 個数の型（長さなどの重みでもよい）
/// @complexity 各演算 $O(1)$
template <class T, class C = T>
struct MinCount {
    /// @brief 値型
    /// @complexity 型エイリアスで実行時計算量はない
    using value_type = MinCountValue<T, C>;
    /// @brief 最小値が型の最大値、個数 0 の単位元を返す
    /// @complexity $O(1)$
    static constexpr value_type id() { return value_type(std::numeric_limits<T>::max(), C(0)); }
    /// @brief 小さい方の最小値と、それを取る個数の和を返す
    /// @complexity $O(1)$
    static constexpr value_type op(const value_type &lhs, const value_type &rhs) {
        if (lhs.min < rhs.min) return lhs;
        if (rhs.min < lhs.min) return rhs;
        return value_type(lhs.min, lhs.count + rhs.count);
    }
};

/// @brief 和モノイド
/// @details 単位元は `additive_identity<T>()`（`T()`）。整数から作れない `StaticMatrix`
/// などでも行列和のモノイドになる。
/// @tparam T 要素の型
/// @complexity 各演算は `T` の加算 1 回
template <class T>
struct Add {
    /// @brief 値型
    /// @complexity 型エイリアスで実行時計算量はない
    using value_type = T;
    /// @brief 加法単位元 `T()` を返す
    /// @complexity `T()` の構築 1 回
    static constexpr T id() { return additive_identity<T>(); }
    /// @brief lhs+rhsを返す
    /// @complexity `T` の加算 1 回
    static constexpr T op(const T &lhs, const T &rhs) { return lhs + rhs; }
};

/// @brief ベクトルの和モノイド
/// @details 成分ごとの和を取る。行ベクトルか列ベクトルかは作用素で決まる。`Mul<M>` を作用させると行列 `M` を
///          左から掛け（列ベクトル）、`Rev<Mul<M>>` を作用させると右から掛ける（行ベクトル）。
/// @tparam T 成分の型
/// @tparam N 次元
/// @complexity 各演算 $O(N)$
template <class T, std::size_t N>
struct Add<std::array<T, N>> {
    /// @brief 値型
    /// @complexity 型エイリアスで実行時計算量はない
    using value_type = std::array<T, N>;
    /// @brief 全成分が `T()` の零ベクトルを返す
    /// @complexity $O(N)$
    static constexpr value_type id() { return value_type{}; }
    /// @brief 成分ごとの和を返す
    /// @complexity $O(N)$
    static constexpr value_type op(const value_type &lhs, const value_type &rhs) {
        value_type res;
        for (std::size_t i = 0; i < N; ++i) res[i] = lhs[i] + rhs[i];
        return res;
    }
};

/// @brief 積モノイド
/// @details 単位元は `multiplicative_identity<T>()`（`T::identity()`・`T::one()`・`T(1)` の順）。`StaticMatrix` なら
///          行列積のモノイドになる。
/// @tparam T 要素の型
/// @complexity 各演算は `T` の乗算 1 回
template <class T>
struct Mul {
    /// @brief 値型
    /// @complexity 型エイリアスで実行時計算量はない
    using value_type = T;
    /// @brief 乗法単位元（`T::identity()`・`T::one()`・`T(1)` の順）を返す
    /// @complexity `multiplicative_identity<T>()` 1 回
    static constexpr T id() { return multiplicative_identity<T>(); }
    /// @brief `lhs * rhs` を返す
    /// @complexity `T` の乗算 1 回
    static constexpr T op(const T &lhs, const T &rhs) { return lhs * rhs; }
};

/// @brief ビット積モノイド
/// @details 単位元は全ビットが 1 の値（符号付き型でも正しく動作する）。
/// @tparam T 要素の型
/// @complexity 各演算 $O(1)$
template <class T>
struct And {
    /// @brief 値型
    /// @complexity 型エイリアスで実行時計算量はない
    using value_type = T;
    /// @brief 冪等であることを示す
    /// @complexity 定数で実行時計算量はない
    static constexpr bool idempotent = true;
    /// @brief 全bitが1の単位元を返す
    /// @complexity $O(1)$
    static constexpr T id() noexcept { return ~T(0); }
    /// @brief bit積を返す
    /// @complexity $O(1)$
    static constexpr T op(const T &lhs, const T &rhs) noexcept { return lhs & rhs; }
};

/// @brief ビット和モノイド
/// @tparam T 要素の型
/// @complexity 各演算 $O(1)$
template <class T>
struct Or {
    /// @brief 値型
    /// @complexity 型エイリアスで実行時計算量はない
    using value_type = T;
    /// @brief 冪等であることを示す
    /// @complexity 定数で実行時計算量はない
    static constexpr bool idempotent = true;
    /// @brief 単位元0を返す
    /// @complexity $O(1)$
    static constexpr T id() noexcept { return T(0); }
    /// @brief bit和を返す
    /// @complexity $O(1)$
    static constexpr T op(const T &lhs, const T &rhs) noexcept { return lhs | rhs; }
};

/// @brief ビット排他的論理和モノイド
/// @tparam T 要素の型
/// @complexity 各演算 $O(1)$
template <class T>
struct Xor {
    /// @brief 値型
    /// @complexity 型エイリアスで実行時計算量はない
    using value_type = T;
    /// @brief 単位元0を返す
    /// @complexity $O(1)$
    static constexpr T id() noexcept { return T(0); }
    /// @brief bit排他的論理和を返す
    /// @complexity $O(1)$
    static constexpr T op(const T &lhs, const T &rhs) noexcept { return lhs ^ rhs; }
};

/// @brief 最小値モノイド
/// @details 単位元は型の最大値。
/// @tparam T 要素の型
/// @complexity 各演算 $O(1)$
template <class T>
struct Min {
    /// @brief 値型
    /// @complexity 型エイリアスで実行時計算量はない
    using value_type = T;
    /// @brief 冪等であることを示す
    /// @complexity 定数で実行時計算量はない
    static constexpr bool idempotent = true;
    /// @brief 型の最大値を単位元として返す
    /// @complexity $O(1)$
    static constexpr T id() noexcept { return std::numeric_limits<T>::max(); }
    /// @brief 小さい方を返す
    /// @complexity $O(1)$
    static constexpr T op(const T &lhs, const T &rhs) noexcept { return std::min(lhs, rhs); }
};

/// @brief 最大値モノイド
/// @details 単位元は型の最小値。
/// @tparam T 要素の型
/// @complexity 各演算 $O(1)$
template <class T>
struct Max {
    /// @brief 値型
    /// @complexity 型エイリアスで実行時計算量はない
    using value_type = T;
    /// @brief 冪等であることを示す
    /// @complexity 定数で実行時計算量はない
    static constexpr bool idempotent = true;
    /// @brief 型の最小値を単位元として返す
    /// @complexity $O(1)$
    static constexpr T id() noexcept { return std::numeric_limits<T>::lowest(); }
    /// @brief 大きい方を返す
    /// @complexity $O(1)$
    static constexpr T op(const T &lhs, const T &rhs) noexcept { return std::max(lhs, rhs); }
};

/// @brief 最大値モノイド（単位元 0 固定）
/// @details 「何も選ばない」ことを単位元 0 として扱いたい場合に使う（`Max<T>` は単位元が型の最小値）。
/// @tparam T 要素の型
/// @complexity 各演算 $O(1)$
template <class T>
struct MaxZero {
    /// @brief 値型
    /// @complexity 型エイリアスで実行時計算量はない
    using value_type = T;
    /// @brief 冪等であることを示す
    /// @complexity 定数で実行時計算量はない
    static constexpr bool idempotent = true;
    /// @brief 単位元0を返す
    /// @complexity $O(1)$
    static constexpr T id() noexcept { return T(0); }
    /// @brief 大きい方を返す
    /// @complexity $O(1)$
    static constexpr T op(const T &lhs, const T &rhs) noexcept { return std::max(lhs, rhs); }
};

/// @brief 最小値とその位置のモノイド
/// @details 値は `(値, 添字)` の `std::pair`。最小値が複数あれば添字が最小のものを返す（`pair` の辞書式最小）。
///          単位元は `(型の最大値, 添字型の最大値)`。
/// @tparam T 値の型
/// @tparam I 添字の型
/// @complexity 各演算 $O(1)$
template <class T, class I = int>
struct ArgMin {
    /// @brief 値型
    /// @complexity 型エイリアスで実行時計算量はない
    using value_type = std::pair<T, I>;
    /// @brief 冪等であることを示す
    /// @complexity 定数で実行時計算量はない
    static constexpr bool idempotent = true;
    /// @brief 単位元を返す
    /// @complexity $O(1)$
    static constexpr value_type id() { return {std::numeric_limits<T>::max(), std::numeric_limits<I>::max()}; }
    /// @brief 値が小さい方、等しければ添字が小さい方を返す
    /// @complexity $O(1)$
    static constexpr value_type op(const value_type &lhs, const value_type &rhs) { return std::min(lhs, rhs); }
};

/// @brief 最大値とその位置のモノイド
/// @details 値は `(値, 添字)` の `std::pair`。最大値が複数あれば添字が最小のものを返す。
///          単位元は `(型の最小値, 添字型の最大値)`。
/// @tparam T 値の型
/// @tparam I 添字の型
/// @complexity 各演算 $O(1)$
template <class T, class I = int>
struct ArgMax {
    /// @brief 値型
    /// @complexity 型エイリアスで実行時計算量はない
    using value_type = std::pair<T, I>;
    /// @brief 冪等であることを示す
    /// @complexity 定数で実行時計算量はない
    static constexpr bool idempotent = true;
    /// @brief 単位元を返す
    /// @complexity $O(1)$
    static constexpr value_type id() { return {std::numeric_limits<T>::lowest(), std::numeric_limits<I>::max()}; }
    /// @brief 値が大きい方、等しければ添字が小さい方を返す
    /// @complexity $O(1)$
    static constexpr value_type op(const value_type &lhs, const value_type &rhs) {
        if (lhs.first != rhs.first) return lhs.first < rhs.first ? rhs : lhs;
        return lhs.second < rhs.second ? lhs : rhs;
    }
};

/// @brief 最大公約数モノイド
/// @details gcd(0, x) = x なので 0 が単位元。
/// @tparam T 要素の型
/// @complexity `id`は $O(1)$、`op`は $O(\log\min(lhs,rhs))$
template <class T>
struct Gcd {
    /// @brief 値型
    /// @complexity 型エイリアスで実行時計算量はない
    using value_type = T;
    /// @brief 冪等であることを示す
    /// @complexity 定数で実行時計算量はない
    static constexpr bool idempotent = true;
    /// @brief 単位元0を返す
    /// @complexity $O(1)$
    static constexpr T id() noexcept { return T(0); }
    /// @brief 最大公約数を返す
    /// @complexity $O(\log\min(lhs,rhs))$
    static constexpr T op(const T &lhs, const T &rhs) { return std::gcd(lhs, rhs); }
};

/// @brief 最小公倍数モノイド
/// @details lcm(1, x) = x なので 1 が単位元。
/// @tparam T 要素の型
/// @complexity `id`は $O(1)$、`op`は $O(\log\min(lhs,rhs))$
template <class T>
struct Lcm {
    /// @brief 値型
    /// @complexity 型エイリアスで実行時計算量はない
    using value_type = T;
    /// @brief 冪等であることを示す
    /// @complexity 定数で実行時計算量はない
    static constexpr bool idempotent = true;
    /// @brief 単位元1を返す
    /// @complexity $O(1)$
    static constexpr T id() noexcept { return T(1); }
    /// @brief 最小公倍数を返す
    /// @complexity $O(\log\min(lhs,rhs))$
    static constexpr T op(const T &lhs, const T &rhs) { return std::lcm(lhs, rhs); }
};

/// @brief 値と区間長の組
/// @details `Sized` の値型。`T` 1 つからの構築は長さ 1 の要素になる。
/// @tparam M 値のモノイド
/// @complexity 各演算 $O(1)$
template <monoid_type M>
struct SizedValue {
    /// @brief 区間の積
    /// @complexity メンバ変数で実行時計算量はない
    typename M::value_type val;
    /// @brief 区間の長さ
    /// @complexity メンバ変数で実行時計算量はない
    std::int64_t len;

    /// @brief 値 `_val`、長さ `_len` の組を作る
    /// @complexity $O(1)$
    constexpr SizedValue(const typename M::value_type &_val = M::id(), std::int64_t _len = 1) : val(_val), len(_len) {}

    /// @brief 値と長さがともに等しいかを返す
    /// @complexity $O(1)$
    friend constexpr bool operator==(const SizedValue &, const SizedValue &) = default;
};

/// @brief 区間長つきのモノイド
/// @details 値は `monoid::SizedValue<M>`。`LazySegmentTree<monoid::Sized<M>, monoid::Update<T>>`
/// で、任意のモノイドについて区間代入と
///          区間積を扱える（長さ $k$ の区間に `x` を代入すると積は `monoid::pow<M>(x, k)` になる）。
/// @tparam M 値のモノイド
/// @complexity 各演算は `M::op` 1 回
template <monoid_type M>
struct Sized {
    /// @brief 値型
    /// @complexity 型エイリアスで実行時計算量はない
    using value_type = SizedValue<M>;
    /// @brief 長さ 0 の単位元を返す
    /// @complexity $O(1)$
    static constexpr value_type id() { return value_type(M::id(), 0); }
    /// @brief 値が `M` の単位元で長さ `n` の区間の初期値を返す
    /// @details `DynamicLazySegmentTree` が未構築の区間の値に使う。
    /// @complexity $O(1)$
    static constexpr value_type id(std::int64_t n) { return value_type(M::id(), n); }
    /// @brief 値を `M::op` で、長さを和で合成する
    /// @complexity `M::op` 1 回
    static constexpr value_type op(const value_type &lhs, const value_type &rhs) {
        return value_type(M::op(lhs.val, rhs.val), lhs.len + rhs.len);
    }
};

/// @brief 上書きモノイド（後勝ち）
/// @details 値は `std::optional<T>` で、`std::nullopt` が単位元（未設定）。`op(lhs, rhs)` は `lhs` を優先する。
///          `T` の値はすべて代入に使える。
/// @tparam T 代入する値の型
/// @complexity 各演算 $O(1)$
template <class T>
struct Update {
    /// @brief 値型
    /// @complexity 型エイリアスで実行時計算量はない
    using value_type = std::optional<T>;
    /// @brief 未設定 `std::nullopt` を返す
    /// @complexity $O(1)$
    static constexpr value_type id() noexcept { return std::nullopt; }
    /// @brief 新しい上書き値を優先して合成する
    /// @complexity $O(1)$
    static constexpr value_type op(const value_type &lhs, const value_type &rhs) { return lhs ? lhs : rhs; }
};

/// @brief 加算と上下からの切り詰めを合成した関数 $x \mapsto \min(\max(x + a, lo), hi)$
/// @details `Clamp` の値型。$lo \le hi$ を保つ。$lo$ が `std::numeric_limits<T>::lowest()`、$hi$ が
///          `std::numeric_limits<T>::max()` のときは切り詰めないことを表す。
/// @tparam T 値の型
/// @complexity 各演算 $O(1)$
template <class T>
struct ClampValue {
    /// @brief 加える値
    /// @complexity メンバ変数で実行時計算量はない
    T add;
    /// @brief 下限
    /// @complexity メンバ変数で実行時計算量はない
    T lo;
    /// @brief 上限
    /// @complexity メンバ変数で実行時計算量はない
    T hi;

    /// @brief 各成分を等しく比較する
    /// @complexity $O(1)$
    friend constexpr bool operator==(const ClampValue &, const ClampValue &) = default;
};

/// @brief 区間加算・区間 chmin・区間 chmax・区間代入をまとめた作用素モノイド
/// @details 値は `ClampValue<T>`。`op(g, h)` は合成 $g \circ h$（先に h、次に g）。単調非減少な関数なので最小値・
///          最大値と交換でき、`LazySegmentTree<monoid::Min<T>, monoid::Clamp<T>>`
///          などで区間最小値・最大値と組み合わせられる。 作用素は `add`・`chmin`・`chmax`・`update`
///          で作る。作用させる値は単位元以外で初期化すること （型の最大値・最小値に加算すると溢れる）。
/// @tparam T 値の型（符号付き整数か浮動小数点数）
/// @complexity 各演算 $O(1)$
template <class T>
struct Clamp {
    /// @brief 値型
    /// @complexity 型エイリアスで実行時計算量はない
    using value_type = ClampValue<T>;
    /// @brief 恒等関数を返す
    /// @complexity $O(1)$
    static constexpr value_type id() { return {T(0), neg_inf(), pos_inf()}; }
    /// @brief `x` を加える関数を返す
    /// @complexity $O(1)$
    static constexpr value_type add(const T &x) { return {x, neg_inf(), pos_inf()}; }
    /// @brief `x` 以下に切り詰める関数 $\min(\cdot, x)$ を返す
    /// @complexity $O(1)$
    static constexpr value_type chmin(const T &x) { return {T(0), neg_inf(), x}; }
    /// @brief `x` 以上に切り詰める関数 $\max(\cdot, x)$ を返す
    /// @complexity $O(1)$
    static constexpr value_type chmax(const T &x) { return {T(0), x, pos_inf()}; }
    /// @brief 定数 `x` を返す関数を返す
    /// @complexity $O(1)$
    static constexpr value_type update(const T &x) { return {T(0), x, x}; }
    /// @brief 合成 $lhs \circ rhs$（先に rhs、次に lhs を適用）を返す
    /// @complexity $O(1)$
    static constexpr value_type op(const value_type &lhs, const value_type &rhs) {
        T lo = clamp(shift(rhs.lo, lhs.add), lhs.lo, lhs.hi);
        T hi = clamp(shift(rhs.hi, lhs.add), lhs.lo, lhs.hi);
        return {T(rhs.add + lhs.add), lo, hi};
    }

  private:
    static constexpr T neg_inf() { return std::numeric_limits<T>::lowest(); }
    static constexpr T pos_inf() { return std::numeric_limits<T>::max(); }
    // 無限大を表す端点は動かさない
    static constexpr T shift(const T &x, const T &a) { return x == neg_inf() || x == pos_inf() ? x : T(x + a); }
    static constexpr T clamp(const T &x, const T &lo, const T &hi) { return std::min(std::max(x, lo), hi); }
};

/// @brief アフィン変換モノイド
/// @details $f(x) = ax + b$ を `[a, b]` で表す。`op(g, h)` は合成 $g \circ h$（先に h、次に g を適用）で、
///          区間和への作用 `Action<Affine<T>, RangeSum<U>>` を持ち、遅延セグ木などの作用素に使える。
///          セグ木で列の左から順に適用した合成を求めるときは `Rev<Affine<T>>` を使う。
/// @tparam T 係数の型
/// @complexity 各演算 $O(1)$
template <class T>
struct Affine {
    /// @brief 係数pair型
    /// @complexity 型エイリアスで実行時計算量はない
    using P = std::pair<T, T>;
    /// @brief 値型
    /// @complexity 型エイリアスで実行時計算量はない
    using value_type = P;
    /// @brief 恒等変換を返す
    /// @complexity $O(1)$
    static constexpr P id() { return P(multiplicative_identity<T>(), additive_identity<T>()); }
    /// @brief 合成 $lhs \circ rhs$（先に rhs、次に lhs を適用）を返す
    /// @complexity $O(1)$
    static constexpr P op(const P &lhs, const P &rhs) {
        return {lhs.first * rhs.first, lhs.first * rhs.second + lhs.second};
    }
};

/// @brief モノイドの演算順序を反転するアダプタ
/// @details 元の作用は転送しない（合成の順序が逆になるので作用の条件を満たさない）。`Rev<Mul<T>>` だけは右から
///          掛ける作用を和に持つ（行ベクトルに行列を掛ける用途）。
/// @tparam M 元となるモノイド
/// @complexity 元のモノイドの各演算と同じ
template <class M>
struct Rev {
    /// @brief 元のモノイドの値型
    /// @complexity 型エイリアスで実行時計算量はない
    using value_type = typename M::value_type;
    /// @brief 冪等であることを示す
    /// @complexity 定数で実行時計算量はない
    static constexpr bool idempotent = idempotent_monoid<M>;
    /// @brief 元のモノイドの単位元を返す
    /// @complexity $M::id$ と同じ
    static constexpr value_type id() { return M::id(); }
    /// @brief 引数順を逆にして元の演算を適用する
    /// @complexity $M::op$ と同じ
    static constexpr value_type op(const value_type &lhs, const value_type &rhs) { return M::op(rhs, lhs); }
};

/// @brief 2 つのモノイドの直積
/// @details 値は `std::pair` で、単位元と演算を成分ごとに取る。3 つ以上の直積は `Product<M1, Product<M2, M3>>`
///          のように入れ子にする。作用 `act` は持たない（作用素モノイドとして使うときは継承して `act` を足す）。
/// @tparam M1 第 1 成分のモノイド
/// @tparam M2 第 2 成分のモノイド
/// @complexity 各演算は `M1` と `M2` の演算 1 回ずつ
template <monoid_type M1, monoid_type M2>
struct Product {
    /// @brief 値型
    /// @complexity 型エイリアスで実行時計算量はない
    using value_type = std::pair<typename M1::value_type, typename M2::value_type>;
    /// @brief 冪等であることを示す
    /// @complexity 定数で実行時計算量はない
    static constexpr bool idempotent = idempotent_monoid<M1> && idempotent_monoid<M2>;
    /// @brief 成分ごとの単位元の組を返す
    /// @complexity `M1::id` と `M2::id` を 1 回ずつ
    static constexpr value_type id() { return value_type(M1::id(), M2::id()); }
    /// @brief 成分ごとに演算した組を返す
    /// @complexity `M1::op` と `M2::op` を 1 回ずつ
    static constexpr value_type op(const value_type &lhs, const value_type &rhs) {
        return value_type(M1::op(lhs.first, rhs.first), M2::op(lhs.second, rhs.second));
    }
};

/// @brief 置換（$\{0, \dots, n-1\}$ 上の写像）の合成モノイド
/// @details 置換 `p` を長さ $n$ の `std::vector<int>` で表し、配列 `x` に `act(p, x)[i] = x[p[i]]` で作用させる。
///          全単射でない写像（関数グラフの遷移 `p[i]` など）でもそのまま使える。
///          `op(a, b)` は「先に `b`、次に `a` を作用させる」合成で、`act(op(a, b), x) == act(a, act(b, x))` が成り立つ
///          （添字の写像としては `op(a, b)[i] = b[a[i]]`）。単位元は空の vector で表すので、$n$
///          を事前に決めなくてよい。
/// @complexity `op` と `act` は $O(n)$、`id` は $O(1)$
struct Permutation {
    /// @brief 値型
    /// @complexity 型エイリアスで実行時計算量はない
    using value_type = std::vector<int>;
    /// @brief 恒等置換（空の vector）を返す
    /// @complexity $O(1)$
    static value_type id() { return {}; }
    /// @brief 先に `rhs`、次に `lhs` を作用させる置換を返す
    /// @complexity $O(n)$
    static value_type op(const value_type &lhs, const value_type &rhs) {
        if (lhs.empty()) return rhs;
        if (rhs.empty()) return lhs;
        value_type res(lhs.size());
        for (std::size_t i = 0; i < lhs.size(); ++i) res[i] = rhs[lhs[i]];
        return res;
    }
    /// @brief 配列 `rhs` を置換 `lhs` で並べ替えた `res[i] = rhs[lhs[i]]` を返す
    /// @complexity $O(n)$
    template <class U>
    static std::vector<U> act(const value_type &lhs, const std::vector<U> &rhs) {
        if (lhs.empty()) return rhs;
        std::vector<U> res(lhs.size());
        for (std::size_t i = 0; i < lhs.size(); ++i) res[i] = rhs[lhs[i]];
        return res;
    }
};

/// @brief 最大部分配列和の計算に使う値
/// @details `MaxSubarraySum` の値型。空でない連続部分列だけを考える。`T` 1 つからの構築は長さ 1 の列になる。
///          空の列（単位元）では `prefix`・`suffix`・`best` が $-\infty$（`std::numeric_limits<T>::lowest()`）
/// @tparam T 値の型
/// @complexity 各演算 $O(1)$
template <class T>
struct MaxSubarraySumValue {
    /// @brief 列の総和
    /// @complexity メンバ変数で実行時計算量はない
    T sum;
    /// @brief 空でない接頭辞の和の最大値
    /// @complexity メンバ変数で実行時計算量はない
    T prefix;
    /// @brief 空でない接尾辞の和の最大値
    /// @complexity メンバ変数で実行時計算量はない
    T suffix;
    /// @brief 空でない連続部分列の和の最大値
    /// @complexity メンバ変数で実行時計算量はない
    T best;

    /// @brief 1 要素 `x` の列を表す値を作る
    /// @complexity $O(1)$
    constexpr MaxSubarraySumValue(const T &x = T(0)) : sum(x), prefix(x), suffix(x), best(x) {}
    /// @brief 各成分を指定して作る
    /// @complexity $O(1)$
    constexpr MaxSubarraySumValue(const T &_sum, const T &_prefix, const T &_suffix, const T &_best)
        : sum(_sum), prefix(_prefix), suffix(_suffix), best(_best) {}

    /// @brief 全成分が等しいかを返す
    /// @complexity $O(1)$
    friend constexpr bool operator==(const MaxSubarraySumValue &, const MaxSubarraySumValue &) = default;
};

/// @brief 最大部分配列和のモノイド
/// @details 値は `MaxSubarraySumValue<T>`。区間積の `best` が、区間の空でない連続部分列の和の最大値になる。
///          有限の値どうしの和は `T` に収まる必要がある
/// @tparam T 値の型
/// @complexity 各演算 $O(1)$
template <class T>
struct MaxSubarraySum {
    /// @brief 値型
    /// @complexity 型エイリアスで実行時計算量はない
    using value_type = MaxSubarraySumValue<T>;
    /// @brief 空の列を表す単位元を返す
    /// @complexity $O(1)$
    static constexpr value_type id() { return value_type(T(0), neg_inf(), neg_inf(), neg_inf()); }
    /// @brief 列 `lhs` の後ろに列 `rhs` をつないだ列の値を返す
    /// @complexity $O(1)$
    static constexpr value_type op(const value_type &lhs, const value_type &rhs) {
        return value_type(lhs.sum + rhs.sum, std::max(lhs.prefix, add(lhs.sum, rhs.prefix)),
                          std::max(rhs.suffix, add(lhs.suffix, rhs.sum)),
                          std::max({lhs.best, rhs.best, add(lhs.suffix, rhs.prefix)}));
    }

  private:
    static constexpr T neg_inf() { return std::numeric_limits<T>::lowest(); }
    static constexpr T add(const T &x, const T &y) { return x == neg_inf() || y == neg_inf() ? neg_inf() : x + y; }
};

/// @brief 文字列の連結に対応するローリングハッシュのモノイド
/// @details 値は `(ハッシュ, base^長さ)` の `std::pair`。`op(lhs, rhs)` は文字列 `lhs` の後ろに `rhs` をつないだもの。
///          1 文字の値は `make(c, base)` で作る。ハッシュは同じ `base` の `::RollingHash::get`
///          （`string/rolling_hash.hpp`）と一致する。`SegmentTree` と組み合わせると、1 文字ずつ書き換えながら
///          部分文字列のハッシュを求められる。
/// @complexity 各演算は `HashInt` の演算 $O(1)$ 回
struct RollingHash {
    /// @brief 値型
    /// @complexity 型エイリアスで実行時計算量はない
    using value_type = std::pair<HashInt, HashInt>;
    /// @brief 空文字列 `(0, 1)` を返す
    /// @complexity $O(1)$
    static constexpr value_type id() { return {HashInt(0), HashInt(1)}; }
    /// @brief 連結した文字列の値を返す
    /// @complexity $O(1)$
    static constexpr value_type op(const value_type &lhs, const value_type &rhs) {
        return {lhs.first * rhs.second + rhs.first, lhs.second * rhs.second};
    }
    /// @brief 1 文字 `c` の値を基数 `base` で作る
    /// @complexity $O(1)$
    static constexpr value_type make(char c, HashInt base) { return {HashInt(c), base}; }
};

namespace internal {

// `S` が `Ms` のいずれかを型引数 1 つで実体化した型か
template <class S, template <class> class... Ms>
inline constexpr bool is_instance_of_any = false;
template <template <class> class M, class U, template <class> class... Ms>
inline constexpr bool is_instance_of_any<M<U>, Ms...> = (std::is_same_v<M<U>, Ms<U>> || ...);

}  // namespace internal

/// @brief 各要素への加算の、最小値・最大値への作用
/// @details 加算は単調なので最小値・最大値と交換する。単位元（型の最大値・最小値）に加えると溢れるので、作用させる
///          要素は単位元以外で初期化すること。
/// @tparam T 加える値の型
/// @tparam S `Min<U>` か `Max<U>`
/// @complexity $O(1)$
template <class T, class S>
requires internal::is_instance_of_any<S, Min, Max>
struct Action<Add<T>, S> {
    /// @brief 各要素に `a` を加える
    /// @complexity $O(1)$
    static constexpr typename S::value_type act(const T &a, const typename S::value_type &x) { return a + x; }
};

/// @brief 各要素への加算の、区間和への作用
/// @tparam T 加える値の型
/// @tparam U 和と長さの型
/// @complexity $O(1)$
template <class T, class U>
struct Action<Add<T>, RangeSum<U>> {
    /// @brief 各要素に `a` を加える（和は `a` の長さ倍だけ増える）
    /// @complexity $O(1)$
    static constexpr RangeSumValue<U> act(const T &a, const RangeSumValue<U> &x) {
        return RangeSumValue<U>(x.sum + a * x.len, x.len);
    }
};

/// @brief 各要素への加算の、最小値とその個数への作用
/// @details 最小値だけが変わる。単位元の最小値は型の最大値なので、作用させる要素は単位元以外で初期化すること。
/// @tparam T 加える値の型
/// @tparam U 最小値の型
/// @tparam C 個数の型
/// @complexity $O(1)$
template <class T, class U, class C>
struct Action<Add<T>, MinCount<U, C>> {
    /// @brief 各要素に `a` を加える
    /// @complexity $O(1)$
    static constexpr MinCountValue<U, C> act(const T &a, const MinCountValue<U, C> &x) {
        return MinCountValue<U, C>(x.min + a, x.count);
    }
};

/// @brief 各要素への乗算の、和への作用
/// @tparam T 掛ける値の型
/// @tparam U 和の型
/// @complexity `T` の乗算 1 回
template <class T, class U>
struct Action<Mul<T>, Add<U>> {
    /// @brief 各要素に左から `a` を掛ける
    /// @complexity `T` の乗算 1 回
    static constexpr U act(const T &a, const U &x) { return a * x; }
};

/// @brief 各要素への右からの乗算の、和への作用
/// @details `Rev<Mul<T>>` の合成 `op(a, b)` は `b * a` なので、右から掛ける作用の条件を満たす。行ベクトルの和
///          `Add<std::array<U, N>>` に行列を右から掛ける用途に使う。
/// @tparam T 掛ける値の型
/// @tparam U 和の型
/// @complexity `T` の乗算 1 回
template <class T, class U>
struct Action<Rev<Mul<T>>, Add<U>> {
    /// @brief 各要素に右から `a` を掛ける
    /// @complexity `T` の乗算 1 回
    static constexpr U act(const T &a, const U &x) { return x * a; }
};

/// @brief 各要素への乗算の、区間和への作用
/// @tparam T 掛ける値の型
/// @tparam U 和と長さの型
/// @complexity $O(1)$
template <class T, class U>
struct Action<Mul<T>, RangeSum<U>> {
    /// @brief 各要素に左から `a` を掛ける
    /// @complexity $O(1)$
    static constexpr RangeSumValue<U> act(const T &a, const RangeSumValue<U> &x) {
        return RangeSumValue<U>(a * x.sum, x.len);
    }
};

/// @brief 各要素への chmin の、最小値・最大値への作用
/// @details $\min(a, \cdot)$ は単調なので最小値・最大値と交換する。
/// @tparam T 上限の型
/// @tparam S `Min<U>` か `Max<U>`
/// @complexity $O(1)$
template <class T, class S>
requires internal::is_instance_of_any<S, Min, Max>
struct Action<Min<T>, S> {
    /// @brief 各要素を `a` 以下に切り詰める
    /// @complexity $O(1)$
    static constexpr typename S::value_type act(const T &a, const typename S::value_type &x) {
        return std::min(typename S::value_type(a), x);
    }
};

/// @brief 各要素への chmax の、最小値・最大値への作用
/// @details $\max(a, \cdot)$ は単調なので最小値・最大値と交換する。
/// @tparam T 下限の型
/// @tparam S `Min<U>` か `Max<U>`
/// @complexity $O(1)$
template <class T, class S>
requires internal::is_instance_of_any<S, Min, Max>
struct Action<Max<T>, S> {
    /// @brief 各要素を `a` 以上に切り詰める
    /// @complexity $O(1)$
    static constexpr typename S::value_type act(const T &a, const typename S::value_type &x) {
        return std::max(typename S::value_type(a), x);
    }
};

/// @brief 各要素への加算と切り詰めの、最小値・最大値への作用
/// @details `Clamp` の関数は単調なので最小値・最大値と交換する。単位元（型の最大値・最小値）に加えると溢れるので、
///          作用させる要素は単位元以外で初期化すること。
/// @tparam T 値の型
/// @tparam S `Min<U>` か `Max<U>`
/// @complexity $O(1)$
template <class T, class S>
requires internal::is_instance_of_any<S, Min, Max>
struct Action<Clamp<T>, S> {
    /// @brief 各要素に関数 `a` を適用する
    /// @complexity $O(1)$
    static constexpr typename S::value_type act(const ClampValue<T> &a, const typename S::value_type &x) {
        return typename S::value_type(std::min(std::max(T(x + a.add), a.lo), a.hi));
    }
};

/// @brief 各要素へのビット積の、ビット積・ビット和への作用
/// @details ビット積はビット積・ビット和に分配する。
/// @tparam T マスクの型
/// @tparam S `And<U>` か `Or<U>`
/// @complexity $O(1)$
template <class T, class S>
requires internal::is_instance_of_any<S, And, Or>
struct Action<And<T>, S> {
    /// @brief 各要素と `a` のビット積を取る
    /// @complexity $O(1)$
    static constexpr typename S::value_type act(const T &a, const typename S::value_type &x) { return a & x; }
};

/// @brief 各要素へのビット和の、ビット積・ビット和への作用
/// @details ビット和はビット積・ビット和に分配する。
/// @tparam T マスクの型
/// @tparam S `And<U>` か `Or<U>`
/// @complexity $O(1)$
template <class T, class S>
requires internal::is_instance_of_any<S, And, Or>
struct Action<Or<T>, S> {
    /// @brief 各要素と `a` のビット和を取る
    /// @complexity $O(1)$
    static constexpr typename S::value_type act(const T &a, const typename S::value_type &x) { return a | x; }
};

/// @brief 各要素への代入の、冪等なモノイドへの作用
/// @details 冪等なので、区間をすべて `a` にした積は `a` になる。
/// @tparam T 代入する値の型
/// @tparam S 冪等なモノイド（`Min`・`Max`・`Gcd` など）
/// @complexity $O(1)$
template <class T, idempotent_monoid S>
requires std::constructible_from<typename S::value_type, const T &>
struct Action<Update<T>, S> {
    /// @brief 未設定でなければ各要素を `a` で上書きする
    /// @complexity $O(1)$
    static constexpr typename S::value_type act(const std::optional<T> &a, const typename S::value_type &x) {
        return a ? typename S::value_type(*a) : x;
    }
};

/// @brief 各要素への代入の、区間和への作用
/// @tparam T 代入する値の型
/// @tparam U 和と長さの型
/// @complexity $O(1)$
template <class T, class U>
requires std::constructible_from<U, const T &>
struct Action<Update<T>, RangeSum<U>> {
    /// @brief 未設定でなければ各要素を `a` で上書きする
    /// @complexity $O(1)$
    static constexpr RangeSumValue<U> act(const std::optional<T> &a, const RangeSumValue<U> &x) {
        return a ? RangeSumValue<U>(U(*a) * x.len, x.len) : x;
    }
};

/// @brief 各要素への代入の、任意のモノイドの区間積への作用
/// @tparam T 代入する値の型
/// @tparam M 値のモノイド
/// @complexity 区間長を $k$ として `M::op` を $O(\log k)$ 回
template <class T, class M>
requires std::constructible_from<typename M::value_type, const T &>
struct Action<Update<T>, Sized<M>> {
    /// @brief 未設定でなければ各要素を `a` で上書きする
    /// @complexity 区間長を $k$ として `M::op` を $O(\log k)$ 回
    static constexpr SizedValue<M> act(const std::optional<T> &a, const SizedValue<M> &x) {
        return a ? SizedValue<M>(monoid::pow<M>(typename M::value_type(*a), x.len), x.len) : x;
    }
};

/// @brief 各要素へのアフィン変換の、区間和への作用
/// @tparam T 係数の型
/// @tparam U 和と長さの型
/// @complexity $O(1)$
template <class T, class U>
struct Action<Affine<T>, RangeSum<U>> {
    /// @brief 各要素にアフィン変換 `a` を適用する
    /// @complexity $O(1)$
    static constexpr RangeSumValue<U> act(const std::pair<T, T> &a, const RangeSumValue<U> &x) {
        return RangeSumValue<U>(a.first * x.sum + a.second * x.len, x.len);
    }
};

}  // namespace monoid
