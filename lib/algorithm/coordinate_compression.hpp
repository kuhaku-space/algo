#pragma once
#include <algorithm>
#include <cassert>
#include <iterator>
#include <utility>
#include <vector>

namespace internal {

// (値, 添字) の対を値の昇順に並べて返す
template <class T>
std::vector<std::pair<T, int>> sort_with_index(const std::vector<T> &v) {
    std::vector<std::pair<T, int>> res;
    res.reserve(v.size());
    for (int i = 0, n = v.size(); i < n; ++i) res.emplace_back(v[i], i);
    std::sort(res.begin(), res.end(), [](const auto &a, const auto &b) { return a.first < b.first; });
    return res;
}

}  // namespace internal

/// @brief 座標圧縮
/// @tparam T 座標の型
/// @complexity 型宣言に実行時計算量はない
template <class T>
struct CoordinateCompression {
    /// @brief 空の座標圧縮器を構築する
    /// @complexity $O(1)$
    CoordinateCompression() = default;

    /// @brief 与えた列から座標圧縮器を構築する
    /// @param _data 圧縮対象の列
    /// @complexity 要素数を $n$ として $O(n\log n)$
    CoordinateCompression(const std::vector<T> &_data) : data(_data) { build(); }

    /// @brief 圧縮後の番号から元の値を返す
    /// @complexity $O(1)$
    const T &operator[](int i) const { return data[i]; }

    /// @brief 最小の登録値を返す
    /// @complexity $O(1)$
    T front() const { return data.front(); }

    /// @brief 最大の登録値を返す
    /// @complexity $O(1)$
    T back() const { return data.back(); }

    /// @brief build前の列へ値を追加する
    /// @complexity 償却 $O(1)$
    void add(T x) { data.emplace_back(x); }

    /// @brief 登録値をソートして重複を除く
    /// @complexity 登録数を $n$ として $O(n\log n)$
    void build() {
        std::sort(data.begin(), data.end());
        data.erase(std::unique(data.begin(), data.end()), data.end());
    }

    /// @brief 値が登録されているか返す
    /// @complexity $O(\log n)$
    bool contains(T x) const {
        auto it = std::lower_bound(data.begin(), data.end(), x);
        return it != data.end() && *it == x;
    }

    /// @brief 登録された値の圧縮番号を返す
    /// @details `x` は登録済みでなければならない。未登録の値を含む境界を扱うなら
    ///          `lower_bound` / `upper_bound` を使う。
    /// @complexity $O(\log n)$
    int get(T x) const {
        int i = lower_bound(x);
        assert(i < size() && data[i] == x);
        return i;
    }

    /// @brief 値以上となる最初の圧縮番号を返す
    /// @details `x` は登録済みでなくてよい。半開区間の左端に使う。
    /// @complexity $O(\log n)$
    int lower_bound(T x) const { return std::distance(data.begin(), std::lower_bound(data.begin(), data.end(), x)); }

    /// @brief 値より大きくなる最初の圧縮番号を返す
    /// @details `x` は登録済みでなくてよい。閉区間の右端に使う。
    /// @complexity $O(\log n)$
    int upper_bound(T x) const { return std::distance(data.begin(), std::upper_bound(data.begin(), data.end(), x)); }

    /// @brief 列の各値を圧縮番号へ変換する
    /// @details 各要素は登録済みでなければならない。
    /// @complexity 入力長を $k$ として $O(k\log k + k\log n)$
    std::vector<int> compress(const std::vector<T> &v) const {
        int k = v.size(), n = size();
        std::vector<int> res(k);
        // 入力が登録値よりずっと少なければ個別に二分探索する
        if (n > 32LL * k) {
            for (int i = 0; i < k; ++i) res[i] = get(v[i]);
            return res;
        }
        // 入力を値の順に並べ、登録値と前から突き合わせる（ランダムな二分探索より速い）
        int j = 0;
        for (const auto &[x, i] : internal::sort_with_index(v)) {
            while (j < n && data[j] < x) ++j;
            assert(j < n && data[j] == x);
            res[i] = j;
        }
        return res;
    }

    /// @brief 異なる登録値の個数を返す
    /// @complexity $O(1)$
    int size() const { return data.size(); }

  private:
    std::vector<T> data;
};

/// @brief 座標圧縮
/// @param v 圧縮対象の列
/// @return 各要素を昇順の圧縮番号へ変換した列
/// @complexity 要素数を $n$ として $O(n\log n)$
template <class T>
std::vector<int> compress(const std::vector<T> &v) {
    // 一度ソートして隣と比べながら順位を振る（要素ごとの二分探索をしない）
    auto order = internal::sort_with_index(v);
    std::vector<int> res(v.size());
    int rank = 0;
    for (int i = 0, n = order.size(); i < n; ++i) {
        if (i > 0 && order[i - 1].first < order[i].first) ++rank;
        res[order[i].second] = rank;
    }
    return res;
}
