#pragma once
#include <vector>

/// @brief Duval のアルゴリズムで列を Lyndon 分解する
/// @details Lyndon 語とは、自身のどの空でない真の接尾辞よりも辞書順で小さい非空の列をいう。
/// @details `s` を辞書順で広義単調減少となる Lyndon 語の列に分解する。この分解は一意に定まる。
/// @tparam Container `size()` と添字アクセスが定数時間で、要素を `<` で比較できる列
/// @param s 長さ $n$ の列
/// @pre $n$ が `int` に収まること
/// @return 分解の境界 $0 = a_0 < a_1 < \cdots < a_m = n$。各因子は半開区間 $[a_i, a_{i+1})$ に対応する。
/// 空列の場合は `{0}` を返す。
/// @complexity 時間 $O(n)$、戻り値を除く追加領域 $O(1)$
template <class Container>
std::vector<int> lyndon_factorization(const Container &s) {
    int n = s.size();
    std::vector<int> res{0};
    int i = 0;
    while (i < n) {
        int j = i + 1, k = i;
        while (j < n && !(s[j] < s[k])) {
            k = s[k] < s[j] ? i : k + 1;
            ++j;
        }
        // 長さ j - k の Lyndon 語が連続する分だけ境界を追加する。
        int len = j - k;
        while (i <= k) {
            i += len;
            res.push_back(i);
        }
    }
    return res;
}
