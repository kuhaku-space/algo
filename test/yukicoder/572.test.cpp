// competitive-verifier: PROBLEM https://yukicoder.me/problems/no/572
#include <algorithm>
#include <cstdint>
#include <iostream>
#include "algebra/semiring.hpp"
#include "linear_algebra/matrix.hpp"

using S = SemiringValue<semiring::MaxPlus<std::int64_t>>;

int main(void) {
    std::int64_t n;
    int m;
    std::cin >> n >> m;
    Matrix<S> a(m);
    std::cin >> a;
    // n 個の音の間の遷移は n - 1 回
    auto b = a.pow(n - 1);
    std::int64_t ans = semiring::MaxPlus<std::int64_t>::zero();
    for (int i = 0; i < m; ++i) {
        for (int j = 0; j < m; ++j) ans = std::max(ans, b[i][j].val());
    }
    std::cout << ans << '\n';

    return 0;
}
