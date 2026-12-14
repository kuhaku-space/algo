// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/longest_increasing_subsequence
#include <algorithm>
#include <iostream>
#include <vector>
#include "data_structure/path_recorder.hpp"

int main(void) {
    int n;
    std::cin >> n;
    std::vector<int> a(n);
    for (auto &e : a) std::cin >> e;

    // tail[k]: 長さ k + 1 の増加部分列の末尾の添字のうち、値が最小のもの。
    // a[i] を長さ k + 1 の末尾に置くとき、遷移元は長さ k の末尾 tail[k - 1] になる。
    std::vector<int> tail;
    PathRecorder rec(n);
    for (int i = 0; i < n; ++i) {
        int k = std::ranges::partition_point(tail, [&](int j) { return a[j] < a[i]; }) - tail.begin();
        if (k > 0) rec.set(i, tail[k - 1]);
        if (k == (int)tail.size()) tail.emplace_back(i);
        else tail[k] = i;
    }

    auto ans = rec.restore(tail.back());
    std::cout << ans.size() << '\n';
    for (int i = 0; i < (int)ans.size(); ++i) std::cout << ans[i] << (i == (int)ans.size() - 1 ? '\n' : ' ');
    return 0;
}
