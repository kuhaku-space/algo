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
    // 最長共通接頭辞の次の文字で比べる。末尾の '$' は 1 つしかないので、共通接頭辞には含まれない。
    // 比較が重いので、比較回数の少ない stable_sort を使う。
    std::stable_sort(sa.begin(), sa.end(), [&](int x, int y) {
        int l = rh.lcp(x, y);
        return s[x + l] < s[y + l];
    });
    for (int i = 0; i < n; ++i) std::cout << sa[i] << (i == n - 1 ? '\n' : ' ');

    return 0;
}
