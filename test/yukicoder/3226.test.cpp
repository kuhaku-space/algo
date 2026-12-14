// competitive-verifier: PROBLEM https://yukicoder.me/problems/no/3226
#include <array>
#include <cstdint>
#include <iostream>
#include "linear_algebra/static_matrix.hpp"
#include "number_theory/modint.hpp"

using Mint = DynamicModint<0>;

int main(void) {
    std::int64_t a, b, c, d, s, t, n;
    int k;
    std::cin >> a >> b >> c >> d >> s >> t >> n >> k;
    Mint::set_mod(k);
    StaticMatrix<Mint, 2, 2> m = {{a, b}, {c, d}};
    auto r = m.pow(n) * std::array<Mint, 2>{s, t};
    std::cout << r[0] << ' ' << r[1] << '\n';

    return 0;
}
