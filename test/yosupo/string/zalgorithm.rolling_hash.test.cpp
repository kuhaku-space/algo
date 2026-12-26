// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/zalgorithm
#include <iostream>
#include <string>
#include <unordered_set>
#include "number_theory/hash_int.hpp"
#include "string/rolling_hash.hpp"

int main(void) {
    std::string s;
    std::cin >> s;
    int n = s.size();
    RollingHash rh(s);
    std::unordered_set<HashInt> prefixes;
    for (int i = 1; i <= n; ++i) prefixes.emplace(rh.get(0, i));
    for (int i = 0; i < n; ++i) {
        int l = 0, r = n - i + 1;
        while (r - l > 1) {
            int m = (l + r) / 2;
            if (prefixes.contains(rh.get(i, i + m))) l = m;
            else r = m;
        }
        std::cout << l << (i == n - 1 ? '\n' : ' ');
    }

    return 0;
}
