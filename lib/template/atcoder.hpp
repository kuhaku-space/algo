#pragma once
#include <bits/stdc++.h>
// rep は引数の数でオーバーロードする: rep(i, n) は [0, n)、rep(i, l, r) は [l, r)。
// __VA_ARGS__ を (a, b, c, NAME, ...) に流し、4 番目のトークンで呼ぶマクロを選ぶ。
#define OVERLOAD_REP(a, b, c, NAME, ...) NAME
#define rep(...) OVERLOAD_REP(__VA_ARGS__, rep3, rep2)(__VA_ARGS__)
#define rep2(i, n) for (int i = 0; i < int(n); ++i)
#define rep3(i, l, r) for (int i = int(l); i < int(r); ++i)
#define repn(i, n) for (int i = 1; i < int(n) + 1; ++i)
// repr は rep を逆順にしたもの: repr(i, n) は [0, n)、repr(i, l, r) は [l, r) を大きい方から回す。
#define repr(...) OVERLOAD_REP(__VA_ARGS__, repr3, repr2)(__VA_ARGS__)
#define repr2(i, n) for (int i = int(n) - 1; i >= 0; --i)
#define repr3(i, l, r) for (int i = int(r) - 1; i >= int(l); --i)
#define repnr(i, n) for (int i = int(n); i >= 1; --i)
#define all(s) (s).begin(), (s).end()
#define rall(s) (s).rbegin(), (s).rend()
using namespace std;
using ll = std::int64_t;
using ull = std::uint64_t;
using ld = long double;
// a より b が大きければ a = b として true を返す。b は a の型に変換してから比べるので chmax(p, {x, y}) とも書ける。
template <class T>
constexpr bool chmax(T &a, const std::type_identity_t<T> &b) {
    return a < b ? a = b, true : false;
}
// a より b が小さければ a = b として true を返す。
template <class T>
constexpr bool chmin(T &a, const std::type_identity_t<T> &b) {
    return b < a ? a = b, true : false;
}
// chmax(a, b, c, ...) は a を b, c, ... の最大値で更新し、更新したら true を返す。chmin も同様。
template <class T, class... Us>
requires(sizeof...(Us) >= 2)
constexpr bool chmax(T &a, const Us &...bs) {
    bool updated = false;
    ((updated |= chmax(a, bs)), ...);
    return updated;
}
template <class T, class... Us>
requires(sizeof...(Us) >= 2)
constexpr bool chmin(T &a, const Us &...bs) {
    bool updated = false;
    ((updated |= chmin(a, bs)), ...);
    return updated;
}
// 2 つ足しても溢れない大きな値。inf<int> は 1073741823、inf<std::int64_t> は 4611686018427387903。
template <class T>
constexpr T inf = std::numeric_limits<T>::max() / 2;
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
// 入れ子になった型どうしで呼び合うので、定義の前にすべて宣言する。
template <class T, class U>
std::istream &operator>>(std::istream &is, std::pair<T, U> &p);
template <class... Ts>
std::istream &operator>>(std::istream &is, std::tuple<Ts...> &t);
template <class T, std::size_t N>
std::istream &operator>>(std::istream &is, std::array<T, N> &a);
template <class T>
std::istream &operator>>(std::istream &is, std::vector<T> &v);
template <class T, class U>
std::istream &operator>>(std::istream &is, std::pair<T, U> &p) {
    return is >> p.first >> p.second;
}
template <class... Ts>
std::istream &operator>>(std::istream &is, std::tuple<Ts...> &t) {
    std::apply([&](auto &...e) { (is >> ... >> e); }, t);
    return is;
}
template <class T, std::size_t N>
std::istream &operator>>(std::istream &is, std::array<T, N> &a) {
    for (T &e : a) is >> e;
    return is;
}
template <class T>
std::istream &operator>>(std::istream &is, std::vector<T> &v) {
    for (T &e : v) is >> e;
    return is;
}
namespace internal {
// 要素を並べて出す範囲。文字列は標準の出力に任せる。
template <class T>
concept printable_range = std::ranges::input_range<T> && !std::is_convertible_v<const T &, std::string_view>;
}  // namespace internal
// pair・tuple・範囲は要素を空白区切りで出す。vector<vector<T>> のように要素も範囲なら改行で区切る。
// 入れ子になった型どうしで呼び合うので、定義の前にすべて宣言する。
template <class T, class U>
std::ostream &operator<<(std::ostream &os, const std::pair<T, U> &p);
template <class... Ts>
std::ostream &operator<<(std::ostream &os, const std::tuple<Ts...> &t);
template <internal::printable_range R>
std::ostream &operator<<(std::ostream &os, const R &r);
namespace internal {
template <class... Ts>
std::ostream &print_joined(std::ostream &os, const Ts &...a) {
    [[maybe_unused]] bool first = true;
    (((first ? os : os << ' ') << a, first = false), ...);
    return os;
}
}  // namespace internal
template <class T, class U>
std::ostream &operator<<(std::ostream &os, const std::pair<T, U> &p) {
    return os << p.first << ' ' << p.second;
}
template <class... Ts>
std::ostream &operator<<(std::ostream &os, const std::tuple<Ts...> &t) {
    return std::apply([&](const auto &...e) -> std::ostream & { return internal::print_joined(os, e...); }, t);
}
template <internal::printable_range R>
std::ostream &operator<<(std::ostream &os, const R &r) {
    constexpr char sep = internal::printable_range<std::ranges::range_value_t<R>> ? '\n' : ' ';
    bool first = true;
    for (const auto &e : r) {
        if (!first) os << sep;
        first = false;
        os << e;
    }
    return os;
}
// INT(n, m); のように宣言と入力をまとめて書く。VEC(int, a, n); は長さ n の vector<int> a を読む。
// VEC の型に , を含むとき（pair<int, int> など）は using で別名を付けて渡す。
template <class... Ts>
void input(Ts &...a) {
    (std::cin >> ... >> a);
}
#define INT(...)     \
    int __VA_ARGS__; \
    input(__VA_ARGS__)
