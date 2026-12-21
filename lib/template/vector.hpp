#pragma once
#include <algorithm>
#include <functional>
#include <ranges>
#include <tuple>

namespace internal {
// x の値すべてに f を適用する。範囲・pair・tuple の中へは再帰的に入る。
template <class T, class F>
constexpr void for_each_leaf(T &x, const F &f) {
    if constexpr (std::ranges::range<T>) {
        for (auto &&e : x) for_each_leaf(e, f);
    } else if constexpr (requires { std::tuple_size<T>::value; }) {
        std::apply([&](auto &...e) { (for_each_leaf(e, f), ...); }, x);
    } else {
        f(x);
    }
}
}  // namespace internal

// Inc >> a >> b で a, b の値をすべて 1 増やす。Dec は 1 減らす。
// 整数単体、vector・array などの範囲、pair・tuple、それらの入れ子に使える（vector<pair<int, int>> の辺など）。
// pair・tuple は全要素が変わるので、(u, v, w) の辺に使うと重みも変わる。
struct increment_impl {
    template <class T>
    constexpr const increment_impl &operator>>(T &x) const {
        internal::for_each_leaf(x, [](auto &e) { ++e; });
        return *this;
    }
};
inline constexpr increment_impl Inc;
struct decrement_impl {
    template <class T>
    constexpr const decrement_impl &operator>>(T &x) const {
        internal::for_each_leaf(x, [](auto &e) { --e; });
        return *this;
    }
};
inline constexpr decrement_impl Dec;
// Sort >> v で v を昇順に、RSort >> v で降順に並べる。vector・string・array などに使える。
struct sort_impl {
    template <std::ranges::random_access_range R>
    constexpr const sort_impl &operator>>(R &v) const {
        std::ranges::sort(v);
        return *this;
    }
};
inline constexpr sort_impl Sort;
struct reverse_sort_impl {
    template <std::ranges::random_access_range R>
    constexpr const reverse_sort_impl &operator>>(R &v) const {
        std::ranges::sort(v, std::greater{});
        return *this;
    }
};
inline constexpr reverse_sort_impl RSort;
// Uniq >> v で v を昇順に並べ、重複を取り除く。vector・string などに使える。
struct unique_impl {
    template <std::ranges::random_access_range R>
    constexpr const unique_impl &operator>>(R &v) const {
        std::ranges::sort(v);
        v.erase(std::ranges::unique(v).begin(), v.end());
        return *this;
    }
};
inline constexpr unique_impl Uniq;
