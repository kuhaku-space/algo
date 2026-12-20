#pragma once
#include <tuple>
#include <utility>

namespace internal {

/// @brief コンテナの1要素として振る舞うproxy。値への変換・代入・`+=`・`chmax` / `chmin` ができる
/// @details コンテナの `get(keys...)` と `set(keys..., v)` を呼んで読み書きする。
///          `ref = other` は参照の張り替えではなく値の代入（`std::vector<bool>::reference` と同じ）。
/// @details `ref += x` は `set(keys..., get(keys...) + x)` と同じで、モノイドの演算ではなく `T` の `+` を使う。
/// @details `chmax` / `chmin` は hidden friend なので `chmax(seg[k], v)` と書ける。比較には `operator<` のみを使い、
///          値が変わらないときは `set` を呼ばない。
/// @tparam C 要素を持つコンテナ
/// @tparam T 要素の値の型
/// @tparam Keys 要素を指す添字の型
template <class C, class T, class... Keys>
struct ElementReference {
  public:
    ElementReference(C &self, Keys... keys) : self(self), keys(keys...) {}
    ElementReference(const ElementReference &) = default;
    // 参照の張り替えではなく値の代入(std::vector<bool>::referenceと同じ)
    ElementReference &operator=(const ElementReference &x) { return *this = T(x); }
    ElementReference &operator=(T x) {
        set(std::move(x));
        return *this;
    }
    // モノイドの演算ではなくTの+で加える
    ElementReference &operator+=(const T &x) {
        set(get() + x);
        return *this;
    }
    operator T() const { return get(); }
    // chmax(seg[k], x) / chmin(seg[k], x) をADLで解決する
    // (proxyは右辺値なのでchmax(T &, const U &)には束縛できない)
    friend bool chmax(ElementReference ref, const T &x) {
        if (!(ref.get() < x)) return false;
        ref.set(x);
        return true;
    }
    friend bool chmin(ElementReference ref, const T &x) {
        if (!(x < ref.get())) return false;
        ref.set(x);
        return true;
    }

  private:
    C &self;
    std::tuple<Keys...> keys;

    T get() const {
        return std::apply([&](const Keys &...k) -> T { return self.get(k...); }, keys);
    }
    void set(T x) const {
        std::apply([&](const Keys &...k) { self.set(k..., std::move(x)); }, keys);
    }
};

}  // namespace internal
