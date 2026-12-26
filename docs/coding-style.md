# コーディング規約

## 置き場所と include

- include ルートは `lib/`。ヘッダ間も `lib/` からの相対パスで書く（`#include "number_theory/modint.hpp"`）。
- ディレクトリは上から順に、最初に当てはまるものにする。
  1. 名前に `persistent` を含む → `persistent/`
  2. 分野に固有 → その分野。分野は使い道ではなく扱う対象で決める: グラフ・木（`graph/`）、フロー・マッチング（`flow/`）、文字列（`string/`）、点・図形（`geometry/`）、整数・有理数とその数値型（`number_theory/`）、数え上げに現れる数（`combinatorics/`）、多項式・形式的冪級数・数列（`polynomial/`）、行列・ベクトル空間（`linear_algebra/`）、式（`parser/`）、乱数（`random/`）。DP は手法なので分野にしない
  3. モノイド・半環など代数構造の定義 → `algebra/`
  4. 構築したオブジェクトに問い合わせ・更新を繰り返すもの → `data_structure/`（`CoordinateCompression`・`Doubling` も）
  5. 入力から結果を 1 回で返すもの → `algorithm/`。クエリを溜めて `solve` を 1 回呼ぶクラス（`Mo`）も
- セグ木・ヒープなどファミリ専用のディレクトリを作らない（ファミリの境界は曖昧で、置き場所を思い出す必要が生じる）。
- 既存実装へ転送するだけのアダプタは、その実装と同じヘッダに置く（別ファイルだと追随漏れが diff に出ない）。例: `CompressedWaveletMatrix`、`StringSuffixAutomaton`、`StaticModint`。
- 共通の基底を持つ兄弟クラスも同じヘッダに置く。例: `Mo`・`RollbackMo`（基底 `MoBase`）。

## 基本

- C++23。全ヘッダの先頭に `#pragma once`。
- 標準ヘッダは明示的に include する（`<bits/stdc++.h>` や `template/atcoder.hpp` に頼らない）。外してテストが壊れたら、テスト側に include を補う。
- SFINAE より concept、サイズは `std::bit_ceil`、円周率は `std::numbers::pi` を使う。
- コメントは日本語の行コメントだけ。Doxygen は `///`、実装コメントは `//`。
- 浮動小数点から整数への丸めは `std::llround`（`T(x + 0.5)` は負値で誤る）。
- 書式は clang-format に従う（pre-commit フックが自動で整形する）。

## 命名

- 型（struct・class、モノイド、値型）は PascalCase。namespace・concept・関数・メンバ型エイリアス・変数は snake_case。テンプレート引数は短い大文字か PascalCase。
- 同じ役割を複数のアルゴリズムで実装しうる構造は、アルゴリズム名ではなく役割名を公開名にする（`OrderedSet`、`DynamicSequence`）。関数名にも俗称を使わない（`meguru_binary_search` ではなく `binary_search_boundary`）。固有の API のために名指しで使う実装（`treap`、`splay_tree` など）と、代替が並立しない標準的な呼び名（`segment_tree` など）は改名しない。
- ファイル名は中身の公開名に合わせる（`CoordinateCompression` なら `coordinate_compression.hpp`）。
- メンバ変数に `_` を付けない。同名のアクセサと衝突するときだけ付ける（`_size`）。コンストラクタ引数がメンバと衝突するときは引数側に付ける（`PrefixSum(int _n) : n(_n)`）。
- 同じ役割の引数は、構造をまたいで同じ名前・同じ順序にする（`Mo`・`RollbackMo` の `solve` はコールバックを先に、`answer` を最後に置く）。

## ドメイン別

- グラフ: `graph_type` / `weighted_graph_type` の concept で書き、`ListGraph<T>` と `CsrGraph<T>` の両方に対応させる。
- ヒープ: `Key` が順序の基準、`Value` が付随データ。API は `push(key, value)` / `top() -> pair<key, value>` / `update(handle, key)`。`shortest_path` では `Heap<距離, 頂点, Comp>` として使う。
- 「付随データなし」を表す型引数 `void` は、部分特殊化せず `std::conditional_t<std::is_void_v<V>, std::monostate, V>` に正規化して本体を 1 つにする（API の差は `if constexpr`、空のメンバは `[[no_unique_address]]`）。例: `RadixHeap`、`Doubling`。`void` で別のデータ構造を選ぶもの（`MatrixGraph<void>` が `vector<vector<bool>>` を持つなど）は部分特殊化のままにする。

## 変更の方針

- 後方互換のために設計を曲げない（外部の利用者はいない）。破壊的変更をしたら `grep -rn <old_name> lib test` で参照を洗い出し、すべて直す。古い API を残さない。
- 各操作の時間計算量を既存より悪くしない。可読性より計算量を優先する。どうしても変えるときは、妥当性を示して合意を取る。
- 高速化では平均ではなく最悪ケースを速くする。制約上限の入力と、その実装が苦手とする入力を含めてケースごとに測り、合計や平均ではなく最も遅いケースの時間で採否を決める。最も遅いケースが速くなるなら、他のケースが多少遅くなってもよい。
- 空間計算量は実用範囲なら問わないが、不要なコピーや確保は避ける。
