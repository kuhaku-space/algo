// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/dynamic_sequence_range_affine_range_sum
#include <iostream>
#include "algebra/monoid.hpp"
#include "data_structure/dynamic_sequence.hpp"
#include "number_theory/modint.hpp"

using Mint = Modint998;
using S = monoid::RangeSum<Mint>;
using F = monoid::Affine<Mint>;

int main(void) {
    int n, q;
    std::cin >> n >> q;
    DynamicSequence<S, F> seq;
    for (int i = 0; i < n; ++i) {
        int a;
        std::cin >> a;
        seq.push_back(monoid::RangeSumValue<Mint>(a));
    }
    while (q--) {
        int t;
        std::cin >> t;
        if (t == 0) {
            int i, x;
            std::cin >> i >> x;
            seq.insert(i, monoid::RangeSumValue<Mint>(x));
        } else if (t == 1) {
            int i;
            std::cin >> i;
            seq.erase(i);
        } else if (t == 2) {
            int l, r;
            std::cin >> l >> r;
            seq.reverse(l, r);
        } else if (t == 3) {
            int l, r, b, c;
            std::cin >> l >> r >> b >> c;
            seq.apply(l, r, {b, c});
        } else {
            int l, r;
            std::cin >> l >> r;
            std::cout << seq.prod(l, r).sum << '\n';
        }
    }

    return 0;
}
