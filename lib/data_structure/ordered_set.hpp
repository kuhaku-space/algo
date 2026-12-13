#pragma once
#include <algorithm>
#include <cassert>
#include <optional>
#include <utility>
#include <vector>

/// @brief 順序集合・多重集合（AVL 木）
/// @complexity 検索・更新・順位・区間和は $O(\log n)$
template <class T, bool Multi = false>
struct OrderedSet {
  private:
    struct Node {
        using pointer = Node *;

        T val, sum;
        int height, size;
        pointer left, right;

        constexpr Node(T _val) : val(_val), sum(_val), height(1), size(1), left(nullptr), right(nullptr) {}

        static constexpr T get_sum(pointer node) { return node == nullptr ? T() : node->sum; }
        static constexpr int get_height(pointer node) { return node == nullptr ? 0 : node->height; }
        static constexpr int get_size(pointer node) { return node == nullptr ? 0 : node->size; }
        static constexpr int get_balance_factor(pointer node) {
            return node == nullptr ? 0 : Node::get_height(node->left) - Node::get_height(node->right);
        }

        constexpr void recompute() {
            sum = Node::get_sum(left) + val + Node::get_sum(right);
            height = std::max(Node::get_height(left), Node::get_height(right)) + 1;
            size = Node::get_size(left) + Node::get_size(right) + 1;
        }

        // malloc 呼び出しを減らすため、まとめて確保した領域から前から順に切り出す。
        // 解放したノードは使い回す。生きているノードが無くなったら先頭から切り出し直すので、
        // 集合を作っては捨てる使い方でもメモリは増えず、確保順に並ぶ連続領域を使い続けられる。
        // それ以外で解放したノードはアドレスを配列に積んで再利用する（ノード自体を読まずに取り出せる）
        static constexpr std::size_t chunk_size = 1 << 16;
        static inline std::vector<Node *> chunks;
        static inline std::size_t chunk_id = 0, chunk_pos = 0, live = 0;
        static inline std::vector<Node *> free_nodes;

        static void *operator new(std::size_t) {
            ++live;
            if (!free_nodes.empty()) {
                Node *res = free_nodes.back();
                free_nodes.pop_back();
                return res;
            }
            if (chunk_pos == chunk_size) ++chunk_id, chunk_pos = 0;
            if (chunk_id == chunks.size()) {
                chunks.push_back(static_cast<Node *>(::operator new(chunk_size * sizeof(Node))));
            }
            return chunks[chunk_id] + (chunk_pos++);
        }
        static void operator delete(void *ptr) noexcept {
            if (--live == 0) {
                free_nodes.clear();
                chunk_id = chunk_pos = 0;
            } else {
                free_nodes.push_back(static_cast<Node *>(ptr));
            }
        }
    };

  public:
    /// @brief 内部ノード型
    /// @complexity 型エイリアスで実行時計算量はない
    using node_type = Node;

    /// @brief 内部ノードへのpointer型
    /// @complexity 型エイリアスで実行時計算量はない
    using node_ptr = typename Node::pointer;

    /// @brief 空集合を構築する
    /// @complexity $O(1)$
    constexpr OrderedSet() : root(nullptr) {}

    /// @brief 列vの要素から構築する
    /// @complexity $O(n\log n)$
    constexpr OrderedSet(std::vector<T> v) : root(nullptr) {
        std::sort(v.begin(), v.end());
        if constexpr (!Multi) v.erase(std::unique(v.begin(), v.end()), v.end());
        auto build = [&v](auto self, int l, int r) -> node_ptr {
            if (l == r) return nullptr;
            int m = (l + r) >> 1;
            auto node = new Node(v[m]);
            node->left = self(self, l, m);
            node->right = self(self, m + 1, r);
            node->recompute();
            return node;
        };
        root = build(build, 0, v.size());
    }

    /// @brief 要素を複製して構築する
    /// @complexity $O(n)$
    OrderedSet(const OrderedSet &rhs) : root(copy(rhs.root)) {}

    /// @brief 要素を引き継いで構築する
    /// @complexity $O(1)$
    OrderedSet(OrderedSet &&rhs) noexcept : root(std::exchange(rhs.root, nullptr)) {}

