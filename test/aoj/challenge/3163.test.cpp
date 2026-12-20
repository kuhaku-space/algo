// competitive-verifier: PROBLEM https://onlinejudge.u-aizu.ac.jp/problems/3163
#include <cstdint>
#include <iostream>
#include <utility>
#include "algebra/monoid.hpp"
#include "graph/edge_input.hpp"
#include "graph/rerooting.hpp"

struct Monoid : monoid::Product<monoid::Add<std::int64_t>, monoid::Add<std::int64_t>> {
    using T = value_type;

    template <class U>
    static constexpr T f(const T &v, U) {
        return {v.first + v.second, v.second};
    }

    template <class U>
    static constexpr T g(const T &v, U u) {
        return {v.first, v.second + u};
    }
};

int main(void) {
    int n;
    std::cin >> n;
    std::vector<std::int64_t> a(n);
    for (auto &e : a) std::cin >> e;
    EdgeInput<void> ei(n - 1);
    auto g = ei.to_undirected(n);

    Rerooting<Monoid, UndirectedCsrGraph<void>, std::int64_t> rr(g, a);
    for (int i = 0; i < n; ++i) std::cout << rr[i].first << '\n';

    return 0;
}
