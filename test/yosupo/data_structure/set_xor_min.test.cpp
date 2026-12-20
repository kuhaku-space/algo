// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/set_xor_min
#include <iostream>
#include "data_structure/binary_trie.hpp"

int main(void) {
    int q;
    std::cin >> q;
    BinaryTrie<int, 30> bt;
    while (q--) {
        int t, x;
        std::cin >> t >> x;
        if (t == 0) {
            bt.insert(x);
        } else if (t == 1) {
            bt.erase(x);
        } else {
            std::cout << (bt.min_element(x) ^ x) << '\n';
        }
    }

    return 0;
}
