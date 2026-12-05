// competitive-verifier: PROBLEM https://onlinejudge.u-aizu.ac.jp/problems/0558
#include <iostream>
#include <string>
#include <vector>
#include "graph/grid_graph.hpp"
#include "graph/shortest_path.hpp"

int main(void) {
    int h, w, n;
    std::cin >> h >> w >> n;
    std::vector<std::string> s(h);
    for (auto &row : s) std::cin >> row;

    GridGraph g(h, w, [&](int, int, int ni, int nj) { return s[ni][nj] != 'X'; });
    std::vector<int> pos(n + 1);
    for (int i = 0; i < h; ++i) {
        for (int j = 0; j < w; ++j) {
            if (s[i][j] == 'S') pos[0] = g.index(i, j);
            else if ('1' <= s[i][j] && s[i][j] <= '9') pos[s[i][j] - '0'] = g.index(i, j);
        }
    }

    int ans = 0;
    for (int k = 0; k < n; ++k) ans += shortest_path(g, pos[k])[pos[k + 1]];
    std::cout << ans << '\n';
    return 0;
}
