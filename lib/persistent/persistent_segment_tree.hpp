#pragma once
#include <cassert>
#include <concepts>
#include <cstddef>
#include <new>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>
#include "algebra/monoid.hpp"

/// @brief 永続セグメント木
/// @tparam S データのモノイド
/// @tparam F 作用素モノイド（`F::op` が作用素の合成、`monoid::Action<F, S>::act` が値への作用）。`void`
/// なら遅延伝播なし
///           （`apply`/`copy` は提供しない）。
/// @note `void` は内部で `std::monostate` に正規化し、本体を 1 つに保つ。
///       `prod`/`get` は遅延伝播の有無によらず、ノードを作らない const な読み取り。
///       ノードはまとめて確保した領域から切り出し、解放しない。
/// @complexity 構築は $O(n)$、更新・作用・区間積・区間copyは $O(\log n)$
template <class S, class F = void>
requires monoid_type<S> && optional_acts_on<F, S>
struct PersistentSegmentTree {
  private:
    using T = typename S::value_type;
    static constexpr bool use_lazy = !std::is_void_v<F>;
    struct VoidMonoid {
        using value_type = std::monostate;
    };
    using U = typename std::conditional_t<use_lazy, F, VoidMonoid>::value_type;

    struct Node {
        using pointer = Node *;
        T val;
        [[no_unique_address]] std::conditional_t<use_lazy, U, std::monostate> lazy;
        pointer left, right;

        constexpr Node(T _val) : val(_val), left(), right() {
            if constexpr (use_lazy) lazy = F::id();
        }
        constexpr Node(T _val, pointer _left, pointer _right) : val(_val), left(_left), right(_right) {
            if constexpr (use_lazy) lazy = F::id();
        }
        constexpr Node(T _val, U _lazy, pointer _left, pointer _right)
        requires use_lazy
            : val(_val), lazy(_lazy), left(_left), right(_right) {}
    };

    using node_ptr = typename Node::pointer;

  public:
    /// @brief 空の木を構築する
    /// @complexity $O(1)$
    constexpr PersistentSegmentTree() : n(), root() {}

    /// @brief n要素をeで初期化する
    /// @complexity $O(n)$
    PersistentSegmentTree(int _n, T e = S::id()) : n(_n), root(build(0, _n, e)) {}

    /// @brief 列vから構築する
    /// @complexity $O(n)$
    template <class V>
    PersistentSegmentTree(const std::vector<V> &v) : n(v.size()), root(build(0, v.size(), v)) {}

    /// @brief i番目の値を返す
    /// @complexity $O(\log n)$
    T operator[](int i) const { return prod(i, i + 1); }

    /// @brief k番目の値を返す
    /// @complexity $O(\log n)$
    T at(int k) const { return operator[](k); }

    /// @brief k番目の値を返す
    /// @complexity $O(\log n)$
    T get(int k) const { return operator[](k); }

    /// @brief k番目をvalへ変更した新しいversionを返す
    /// @complexity $O(\log n)$
    PersistentSegmentTree set(int k, T val) const {
        assert(0 <= k && k < n);
        return with_root(set(0, n, k, val, root));
    }

    /// @brief k番目を単位元へ戻した新しいversionを返す
    /// @complexity $O(\log n)$
    PersistentSegmentTree reset(int k) const { return set(k, S::id()); }

    /// @brief v[k] に f を作用させた版を返す
    /// @complexity $O(\log n)$
    PersistentSegmentTree apply(int k, U f) const
    requires use_lazy
    {
        return apply(k, k + 1, f);
    }
    /// @brief v[a ... b-1] に f を作用させた版を返す
    /// @complexity $O(\log n)$
    PersistentSegmentTree apply(int a, int b, U f) const
    requires use_lazy
    {
        return with_root(apply(0, n, a, b, f, root));
    }

    /// @brief v[a ... b-1] を cp の同区間で置き換えた版を返す
    /// @complexity $O(\log n)$
    PersistentSegmentTree copy(int a, int b, PersistentSegmentTree cp) const
    requires use_lazy
    {
        return with_root(copy(0, n, a, b, cp.root, root));
    }

    /// @brief 全要素の積を返す
    /// @complexity $O(1)$
    T all_prod() const { return root->val; }

