// competitive-verifier: PROBLEM https://onlinejudge.u-aizu.ac.jp/problems/2863
#include <algorithm>
#include <cassert>
#include <iostream>
#include <string>
#include <unordered_set>
#include <vector>
#include "graph/tree_function.hpp"
#include "number_theory/hash_int.hpp"
#include "number_theory/modint.hpp"
#include "string/aho_corasick.hpp"
#include "string/rolling_hash.hpp"

using Mint = Modint107;

// ローリングハッシュで単語集合をハッシュ集合として持ち、部分文字列一致を判定する版。
Mint solve_rolling_hash(int m, const std::vector<std::string> &t, const std::string &s) {
    RollingHash rh;
    std::unordered_set<HashInt> st;
    std::vector<int> lens;
    for (int i = 0; i < m; ++i) {
        st.emplace(rh.derive(t[i]).get());
        lens.emplace_back(t[i].size());
    }
    std::sort(lens.begin(), lens.end());
    lens.erase(std::unique(lens.begin(), lens.end()), lens.end());
    RollingHash rhs(s, rh.get_base());
    int n = s.size();
    std::vector<Mint> dp(n + 1);
    dp[0] = 1;
    for (int i = 1; i < n + 1; ++i) {
        for (int x : lens) {
            if (i < x) break;
            if (st.count(rhs.get(i - x, i))) dp[i] += dp[i - x];
        }
    }
    return dp.back();
}

// Aho-Corasick オートマトンで単語集合を管理し、fail 木を遡って一致した単語を列挙する版。
Mint solve_aho_corasick(int m, const std::vector<std::string> &t, const std::string &s) {
    AhoCorasick<26, 'a'> aho;
    std::vector<std::vector<int>> correct;
    for (int i = 0; i < m; ++i) {
        auto v = aho.insert(t[i]);
        correct.resize(aho.size());
        correct[v.back()].emplace_back(i);
    }
    aho.build();
    auto failure = aho.failures();
    for (auto x : tree_info(failure).bfs_order) {
        int y = failure[x];
        std::vector<int> v;
        std::set_union(correct[x].begin(), correct[x].end(), correct[y].begin(), correct[y].end(),
                       std::back_inserter(v));
        correct[x] = v;
    }
    int n = s.size();
    auto res = aho.search(s);
    std::vector<Mint> dp(n + 1);
    dp[0] = 1;
    for (int i = 0; i < n + 1; ++i) {
        for (auto y : correct[res[i]]) dp[i] += dp[i - t[y].size()];
    }
    return dp.back();
}

int main(void) {
    int m;
    std::cin >> m;
    std::vector<std::string> t(m);
    for (auto &e : t) std::cin >> e;
    std::string s;
    std::cin >> s;

    Mint ans_hash = solve_rolling_hash(m, t, s);
    Mint ans_aho = solve_aho_corasick(m, t, s);
    assert(ans_hash == ans_aho);
    std::cout << ans_hash << '\n';

    return 0;
}
