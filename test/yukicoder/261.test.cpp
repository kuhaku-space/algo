// competitive-verifier: PROBLEM https://yukicoder.me/problems/no/261
#include <iostream>
#include <numeric>
#include <string>
#include <vector>
#include "algebra/monoid.hpp"
#include "number_theory/discrete_log.hpp"

int main(void) {
    int n, k;
    std::cin >> n >> k;

    // あみだくじ 1 回分を「配置のスロット入れ替え」を表す置換 base に畳み込む
    std::vector<int> base(n);
    std::iota(base.begin(), base.end(), 0);
    while (k--) {
        int x, y;
        std::cin >> x >> y;
        std::swap(base[x - 1], base[y - 1]);
    }

    // 状態（配置）を一意な文字列キーへ（値域は 1..n なので衝突しない完全キー）
    auto to_key = [](const std::vector<int> &arr) {
        std::string s(arr.size(), '\0');
        for (std::size_t i = 0; i < arr.size(); ++i) s[i] = static_cast<char>(arr[i]);
        return s;
    };

    std::vector<int> start(n);
    std::iota(start.begin(), start.end(), 1);  // 初期配置 [1, 2, ..., n]

    int q;
    std::cin >> q;
    while (q--) {
        std::vector<int> target(n);
        for (auto &e : target) std::cin >> e;
        // base を start に何回作用させれば target になるか（n >= 1）。g(100) < 2^30 より上界は 2^30 で十分。
        std::int64_t ans =
            discrete_log_acted<monoid::Permutation, std::vector<int>>(base, start, target, to_key, 1, 1LL << 30);
        std::cout << ans << '\n';
    }

    return 0;
}
