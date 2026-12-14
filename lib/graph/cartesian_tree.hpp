#pragma once
#include <utility>
#include <vector>
#include "graph/rooted_tree.hpp"

/// @brief Cartesian Tree を返す
/// @details 添字 $0, \dots, n - 1$ を頂点とし、各部分木の根がその部分木の中で値が最小の添字になる二分木を作る。
/// 値が等しい添字どうしは、添字が小さいほうを祖先にする。よって根は最小値を持つ添字のうち最小のもの。
/// 各頂点 `v` の子のうち、添字が `v` より小さいものが左の子、大きいものが右の子。
/// @tparam T 要素の型。`<` で比較できること
/// @param v 長さ $n$ の列
/// @return 頂点数 $n$ の `RootedTree`。$n = 0$ なら空
/// @complexity $O(n)$
/// @code
/// #include <iostream>
/// #include <vector>
/// #include "graph/cartesian_tree.hpp"
///
/// int main() {
///     std::vector<int> a = {3, 1, 4, 1, 5, 9, 2};
///     auto t = cartesian_tree(a);
///     std::cout << t.root() << '\n';
///     for (int v = 0; v < t.size(); ++v) std::cout << t.parent(v) << ' ';
///     std::cout << '\n';
/// }
/// @endcode
template <typename T>
RootedTree cartesian_tree(const std::vector<T> &v) {
    int n = v.size();
    std::vector<int> par(n, -1);
    std::vector<int> stk;
    stk.reserve(n);
    for (int i = 0; i < n; ++i) {
        int p = -1;
        while (!stk.empty() && v[i] < v[stk.back()]) {
            p = stk.back();
            stk.pop_back();
        }
        if (p != -1) par[p] = i;
        if (!stk.empty()) par[i] = stk.back();
        stk.emplace_back(i);
    }
    int root = stk.empty() ? -1 : stk.front();
    return RootedTree(root, std::move(par));
}
