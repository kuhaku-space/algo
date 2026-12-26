// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/ordered_set
#include <iostream>
#include "data_structure/binary_trie.hpp"

int main(void) {
    int n, q;
    std::cin >> n >> q;
    BinaryTrie<int> bt;
    while (n--) {
        int a;
        std::cin >> a;
        bt.insert(a);
    }
    while (q--) {
        int t, x;
        std::cin >> t >> x;
        if (t == 0) {
            bt.insert(x);
        } else if (t == 1) {
            bt.erase(x);
        } else if (t == 2) {
            std::cout << (bt.size() < x ? -1 : bt.get(x - 1)) << '\n';
        } else if (t == 3) {
            std::cout << bt.upper_bound(x) << '\n';
        } else if (t == 4) {
            std::cout << bt.floor(x).value_or(-1) << '\n';
        } else {
            std::cout << bt.ceil(x).value_or(-1) << '\n';
        }
    }

    return 0;
}