#define LL(...)     \
    ll __VA_ARGS__; \
    input(__VA_ARGS__)
#define STR(...)             \
    std::string __VA_ARGS__; \
    input(__VA_ARGS__)
#define VEC(type, name, size)     \
    std::vector<type> name(size); \
    input(name)
// 出力をまとめたオブジェクト。main の前に入出力を速くし、小数を固定小数点で 20 桁出すようにする。
// io.println(a, b, c) は空白区切りで出して改行し、io.debug は同じ形で標準エラー出力に出す。
// 範囲（vector・set・array・map など）・pair・tuple も空白区切りで出す。
struct IO {
    IO() {
        std::ios::sync_with_stdio(false);
        std::cin.tie(nullptr);
        std::cout << std::fixed << std::setprecision(20);
    }

    // インタラクティブ問題用: 入力を読む前に出力を flush する。
    void interactive() const { std::cin.tie(&std::cout); }
    // 小数を出す桁数を n にする。
    void precision(int n) const { std::cout << std::setprecision(n); }

    // 引数なしなら改行だけを出す。
    template <class... Ts>
    void println(const Ts &...a) const {
        internal::print_joined(std::cout, a...) << '\n';
    }
    template <class... Ts>
    void debug(const Ts &...a) const {
        internal::print_joined(std::cerr, a...) << '\n';
    }

    // ok なら Yes、そうでなければ No を出す。no は逆。YES・NO は大文字で、takahashi・aoki は Takahashi か Aoki を出す。
    void yes(bool ok = true) const { println(ok ? "Yes" : "No"); }
    void no(bool ok = true) const { yes(!ok); }
    void YES(bool ok = true) const { println(ok ? "YES" : "NO"); }
    void NO(bool ok = true) const { YES(!ok); }
    void takahashi(bool ok = true) const { println(ok ? "Takahashi" : "Aoki"); }
    void aoki(bool ok = true) const { takahashi(!ok); }
};
inline IO io;
