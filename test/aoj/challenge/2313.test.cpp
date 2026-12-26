// competitive-verifier: PROBLEM https://onlinejudge.u-aizu.ac.jp/problems/2313
#include <iostream>
#include <utility>
#include <vector>
#include "flow/max_flow.hpp"

int main(void) {
    int n, m, q;
    std::cin >> n >> m >> q;
    int s = 0, t = n - 1;
    MaxFlow<int> mf(n);
    // 無向辺は両方向の辺の組で表す。id は u < v の向きの辺の ID で、逆向きの辺はその次の ID になる。
    std::vector<std::vector<int>> id(n, std::vector<int>(n, -1));
    auto set_edge = [&](int u, int v, int cap) {
        if (id[u][v] == -1) {
            id[u][v] = mf.add_edge(u, v, cap);
            mf.add_edge(v, u, cap);
        } else {
            mf.change_edge(id[u][v], cap, 0);
            mf.change_edge(id[u][v] + 1, cap, 0);
        }
    };
    while (m--) {
        int u, v;
        std::cin >> u >> v;
        --u, --v;
        if (u > v) std::swap(u, v);
        set_edge(u, v, 1);
    }

    int ans = mf.flow(s, t);
    while (q--) {
        int type, u, v;
        std::cin >> type >> u >> v;
        --u, --v;
        if (u > v) std::swap(u, v);
        if (type == 1) {
            set_edge(u, v, 1);
        } else {
            int f = mf.get_edge(id[u][v]).flow - mf.get_edge(id[u][v] + 1).flow;
            set_edge(u, v, 0);
            if (f < 0) std::swap(u, v);
            // 消した辺の流れを迂回させる。できなければ、その分の流れを s と t へ押し戻す。
            if (f != 0 && mf.flow(u, v, 1) == 0) {
                if (u != s) mf.flow(u, s, 1);
                if (v != t) mf.flow(t, v, 1);
                --ans;
            }
        }
        ans += mf.flow(s, t);
        std::cout << ans << '\n';
    }

    return 0;
}
