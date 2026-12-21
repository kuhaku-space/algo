// competitive-verifier: PROBLEM https://onlinejudge.u-aizu.ac.jp/problems/ALDS1_9_C
#include <cassert>
#include <iostream>
#include <string>
#include "data_structure/dary_heap.hpp"
#include "data_structure/interval_heap.hpp"
#include "data_structure/meldable_heap.hpp"

int main(void) {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    IntervalHeap<int> interval;
    DaryHeap<int, int> dary;
    MeldableHeap<int> leftist;
    MeldableHeap<int, std::less<>, false> skew;
    while (true) {
        std::string s;
        std::cin >> s;
        if (s == "end") {
            break;
        } else if (s == "insert") {
            int x;
            std::cin >> x;
            interval.push(x);
            dary.push(x, x);
            leftist.push(x);
            skew.push(x);
        } else {
            int x = interval.get_max();
            assert(x == dary.top().first);
            assert(x == leftist.top());
            assert(x == skew.top());
            std::cout << x << '\n';
            interval.pop_max();
            dary.pop();
            leftist.pop();
            skew.pop();
        }
    }

    return 0;
}
