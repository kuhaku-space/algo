// competitive-verifier: PROBLEM https://onlinejudge.u-aizu.ac.jp/problems/ALDS1_14_B
#include <iostream>
#include <string>
#include <vector>
#include "algebra/monoid.hpp"
#include "data_structure/segment_tree.hpp"
#include "number_theory/hash_int.hpp"
#include "string/rolling_hash.hpp"

int main(void) {
    std::cin.tie(nullptr);
    std::ios::sync_with_stdio(false);
    std::string s, t;
    std::cin >> s >> t;
    int n = s.size(), m = t.size();
    HashInt base = random_hash_base();
    std::vector<monoid::RollingHash::value_type> v(n);
    for (int i = 0; i < n; ++i) v[i] = monoid::RollingHash::make(s[i], base);
    SegmentTree<monoid::RollingHash> st(v);
    // パターンのハッシュは同じ基数の RollingHash と一致する
    HashInt x = RollingHash(t, base).get();
    for (int i = 0; i + m <= n; ++i) {
        if (st.prod(i, i + m).first == x) std::cout << i << '\n';
    }

    return 0;
}
