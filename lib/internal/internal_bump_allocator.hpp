#pragma once
#include <cstddef>
#include <new>

namespace internal {

/// @brief 解放しないノード型に、まとめて確保した領域から順に切り出すクラス単位の `operator new` を与える（CRTP）
/// @details `struct Node : internal::BumpAllocated<Node> { ... };` と継承すると、`new Node(...)` は
///          `ChunkSize` 個分ずつ確保した領域から 1 個ずつ切り出し、`delete` は何もしない。
///          malloc の呼び出し回数を減らすためのもので、削除したノードを再利用しない構造にだけ使う。
/// @tparam Node 派生型
/// @tparam ChunkSize 1 回に確保するノード数
template <class Node, std::size_t ChunkSize = std::size_t(1) << 16>
struct BumpAllocated {
    static void *operator new(std::size_t) {
        if (rest == 0) {
            chunk = static_cast<Node *>(::operator new(ChunkSize * sizeof(Node)));
            rest = ChunkSize;
        }
        --rest;
        return chunk++;
    }
    static void operator delete(void *) noexcept {}

  private:
    static inline Node *chunk = nullptr;
    static inline std::size_t rest = 0;
};

}  // namespace internal