    /// @brief 代入する
    /// @complexity コピーは $O(n)$、ムーブは $O(1)$
    OrderedSet &operator=(OrderedSet rhs) noexcept {
        std::swap(root, rhs.root);
        return *this;
    }

    /// @brief 全ノードを解放する
    /// @complexity $O(n)$
    ~OrderedSet() { destroy(root); }

    /// @brief 空か返す
    /// @complexity $O(1)$
    constexpr bool empty() const { return root == nullptr; }

    /// @brief 要素数を返す
    /// @complexity $O(1)$
    constexpr int size() const { return Node::get_size(root); }

    /// @brief valを挿入する
    /// @complexity $O(\log n)$
    void insert(T val) {
        // 根から挿入位置までの各ノードを指すリンクを積む。AVL 木の高さは要素数 2^31 未満で 45 以下
        node_ptr *links[max_height];
        int depth = 0;
        node_ptr *link = &root;
        while (*link) {
            node_ptr node = *link;
            links[depth++] = link;
            if (val < node->val) {
                link = &node->left;
            } else {
                if constexpr (!Multi) {
                    if (!(node->val < val)) return;
                }
                link = &node->right;
            }
        }
        *link = new Node(val);
        // 葉から根へ戻りながら更新する。部分木の高さが変わらなくなったら、それより上は
        // 高さも釣り合いも変わらないので、兄弟ノードを読まずに要素数と総和だけ足す
        bool grown = true;
        while (depth--) {
            node_ptr node = *links[depth];
            ++node->size;
            node->sum += val;
            if (!grown) continue;
            int hl = Node::get_height(node->left), hr = Node::get_height(node->right);
            if (hl - hr > 1 || hr - hl > 1) {
                // 挿入後の回転で部分木の高さは挿入前に戻る
                *links[depth] = rebalance(node);
                grown = false;
            } else {
                int h = std::max(hl, hr) + 1;
                if (h == node->height) grown = false;
                else node->height = h;
            }
        }
    }

    /// @brief valを1個削除する
    /// @complexity $O(\log n)$
    void erase(T val) { root = erase(root, val); }

    /// @brief 最小要素を削除する
    /// @complexity $O(\log n)$
    void pop_front() { root = erase(root, front()); }

    /// @brief 最大要素を削除する
    /// @complexity $O(\log n)$
    void pop_back() { root = erase(root, back()); }

    /// @brief 最小要素を返す
    /// @complexity $O(\log n)$
    T front() {
        assert(root);
        node_ptr node = root;
        while (node->left) node = node->left;
        return node->val;
    }

    /// @brief 最大要素を返す
    /// @complexity $O(\log n)$
    T back() {
        assert(root);
        node_ptr node = root;
        while (node->right) node = node->right;
        return node->val;
    }

    /// @brief 0-indexedでk番目に小さい要素を返す
    /// @complexity $O(\log n)$
    T at(int k) const {
        assert(0 <= k && k < size());
        node_ptr node = root;
        while (true) {
            int c = Node::get_size(node->left);
            if (c == k) break;
            if (k < c) node = node->left;
            else node = node->right, k -= c + 1;
        }
        return node->val;
    }

    /// @brief valの個数を返す
    /// @complexity $O(\log n)$
    int count(T val) const { return upper_bound(val) - lower_bound(val); }

    /// @brief valを含むか返す
    /// @complexity $O(\log n)$
    bool contains(T val) const {
        node_ptr node = root;
        while (node && node->val != val) node = (val < node->val ? node->left : node->right);
        return node != nullptr;
    }

    /// @brief val未満の要素数を返す
    /// @complexity $O(\log n)$
    int lower_bound(T val) const {
        int res = 0;
        node_ptr node = root;
        while (node) {
            if (!(node->val < val)) node = node->left;
            else res += Node::get_size(node->left) + 1, node = node->right;
        }
        return res;
    }

    /// @brief val以下の要素数を返す
    /// @complexity $O(\log n)$
    int upper_bound(T val) const {
        int res = 0;
        node_ptr node = root;
        while (node) {
            if (val < node->val) node = node->left;
            else res += Node::get_size(node->left) + 1, node = node->right;
        }
        return res;
    }

