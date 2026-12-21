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
// sorted(v) は v を昇順に並べたコピーを返し、v は変えない。rsorted は降順、uniqued は昇順に並べて重複を除く。
template <std::ranges::random_access_range R>
constexpr R sorted(R v) {
    Sort >> v;
    return v;
}
template <std::ranges::random_access_range R>
constexpr R rsorted(R v) {
    RSort >> v;
    return v;
}
template <std::ranges::random_access_range R>
constexpr R uniqued(R v) {
    Uniq >> v;
    return v;
}
// 入出力をまとめたオブジェクト。main の前に入出力を速くし、小数を固定小数点で 20 桁出すようにする。
// io.input(a, b) は a, b を読み、io.println(a, b) は空白区切りで出して改行する。io.debug は標準エラー出力に出す。
// io.input_index は 1-indexed の添字を読んで 0-indexed にし（整数から 1 を引く）、
// io.println_index は 0-indexed の添字を 1-indexed にして出す（整数に 1 を足す）。
// 1 を足し引きするのは bool・char 以外の整数だけで、文字列や小数はそのまま読み書きする。
// pair・tuple は整数の要素がすべて変わるので、(u, v, w) の辺に使うと重みも変わる。
// vector・set・array・map などの範囲、pair・tuple、それらの入れ子も読み書きできる。
// 出すときは範囲・pair・tuple を空白区切りにし、vector<vector<T>> のように要素も範囲なら改行で区切る。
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

    template <class... Ts>
    void input(Ts &...a) const {
        (read(std::cin, a, 0), ...);
    }
    template <class... Ts>
    void input_index(Ts &...a) const {
        (read(std::cin, a, -1), ...);
    }
    // 引数なしなら改行だけを出す。
    template <class... Ts>
    void println(const Ts &...a) const {
        print_joined(std::cout, 0, a...) << '\n';
    }
    template <class... Ts>
    void println_index(const Ts &...a) const {
        print_joined(std::cout, 1, a...) << '\n';
    }
    template <class... Ts>
    void debug(const Ts &...a) const {
        print_joined(std::cerr, 0, a...) << '\n';
    }

    // ok なら Yes、そうでなければ No を出す。no は逆。YES・NO は大文字で、takahashi・aoki は Takahashi か Aoki を出す。
    void yes(bool ok = true) const { println(ok ? "Yes" : "No"); }
    void no(bool ok = true) const { yes(!ok); }
    void YES(bool ok = true) const { println(ok ? "YES" : "NO"); }
    void NO(bool ok = true) const { YES(!ok); }
    void takahashi(bool ok = true) const { println(ok ? "Takahashi" : "Aoki"); }
    void aoki(bool ok = true) const { takahashi(!ok); }

  private:
    // 1-indexed と 0-indexed の変換で shift を足す整数。
    template <class T>
    static constexpr bool is_index = std::integral<T> && !std::same_as<T, bool> && !std::same_as<T, char>;
    // x を読み、整数には shift を足す。>> で読めない範囲・pair・tuple は要素ごとに読む。
    template <class T>
    static void read(std::istream &is, T &x, [[maybe_unused]] int shift) {
        if constexpr (requires { is >> x; }) {
            is >> x;
            if constexpr (is_index<T>) x += shift;
        } else if constexpr (std::ranges::range<T>) {
            for (auto &e : x) read(is, e, shift);
        } else {
            std::apply([&](auto &...e) { (read(is, e, shift), ...); }, x);
        }
    }
    // x を出し、整数には shift を足す。<< で出せない範囲・pair・tuple は要素ごとに出す。
    template <class T>
    static void write(std::ostream &os, const T &x, [[maybe_unused]] int shift) {
        if constexpr (is_index<T>) {
            os << x + shift;
        } else if constexpr (requires { os << x; }) {
            os << x;
        } else if constexpr (std::ranges::range<const T>) {
            using E = std::ranges::range_value_t<const T>;
            constexpr bool nested = !requires(const E &e) { os << e; } && std::ranges::range<const E>;
            bool first = true;
            for (const auto &e : x) {
                if (!first) os << (nested ? '\n' : ' ');
                first = false;
                write(os, e, shift);
            }
        } else {
            std::apply([&](const auto &...e) { print_joined(os, shift, e...); }, x);
        }
    }
    template <class... Ts>
    static std::ostream &print_joined(std::ostream &os, [[maybe_unused]] int shift, const Ts &...a) {
        [[maybe_unused]] bool first = true;
        ((first ? os : os << ' ', write(os, a, shift), first = false), ...);
        return os;
    }
};
inline IO io;
// INT(n, m); のように宣言と入力をまとめて書く。VEC(int, a, n); は長さ n の vector<int> a を読む。
// VEC の型に , を含むとき（pair<int, int> など）は using で別名を付けて渡す。
#define INT(...)     \
    int __VA_ARGS__; \
    io.input(__VA_ARGS__)
#define LL(...)     \
    ll __VA_ARGS__; \
    io.input(__VA_ARGS__)
#define STR(...)             \
    std::string __VA_ARGS__; \
    io.input(__VA_ARGS__)
#define VEC(type, name, size)     \
    std::vector<type> name(size); \
    io.input(name)
