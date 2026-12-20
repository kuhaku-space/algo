#pragma once
#include <cassert>
#include <map>
#include <utility>
#include <vector>
#include "algebra/monoid.hpp"

/// @brief 森への辺の追加・削除と連結成分のモノイド積を管理する Euler Tour Tree
/// @complexity 構築は $O(n)$、動的操作は償却 $O(\log n)$
template <monoid_type M>
struct EulerTourTree {
    /// @brief 頂点値と集約値の型
    /// @complexity 型エイリアスのため実行時コストなし
    using T = typename M::value_type;

    /// @brief Euler Tour Tree の内部ノード
    /// @complexity 構築は $O(1)$
    struct Node {
        /// @brief 有向辺の始点と終点（`u == v` なら頂点ノード）
        /// @complexity $O(1)$ で参照可能
        int u, v;
        /// @brief ノード自身の値と部分木のモノイド積
        /// @complexity $O(1)$ で参照可能
        T val, sum;
        /// @brief 部分木に含まれる頂点ノード数
        /// @complexity $O(1)$ で参照可能
        int sz;
        /// @brief 親・左子・右子へのポインタ
        /// @complexity $O(1)$ で参照可能
        Node *par, *l, *r;

        /// @brief 端点と初期値を指定してノードを作る
        /// @complexity $O(1)$
        Node(int _u, int _v, const T &_val = M::id())
            : u(_u), v(_v), val(_val), sum(_val), sz(u == v ? 1 : 0), par(nullptr), l(nullptr), r(nullptr) {}
    };

    /// @brief 頂点数
    /// @complexity $O(1)$ で参照可能
    int n;
    /// @brief 各頂点に対応するノード
    /// @complexity $O(1)$ で各要素を参照可能
    std::vector<Node *> vertex_node;
    /// @brief 各有向辺に対応するノード
    /// @complexity 1 辺の検索は $O(\log n)$
    std::map<std::pair<int, int>, Node *> edge_node;

    /// @brief `n` 個の孤立頂点を単位元で初期化する
    /// @complexity $O(n)$
    EulerTourTree(int _n) : n(_n) {
        vertex_node.resize(n, nullptr);
        for (int i = 0; i < n; ++i) vertex_node[i] = new Node(i, i);
    }

    /// @brief 頂点値 `v` を持つ孤立頂点の森を作る
    /// @complexity $O(n)$
    EulerTourTree(const std::vector<T> &v) : n(v.size()) {
        vertex_node.resize(n, nullptr);
        for (int i = 0; i < n; ++i) vertex_node[i] = new Node(i, i, v[i]);
    }

    /// @brief 管理している全ノードを破棄する
    /// @complexity $O(n + m)$（`m` は辺数）
    ~EulerTourTree() {
        for (auto nd : vertex_node) delete nd;
        for (auto &p : edge_node) delete p.second;
    }

    /// @brief 異なる連結成分の頂点 `u`, `v` を辺で結ぶ
    /// @complexity 償却 $O(\log n)$
    void link(int u, int v) {
        reroot(u);
        reroot(v);
        Node *uv = new Node(u, v);
        Node *vu = new Node(v, u);
        edge_node[{u, v}] = uv;
        edge_node[{v, u}] = vu;

        Node *tu = vertex_node[u];
        Node *tv = vertex_node[v];
        splay(tu);
        splay(tv);
        join(tu, join(uv, join(tv, vu)));
    }

    /// @brief 辺 `(u, v)` を削除する
    /// @complexity 償却 $O(\log n)$
    void cut(int u, int v) {
        Node *uv = edge_node[{u, v}];
        Node *vu = edge_node[{v, u}];
        edge_node.erase({u, v});
        edge_node.erase({v, u});

        reroot(u);

        splay(vu);
        Node *C = vu->r;
        Node *AB_uv = vu->l;
        if (C) C->par = nullptr;
        if (AB_uv) AB_uv->par = nullptr;
        vu->l = vu->r = nullptr;
        update(vu);

        splay(uv);
        Node *B = uv->r;
        Node *A = uv->l;
        if (B) B->par = nullptr;
        if (A) A->par = nullptr;
        uv->l = uv->r = nullptr;
        update(uv);

        join(A, C);

        delete uv;
        delete vu;
    }

    /// @brief 頂点 `u`, `v` が同じ連結成分に属するか判定する
    /// @complexity 償却 $O(\log n)$
    bool same(int u, int v) { return get_root(vertex_node[u]) == get_root(vertex_node[v]); }

    /// @brief 頂点 `u` の値を `val` に更新する
    /// @complexity 償却 $O(\log n)$
    void set(int u, const T &val) {
        Node *nd = vertex_node[u];
        splay(nd);
        nd->val = val;
        update(nd);
    }

