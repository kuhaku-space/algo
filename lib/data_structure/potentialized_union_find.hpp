#pragma once
#include <utility>
#include <vector>
#include "algebra/group.hpp"

/// @brief ポテンシャル付き素集合データ構造（可換・非可換どちらの群でも可）
/// @details 各要素 $x$ に群 `G` の隠れた値 $a_x$ が割り当てられているとし、
///          $a_x^{-1} \cdot a_y$ という相対関係（ポテンシャル差）を管理する。
///          `G` が `*` と `.inv()` を持てば乗法群（非可換も可・単位元は `G()`）、
///          `+` と単項 `-` を持てば加法可換群（単位元は `G(0)`）として自動的に扱う。
/// @tparam G 群を表す型
/// @complexity 群演算を $O(1)$ として、代表・差・併合は償却 $O(\alpha(n))$
template <group_type G>
struct PotentializedUnionFind {
    /// @brief 空の Union-Find を作る
    /// @complexity $O(1)$
    PotentializedUnionFind() = default;
    /// @brief `n` 個の単集合を単位ポテンシャルで作る
    /// @complexity $O(n)$
    explicit PotentializedUnionFind(int n) : _data(n, -1), _pot(n, group_identity<G>()) {}

    /// @brief x の根を返す（経路圧縮あり）。同時に _pot[x] を根に対する相対値へ更新する。
    /// @complexity 群演算を $O(1)$ として償却 $O(\alpha(n))$
    int root(int x) {
        if (_data[x] < 0) return x;
        int r = root(_data[x]);
        _pot[x] = group_op(_pot[_data[x]], _pot[x]);
        return _data[x] = r;
    }
    /// @brief `root(x)` の別名
    /// @complexity 群演算を $O(1)$ として償却 $O(\alpha(n))$
    int get_root(int x) { return root(x); }

    /// @brief `x` が集合の代表なら true を返す
    /// @complexity $O(1)$
    bool is_root(int x) const { return _data[x] < 0; }

    /// @brief 根に対する相対ポテンシャル $a_{\mathrm{root}}^{-1} \cdot a_x$ を返す。
    /// @complexity 群演算を $O(1)$ として償却 $O(\alpha(n))$
    G potential(int x) {
        root(x);
        return _pot[x];
    }
    /// @brief `potential(x)` の別名
    /// @complexity 群演算を $O(1)$ として償却 $O(\alpha(n))$
    G get_potential(int x) { return potential(x); }

    /// @brief `x`, `y` が同じ集合なら true を返す
    /// @complexity 群演算を $O(1)$ として償却 $O(\alpha(n))$
    bool same(int x, int y) { return root(x) == root(y); }
    /// @brief `same(x, y)` の別名
    /// @complexity 群演算を $O(1)$ として償却 $O(\alpha(n))$
    bool is_same(int x, int y) { return same(x, y); }

    /// @brief `x` が属する集合の要素数を返す
    /// @complexity 群演算を $O(1)$ として償却 $O(\alpha(n))$
    int size(int x) { return -_data[root(x)]; }
    /// @brief `size(x)` の別名
    /// @complexity 群演算を $O(1)$ として償却 $O(\alpha(n))$
    int get_size(int x) { return size(x); }

    /// @brief $a_x^{-1} \cdot a_y$ を返す（`x`, `y` は同一集合に属していること）。
    /// @complexity 群演算を $O(1)$ として償却 $O(\alpha(n))$
    G diff(int x, int y) { return group_op(group_inv(potential(x)), potential(y)); }
    /// @brief `diff(x, y)` の別名
    /// @complexity 群演算を $O(1)$ として償却 $O(\alpha(n))$
    G get_diff(int x, int y) { return diff(x, y); }

    /// @brief 関係 $a_x^{-1} \cdot a_y = w$ を追加する。
    /// @return 集合が新たに併合されたら true、既に同一集合なら false。
    /// @note 戻り値が false でも矛盾検出はしない。整合性確認は @ref valid を使う。
    /// @complexity 群演算を $O(1)$ として償却 $O(\alpha(n))$
    bool unite(int x, int y, const G &w) {
        G px = potential(x), py = potential(y);
        x = root(x), y = root(y);
        if (x == y) return false;
        // a[x]^{-1} ・ a[y] = px ・ pot ・ py^{-1} = w  =>  pot(x->y) = px ・ w ・ py^{-1}
        G pot = group_op(group_op(px, w), group_inv(py));
        if (_data[x] > _data[y]) {
            std::swap(x, y);
            pot = group_inv(pot);  // pot(y->x) = (a[x]^{-1} ・ a[y])^{-1}
        }
        _data[x] += _data[y];
        _data[y] = x;
        _pot[y] = pot;
        return true;
    }

    /// @brief 関係 $a_x^{-1} \cdot a_y = w$ が既存の情報と整合するか確認する。
    /// @details 別集合なら併合して true、同一集合なら現在の差と一致するかを返す。
    /// @complexity 群演算を $O(1)$ として償却 $O(\alpha(n))$
    bool valid(int x, int y, const G &w) {
        if (same(x, y)) return diff(x, y) == w;
        return unite(x, y, w);
    }

  private:
    std::vector<int> _data;
    std::vector<G> _pot;
};
