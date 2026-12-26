// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/suffixarray
#include <algorithm>
#include <iostream>
#include <numeric>
#include <string>
#include <vector>
#include "string/rolling_hash.hpp"

int main(void) {
    std::string s;
    std::cin >> s;
    int n = s.size();
    s += '$';
    RollingHash rh(s);
    std::vector<int> sa(n);
    std::iota(sa.begin(), sa.end(), 0);
    // 最長共通接頭辞の長さを二分探索で求め、その次の文字で比べる。
    std::sort(sa.begin(), sa.end(), [&](int x, int y) {
        int l = 0, r = n - std::max(x, y) + 1;
        while (r - l > 1) {
            int m = (l + r) / 2;
            if (rh.substr(x, m) == rh.substr(y, m)) l = m;
            else r = m;
        }
        return s[x + l] < s[y + l];
    });
    for (int i = 0; i < n; ++i) std::cout << sa[i] << (i == n - 1 ? '\n' : ' ');

    return 0;
}
