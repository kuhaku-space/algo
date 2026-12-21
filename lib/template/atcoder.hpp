#pragma once
#include "template/template.hpp"
#include "template/sonic.hpp"
#include "template/vector.hpp"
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
template <class T, class U>
std::ostream &operator<<(std::ostream &os, const std::pair<T, U> &p) {
    return os << '(' << p.first << ',' << p.second << ')';
}
// 要素を空白区切りで出す。vector<vector<T>> のように要素も vector なら改行で区切る。
template <class T>
std::ostream &operator<<(std::ostream &os, const std::vector<T> &v) {
    constexpr char sep = std::ranges::range<T> && !std::is_convertible_v<T, std::string_view> ? '\n' : ' ';
    for (auto it = v.begin(); it != v.end(); ++it) {
        if (it != v.begin()) os << sep;
        os << *it;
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
// co(a, b, c) は空白区切りで出して改行する。co() は改行だけを出す。
inline void co() { std::cout << '\n'; }
template <class Head, class... Tail>
void co(Head &&head, Tail &&...tail) {
    if constexpr (sizeof...(tail) == 0) std::cout << head << '\n';
    else std::cout << head << ' ', co(std::forward<Tail>(tail)...);
}
template <class Head, class... Tail>
void ce(Head &&head, Tail &&...tail) {
    if constexpr (sizeof...(tail) == 0) std::cerr << head << '\n';
    else std::cerr << head << ' ', ce(std::forward<Tail>(tail)...);
}
void Yes(bool is_correct = true) { std::cout << (is_correct ? "Yes\n" : "No\n"); }
void No(bool is_not_correct = true) { Yes(!is_not_correct); }
void YES(bool is_correct = true) { std::cout << (is_correct ? "YES\n" : "NO\n"); }
void NO(bool is_not_correct = true) { YES(!is_not_correct); }
void Takahashi(bool is_correct = true) { std::cout << (is_correct ? "Takahashi" : "Aoki") << '\n'; }
void Aoki(bool is_not_correct = true) { Takahashi(!is_not_correct); }