    /// @brief 半開区間[a,b)の積を返す
    /// @complexity $O(\log n)$
    T prod(int a, int b) const {
        assert(0 <= a && b <= n);
        if constexpr (use_lazy) return prod(0, n, a, b, root, F::id());
        else return prod(0, n, a, b, root, std::monostate());
    }

  private:
    int n;
    node_ptr root;

    // ノードは解放しないので、まとめて確保した領域から順に切り出す
    template <class... Args>
    static node_ptr make_node(Args &&...args) {
        constexpr std::size_t block = std::size_t(1) << 12;
        static Node *cur = nullptr;
        static std::size_t rest = 0;
        if (rest == 0) {
            cur = static_cast<Node *>(::operator new(sizeof(Node) * block));
            rest = block;
        }
        --rest;
        return ::new (cur++) Node(std::forward<Args>(args)...);
    }

    PersistentSegmentTree with_root(node_ptr _root) const {
        PersistentSegmentTree res = *this;
        res.root = _root;
        return res;
    }

    static node_ptr merge(node_ptr left, node_ptr right) {
        if (left == nullptr) return right;
        if (right == nullptr) return left;
        return make_node(S::op(left->val, right->val), left, right);
    }

    node_ptr build(int l, int r, T val) const {
        if (l + 1 == r) return make_node(val);
        int m = (l + r) >> 1;
        return merge(build(l, m, val), build(m, r, val));
    }
    template <class V>
    node_ptr build(int l, int r, const std::vector<V> &v) const {
        if (l + 1 == r) return make_node(v[l]);
        int m = (l + r) >> 1;
        return merge(build(l, m, v), build(m, r, v));
    }

    node_ptr set(int l, int r, int k, T val, node_ptr node) const {
        if (l + 1 == r) return make_node(val);
        auto [left, right] = children(node);
        int m = (l + r) >> 1;
        if (k < m) return merge(set(l, m, k, val, left), right);
        else return merge(left, set(m, r, k, val, right));
    }

    node_ptr apply(int l, int r, int a, int b, U f, node_ptr node) const
    requires use_lazy
    {
        if (a <= l && r <= b) return all_apply(node, f);
        if (b <= l || r <= a) return node;
        auto [left, right] = children(node);
        int m = (l + r) >> 1;
        return merge(apply(l, m, a, b, f, left), apply(m, r, a, b, f, right));
    }

    node_ptr copy(int l, int r, int a, int b, node_ptr node_cp, node_ptr node) const
    requires use_lazy
    {
        if (a <= l && r <= b) return node_cp;
        if (b <= l || r <= a) return node;
        auto [left, right] = children(node);
        auto [left_cp, right_cp] = children(node_cp);
        int m = (l + r) >> 1;
        return merge(copy(l, m, a, b, left_cp, left), copy(m, r, a, b, right_cp, right));
    }

    // 祖先から降りてきた作用 f をかけた区間積。作用は積に対して準同型なので、ノードを作らずに求まる
    T prod(int l, int r, int a, int b, node_ptr node, U f) const {
        if (b <= l || r <= a) return S::id();
        if (a <= l && r <= b) {
            if constexpr (use_lazy) return monoid::Action<F, S>::act(f, node->val);
            else return node->val;
        }
        if constexpr (use_lazy) f = F::op(f, node->lazy);
        int m = (l + r) >> 1;
        return S::op(prod(l, m, a, b, node->left, f), prod(m, r, a, b, node->right, f));
    }

    node_ptr all_apply(node_ptr node, U f) const
    requires use_lazy
    {
        if (node == nullptr) return nullptr;
        return make_node(monoid::Action<F, S>::act(f, node->val), F::op(f, node->lazy), node->left, node->right);
    }

    // 遅延を子に伝播させた左右の子を返す。node 自身は作り直さない（呼び出し側が merge で親を作る）
    std::pair<node_ptr, node_ptr> children(node_ptr node) const {
        if constexpr (use_lazy) {
            if constexpr (std::equality_comparable<U>) {
                if (node->lazy == F::id()) return {node->left, node->right};
            }
            return {all_apply(node->left, node->lazy), all_apply(node->right, node->lazy)};
        } else {
            return {node->left, node->right};
        }
    }
};
