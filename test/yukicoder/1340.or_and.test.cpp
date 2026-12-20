// competitive-verifier: PROBLEM https://yukicoder.me/problems/no/1340
#include <cstdint>
#include <iostream>
#include "algebra/semiring.hpp"
#include "linear_algebra/matrix.hpp"

// 隣接行列の T 乗の成分が、ちょうど T 歩で到達できるかを表す
using S = SemiringValue<semiring::OrAnd>;

int main(void) {
    int n, m;
    std::int64_t t;
    std::cin >> n >> m >> t;
    Matrix<S> a(n);
    for (int i = 0; i < m; ++i) {
        int u, v;
        std::cin >> u >> v;
        a[u][v] = S(true);
    }
    auto b = a.pow(t);
    int ans = 0;
    for (int j = 0; j < n; ++j) ans += b[0][j].val();
    std::cout << ans << '\n';

    return 0;
}
