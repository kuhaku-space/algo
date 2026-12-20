// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/tree_path_composite_sum
#include <iostream>
#include <utility>
#include <vector>
#include "algebra/monoid.hpp"
#include "graph/edge_input.hpp"
#include "graph/graph.hpp"
#include "graph/rerooting.hpp"
#include "number_theory/modint.hpp"

using Mint = Modint998;

template <class T, class U>
std::istream &operator>>(std::istream &is, std::pair<T, U> &p) {
    return is >> p.first >> p.second;
}

struct Monoid : monoid::Product<monoid::Add<Mint>, monoid::Add<Mint>> {
    using T = value_type;

    template <class U>
    static constexpr T f(const T &v, U u) {
        return {u.first * v.first + u.second * v.second, v.second};
    }

    template <class U>
    static constexpr T g(const T &v, U u) {
        return {v.first + u, v.second + 1};
    }
};

int main(void) {
    int n;
    std::cin >> n;
    std::vector<Mint> a(n);
    for (auto &e : a) std::cin >> e;
    auto g = EdgeInput<std::pair<Mint, Mint>>(n - 1, 0).to_undirected<ListGraph>(n);
    Rerooting<Monoid, UndirectedListGraph<std::pair<Mint, Mint>>, Mint> rr(g, a);
    std::vector<Mint> ans;
    for (int i = 0; i < n; ++i) ans.emplace_back(rr[i].first);
    for (int i = 0; i < (int)ans.size(); ++i) std::cout << ans[i] << (i == (int)ans.size() - 1 ? '\n' : ' ');

    return 0;
}
