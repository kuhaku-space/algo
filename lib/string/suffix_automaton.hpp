#pragma once
#include <array>
#include <map>
#include <utility>
#include <vector>

namespace internal {

/// @brief Suffix Automaton の共通実装
/// @details 部分文字列を受理する最小DFAをオンライン構築する。
/// 遷移の持ち方は `Transition` が決める。`Transition` は遷移表の型 `table_type`、文字の型 `value_type`、
/// 遷移表を空にする `init(table)`、遷移先へのポインタ（無ければ `nullptr`）を返す `find(table, c)`、
/// 無い遷移を追加する `set(table, c, to)` を持つ。
/// @tparam Transition 遷移の持ち方
/// @complexity 長さnの構築は遷移の参照・更新 $O(n)$ 回。状態数は $O(n)$
template <class Transition>
struct SuffixAutomatonBase {
    /// @brief 文字の型
    /// @complexity 型エイリアスのため実行時コストなし
    using value_type = typename Transition::value_type;

    /// @brief Suffix Automatonの1状態
    /// @complexity 状態の構築は遷移表の初期化と同じ
    struct Node {
        /// @brief この状態が表す最長文字列の長さ
        /// @complexity $O(1)$
        int len;

        /// @brief suffix link先の状態ID
        /// @complexity $O(1)$
        int link;

        /// @brief 文字ごとの遷移
        /// @details `SuffixAutomaton` では `std::map`、`StringSuffixAutomaton` では遷移が無い文字を
        /// `-1` とする `std::array`
        /// @complexity 参照・更新は `SuffixAutomaton` が $O(\log\sigma)$、`StringSuffixAutomaton` が $O(1)$
        typename Transition::table_type next;

        /// @brief 長さとsuffix linkから状態を構築する
        /// @complexity `SuffixAutomaton` が $O(1)$、`StringSuffixAutomaton` が $O(\sigma)$
        Node(int _len, int _link) : len(_len), link(_link), next() { Transition::init(next); }
    };

    /// @brief 全状態
    /// @complexity 参照は $O(1)$
    std::vector<Node> nodes;

    /// @brief 文字列全体に対応する末尾状態
    /// @complexity 参照は $O(1)$
    int last;

    /// @brief 初期状態だけを持つautomatonを構築する
    /// @complexity 状態1つの構築と同じ
    SuffixAutomatonBase() {
        nodes.emplace_back(0, -1);
        last = 0;
    }

    /// @brief 列sからautomatonを構築する
    /// @complexity `SuffixAutomaton` が $O(n\log\sigma)$、`StringSuffixAutomaton` が $O(n\sigma)$
    template <class Container>
    explicit SuffixAutomatonBase(const Container &s) : SuffixAutomatonBase() {
        for (auto c : s) extend(c);
    }

    /// @brief 末尾に文字cを追加する
    /// @complexity `SuffixAutomaton` が償却 $O(\log\sigma)$、`StringSuffixAutomaton` が償却 $O(\sigma)$
    void extend(value_type c) {
        int cur = nodes.size();
        nodes.emplace_back(nodes[last].len + 1, -1);

        int p = last;
        while (p != -1 && !Transition::find(nodes[p].next, c)) {
            Transition::set(nodes[p].next, c, cur);
            p = nodes[p].link;
        }

        if (p == -1) {
            nodes[cur].link = 0;
        } else {
            int q = *Transition::find(nodes[p].next, c);
            if (nodes[p].len + 1 == nodes[q].len) {
                nodes[cur].link = q;
            } else {
                int clone = nodes.size();
                int q_link = nodes[q].link;
                nodes.emplace_back(nodes[p].len + 1, q_link);
                nodes[clone].next = nodes[q].next;

                while (p != -1) {
                    int *to = Transition::find(nodes[p].next, c);
                    if (!to || *to != q) break;
                    *to = clone;
                    p = nodes[p].link;
                }
                nodes[q].link = nodes[cur].link = clone;
            }
        }
        last = cur;
    }

    /// @brief 現在の照合状態へ文字cを追加した状態と一致長を返す
    /// @complexity 単発最悪は遷移の参照 $O(n)$ 回、文字列を順に処理する場合は償却 $O(1)$ 回
    /// （1回は `SuffixAutomaton` が $O(\log\sigma)$、`StringSuffixAutomaton` が $O(1)$）
    std::pair<int, int> next_state(int state, int len, value_type c) const {
        const int *to;
        while (!(to = Transition::find(nodes[state].next, c)) && state != 0) {
            state = nodes[state].link;
            len = nodes[state].len;
        }
        if (to) {
            state = *to;
            len++;
        }
        return {state, len};
    }

    /// @brief 状態数を返す
    /// @complexity $O(1)$
    int size() const { return nodes.size(); }
};

// 遷移を std::map で持つ
template <class T>
struct MapTransition {
    using value_type = T;
    using table_type = std::map<T, int>;
    static void init(table_type &) {}
    static int *find(table_type &table, T c) {
        auto it = table.find(c);
        return it == table.end() ? nullptr : &it->second;
    }
    static const int *find(const table_type &table, T c) {
        auto it = table.find(c);
        return it == table.end() ? nullptr : &it->second;
    }
    static void set(table_type &table, T c, int to) { table.emplace(c, to); }
};

// 遷移を BASE からの差を添字とする std::array で持つ。遷移が無ければ -1
template <int ALPHABET_SIZE, char BASE>
struct ArrayTransition {
    using value_type = char;
    using table_type = std::array<int, ALPHABET_SIZE>;
    static void init(table_type &table) { table.fill(-1); }
    static int *find(table_type &table, char c) {
        int &to = table[c - BASE];
        return to == -1 ? nullptr : &to;
    }
    static const int *find(const table_type &table, char c) {
        const int &to = table[c - BASE];
        return to == -1 ? nullptr : &to;
    }
    static void set(table_type &table, char c, int to) { table[c - BASE] = to; }
};

}  // namespace internal

/// @brief Suffix Automaton
/// @details 任意の比較可能な要素型に対し、部分文字列を受理する最小DFAをオンライン構築する。
/// 遷移は `std::map` で持つ。固定英字向けには `StringSuffixAutomaton` を利用できる。
/// @complexity 長さnの構築は $O(n\log\sigma)$、状態数は $O(n)$
template <class T = char>
struct SuffixAutomaton : internal::SuffixAutomatonBase<internal::MapTransition<T>> {
    using internal::SuffixAutomatonBase<internal::MapTransition<T>>::SuffixAutomatonBase;
};

/// @brief 固定alphabet向けSuffix Automaton
/// @details 遷移は `BASE` からの差を添字とする長さ `ALPHABET_SIZE` の配列で持つ。
/// @complexity 長さnの構築は $O(n\sigma)$（$\sigma$ は `ALPHABET_SIZE`）、状態数は $O(n)$
template <int ALPHABET_SIZE = 26, char BASE = 'a'>
struct StringSuffixAutomaton : internal::SuffixAutomatonBase<internal::ArrayTransition<ALPHABET_SIZE, BASE>> {
    using internal::SuffixAutomatonBase<internal::ArrayTransition<ALPHABET_SIZE, BASE>>::SuffixAutomatonBase;
};
