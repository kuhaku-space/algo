// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/queue_operate_all_composite
#include <iostream>
#include "algebra/monoid.hpp"
#include "data_structure/sliding_window_aggregation.hpp"
#include "number_theory/modint.hpp"

using Mint = Modint998;

int main(void) {
    int q;
    std::cin >> q;
    SlidingWindowAggregation<monoid::Affine<Mint>> swag;
    while (q--) {
        int c;
        std::cin >> c;
        if (c == 0) {
            int a, b;
            std::cin >> a >> b;
            swag.emplace({a, b});
        } else if (c == 1) {
            swag.pop();
        } else {
            int x;
            std::cin >> x;
            auto p = swag.fold();
            std::cout << (p.first * x + p.second) << '\n';
        }
    }

    return 0;
}