    /// @brief val以下で最大の要素を返す
    /// @complexity $O(\log n)$
    std::optional<T> floor(T val) const {
        std::optional<T> res = std::nullopt;
        node_ptr node = root;
        while (node) {
            if (!(val < node->val)) res = node->val, node = node->right;
            else node = node->left;
        }
        return res;
    }

    /// @brief val以上で最小の要素を返す
    /// @complexity $O(\log n)$
    std::optional<T> ceil(T val) const {
        std::optional<T> res = std::nullopt;
        node_ptr node = root;
        while (node) {
            if (!(node->val < val)) res = node->val, node = node->left;
            else node = node->right;
        }
        return res;
    }

    /// @brief 小さい方からk個の総和を返す
    /// @complexity $O(\log n)$
    T prefix_sum(int k) const {
        assert(0 <= k && k <= size());
        if (k == size()) return Node::get_sum(root);
        T res{};
        node_ptr node = root;
        while (node && k) {
            int c = Node::get_size(node->left);
            if (k < c) {
                node = node->left;
            } else {
                res += Node::get_sum(node->left);
                if (k == c) break;
                res += node->val;
                node = node->right, k -= c + 1;
            }
        }
        return res;
    }

    /// @brief 大きい方からk個の総和を返す
    /// @complexity $O(\log n)$
    T suffix_sum(int k) const {
        assert(0 <= k && k <= size());
        if (k == size()) return Node::get_sum(root);
        T res{};
        node_ptr node = root;
        while (node && k) {
            int c = Node::get_size(node->right);
            if (k < c) {
                node = node->right;
            } else {
                res += Node::get_sum(node->right);
                if (k == c) break;
                res += node->val;
                node = node->left, k -= c + 1;
            }
        }
        return res;
    }

  private:
    static constexpr int max_height = 64;

    node_ptr root;

    static node_ptr copy(node_ptr node) {
        if (node == nullptr) return nullptr;
        node_ptr res = new Node(*node);
        res->left = copy(node->left);
        res->right = copy(node->right);
        return res;
    }

    static void destroy(node_ptr node) {
        if (node == nullptr) return;
        destroy(node->left);
        destroy(node->right);
        delete node;
    }

    constexpr node_ptr rotate_left(node_ptr node) {
        assert(node);
        node_ptr pivot = node->right;
        assert(pivot);
        node->right = pivot->left;
        pivot->left = node;
        node->recompute();
        pivot->recompute();
        return pivot;
    }

    constexpr node_ptr rotate_right(node_ptr node) {
        assert(node);
        node_ptr pivot = node->left;
        assert(pivot);
        node->left = pivot->right;
        pivot->right = node;
        node->recompute();
        pivot->recompute();
        return pivot;
    }

    constexpr node_ptr rotate_left_right(node_ptr node) {
        node->left = rotate_left(node->left);
        node = rotate_right(node);
        return node;
    }

    constexpr node_ptr rotate_right_left(node_ptr node) {
        node->right = rotate_right(node->right);
        node = rotate_left(node);
        return node;
    }

    constexpr node_ptr rebalance(node_ptr node) {
        int bf = Node::get_balance_factor(node);
        if (bf < -1) {
            if (Node::get_balance_factor(node->right) >= 1) node = rotate_right_left(node);
            else node = rotate_left(node);
        } else if (bf > 1) {
            if (Node::get_balance_factor(node->left) <= -1) node = rotate_left_right(node);
            else node = rotate_right(node);
        } else {
            node->recompute();
        }
        return node;
    }

    node_ptr erase(node_ptr node, T val) {
        if (node == nullptr) return nullptr;
        if (val < node->val) {
            node->left = erase(node->left, val);
        } else if (node->val < val) {
            node->right = erase(node->right, val);
        } else if (node->right == nullptr) {
            node_ptr res = node->left;
            delete node;
            return res;
        } else {
            node->right = erase_min(node->right, node->val);
        }
        return rebalance(node);
    }

    // 最小のノードを外して解放し、その値を min に書き出す
    node_ptr erase_min(node_ptr node, T &min) {
        if (node->left == nullptr) {
            min = node->val;
            node_ptr res = node->right;
            delete node;
            return res;
        }
        node->left = erase_min(node->left, min);
        return rebalance(node);
    }
};
