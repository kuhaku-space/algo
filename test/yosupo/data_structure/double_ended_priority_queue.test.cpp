// competitive-verifier: PROBLEM https://judge.yosupo.jp/problem/double_ended_priority_queue
#include <iostream>
#include "data_structure/interval_heap.hpp"

int main(void) {
    std::cin.tie(nullptr);
    std::ios::sync_with_stdio(false);
    int n, q;
    std::cin >> n >> q;
    IntervalHeap<int> heap;
    for (int i = 0; i < n; ++i) {
        int s;
        std::cin >> s;
        heap.push(s);
    }
    while (q--) {
        int t;
        std::cin >> t;
        if (t == 0) {
            int x;
            std::cin >> x;
            heap.push(x);
        } else if (t == 1) {
            std::cout << heap.get_min() << '\n';
            heap.pop_min();
        } else {
            std::cout << heap.get_max() << '\n';
            heap.pop_max();
        }
    }

    return 0;
}
