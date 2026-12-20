// competitive-verifier: PROBLEM https://yukicoder.me/problems/no/1340
#include <cstdint>
#include <iostream>
#include "algebra/semiring.hpp"
#include "linear_algebra/matrix.hpp"

// 辺を 0、辺の無い所を +inf とすると、T 乗の成分が +inf でないことがちょうど T 歩で到達できることを表す
using S = SemiringValue<semiring::MinPlus<int>>;

int main(void) {
    int n, m;
    std::int64_t t;
    std::cin >> n >> m >> t;
    Matrix<S> a(n);
    for (int i = 0; i < m; ++i) {
        int u, v;
        std::cin >> u >> v;
        a[u][v] = S(0);
    }
    auto b = a.pow(t);
    int ans = 0;
    for (int j = 0; j < n; ++j) ans += b[0][j] != S::zero();
    std::cout << ans << '\n';

    return 0;
}