    /// @brief 頂点 `u` の値を返す
    /// @complexity 償却 $O(\log n)$
    T get(int u) {
        Node *nd = vertex_node[u];
        splay(nd);
        return nd->val;
    }

    /// @brief `p` を親とした頂点 `v` の部分木のモノイド積を返す
    /// @details `p == -1` または `p == v` のときは `v` の連結成分全体を返す。
    /// @complexity 償却 $O(\log n)$
    T get_subtree(int v, int p = -1) {
        if (p == -1 || p == v) {
            Node *nd = vertex_node[v];
            splay(nd);
            return nd->sum;
        }

        auto it_pv = edge_node.find({p, v});
        assert(it_pv != edge_node.end());
        Node *pv = it_pv->second;
        Node *vp = edge_node[{v, p}];

        reroot(p);

        splay(vp);
        Node *C = vp->r;
        Node *AB_pv = vp->l;
        if (C) C->par = nullptr;
        if (AB_pv) AB_pv->par = nullptr;
        vp->l = vp->r = nullptr;
        update(vp);

        splay(pv);
        Node *B = pv->r;
        Node *A = pv->l;
        if (B) B->par = nullptr;
        if (A) A->par = nullptr;
        pv->l = pv->r = nullptr;
        update(pv);

        T res = B ? B->sum : M::id();

        pv->l = A;
        if (A) A->par = pv;
        pv->r = B;
        if (B) B->par = pv;
        update(pv);

        vp->l = pv;
        pv->par = vp;
        vp->r = C;
        if (C) C->par = vp;
        update(vp);

        return res;
    }

    /// @brief `p` を親とした頂点 `v` の部分木サイズを返す
    /// @details `p == -1` または `p == v` のときは `v` の連結成分サイズを返す。
    /// @complexity 償却 $O(\log n)$
    int get_size(int v, int p = -1) {
        if (p == -1 || p == v) {
            Node *nd = vertex_node[v];
            splay(nd);
            return nd->sz;
        }
        auto it_pv = edge_node.find({p, v});
        assert(it_pv != edge_node.end());
        Node *pv = it_pv->second;
        Node *vp = edge_node[{v, p}];

        reroot(p);

        splay(vp);
        Node *C = vp->r;
        Node *AB_pv = vp->l;
        if (C) C->par = nullptr;
        if (AB_pv) AB_pv->par = nullptr;
        vp->l = vp->r = nullptr;
        update(vp);

        splay(pv);
        Node *B = pv->r;
        Node *A = pv->l;
        if (B) B->par = nullptr;
        if (A) A->par = nullptr;
        pv->l = pv->r = nullptr;
        update(pv);

        int res = B ? B->sz : 0;

        pv->l = A;
        if (A) A->par = pv;
        pv->r = B;
        if (B) B->par = pv;
        update(pv);

        vp->l = pv;
        pv->par = vp;
        vp->r = C;
        if (C) C->par = vp;
        update(vp);

        return res;
    }

  private:
    bool is_root(Node *t) { return !t->par; }

    void update(Node *t) {
        if (!t) return;
        t->sum = t->val;
        t->sz = (t->u == t->v) ? 1 : 0;
        if (t->l) {
            t->sum = M::op(t->l->sum, t->sum);
            t->sz += t->l->sz;
        }
        if (t->r) {
            t->sum = M::op(t->sum, t->r->sum);
            t->sz += t->r->sz;
        }
    }

    void rotate(Node *t) {
        Node *p = t->par;
        Node *pp = p->par;
        if (p->l == t) {
            p->l = t->r;
            if (t->r) t->r->par = p;
            t->r = p;
        } else {
            p->r = t->l;
            if (t->l) t->l->par = p;
            t->l = p;
        }
        p->par = t;
        t->par = pp;
        if (pp) {
            if (pp->l == p) pp->l = t;
            else pp->r = t;
        }
        update(p);
        update(t);
    }

    void splay(Node *t) {
        if (!t) return;
        while (!is_root(t)) {
            Node *p = t->par;
            if (!is_root(p)) {
                Node *pp = p->par;
                if ((pp->l == p) == (p->l == t)) rotate(p);
                else rotate(t);
            }
            rotate(t);
        }
    }

    Node *join(Node *l, Node *r) {
        if (!l) return r;
        if (!r) return l;
        while (l->r) l = l->r;
        splay(l);
        l->r = r;
        r->par = l;
        update(l);
        return l;
    }

    void reroot(int v) {
        Node *nd = vertex_node[v];
        splay(nd);
        Node *l = nd->l;
        if (l) {
            l->par = nullptr;
            nd->l = nullptr;
            update(nd);
            join(nd, l);
        }
    }

    Node *get_root(Node *t) {
        if (!t) return nullptr;
        splay(t);
        while (t->l) t = t->l;
        splay(t);
        return t;
    }
};
