// competitive-verifier: PROBLEM https://yukicoder.me/problems/no/1479
#include <iostream>
#include <map>
#include <utility>
#include <vector>
#include "flow/max_flow.hpp"

// 大きい値から順に消せばよく、値ごとに「その値のマスをすべて覆う行と列の最小個数」を足し合わせる。
int main(void) {
    int h, w;
    std::cin >> h >> w;
    std::map<int, std::vector<std::pair<int, int>>> cells;
    for (int i = 0; i < h; ++i) {
        for (int j = 0; j < w; ++j) {
            int a;
            std::cin >> a;
            if (a > 0) cells[a].emplace_back(i, j);
        }
    }

    int ans = 0;
    std::vector<int> row(h, -1), col(w, -1);
    for (auto &[a, ps] : cells) {
        // 使う行と列だけに番号を振り、グラフの大きさをマスの数で抑える。
        int n = 2;
        for (auto &[i, j] : ps) row[i] = col[j] = -1;
        for (auto &[i, j] : ps) {
            if (row[i] == -1) row[i] = n++;
            if (col[j] == -1) col[j] = n++;
        }
        MaxFlow<int> mf(n);
        std::vector<bool> used(n);
        for (auto &[i, j] : ps) {
            mf.add_edge(row[i], col[j], 1);
            if (!used[row[i]]) mf.add_edge(0, row[i], 1);
            if (!used[col[j]]) mf.add_edge(col[j], 1, 1);
            used[row[i]] = used[col[j]] = true;
        }
        ans += mf.flow(0, 1);
    }
    std::cout << ans << '\n';

    return 0;
}
