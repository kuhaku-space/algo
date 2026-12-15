// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/rational_approximation
#include <cstdint>
#include <iostream>
#include <numeric>
#include "number_theory/stern_brocot_tree.hpp"

using Fraction = SternBrocotTree::fraction;

int main(void) {
    std::cin.tie(nullptr);
    std::ios::sync_with_stdio(false);
    int t;
    std::cin >> t;
    while (t--) {
        std::int64_t n, x, y;
        std::cin >> n >> x >> y;
        std::int64_t g = std::gcd(x, y);
        x /= g, y /= g;
        // x/y へ向かうパスを、ノードの分子・分母が n を超えない所まで降りる。
        // 止まったノードの値と、進めなかった側の区間端が答えになる。
        SternBrocotTree node;
        Fraction lo(0, 1), hi(1, 0);
        bool reached = true;
        for (auto [c, k] : SternBrocotTree::encode(Fraction(x, y))) {
            auto [l, h] = node.range();
            // 移動先の値は c == 'R' なら l + (j + 1) h、'L' なら (j + 1) l + h
            Fraction base = c == 'R' ? l : h, step = c == 'R' ? h : l;
            std::int64_t j = k;
            if (step.p > 0) j = std::min(j, (n - base.p) / step.p - 1);
            if (step.q > 0) j = std::min(j, (n - base.q) / step.q - 1);
            node = c == 'R' ? node.right(j) : node.left(j);
            if (j < k) {
                auto v = node.value();
                auto [l2, h2] = node.range();
                if (c == 'R') lo = v, hi = h2;
                else lo = l2, hi = v;
                reached = false;
                break;
            }
        }
        if (reached) lo = hi = node.value();
        std::cout << lo.p << ' ' << lo.q << ' ' << hi.p << ' ' << hi.q << '\n';
    }

    return 0;
}
