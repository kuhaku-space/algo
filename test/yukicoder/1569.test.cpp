// competitive-verifier: PROBLEM https://yukicoder.me/problems/no/1569
#include <cstdint>
#include <iostream>
#include <vector>
#include "algebra/semiring.hpp"
#include "linear_algebra/matrix.hpp"

using S = SemiringValue<semiring::XorAnd<std::uint64_t>>;

int main(void) {
    int n;
    std::int64_t k;
    std::cin >> n >> k;
    std::vector<S> a(n);
    for (auto &e : a) std::cin >> e;
    if (k <= n) {
        std::cout << a[k - 1] << '\n';
        return 0;
    }
    // (A_{x-n+1}, ..., A_x) を (A_{x-n+2}, ..., A_{x+1}) に進めるコンパニオン行列
    Matrix<S> c(n);
    for (int i = 0; i + 1 < n; ++i) c[i][i + 1] = S::one();
    for (int j = 0; j < n; ++j) c[n - 1][j] = S::one();
    std::cout << (c.pow(k - n) * a)[n - 1] << '\n';

    return 0;
}
