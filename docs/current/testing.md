---
title: テストと verify
---

# テストと verify

## 正しさの確かめ方

- 正しさは**ランダムテストで naive 実装と突き合わせる**。
- `test/` の `*.test.cpp` には先頭に検証用問題の URL を書き、competitive-verifier が
  ジャッジに対して実行する。

## verify 用問題の選び方

1. Library Checker
2. yukicoder
3. AOJ

この順で探す。素直に対応する問題がなければ **verify は保留**する
（competitive-verifier の UNIT_TEST は使わない）。各ジャッジでの探し方とテストデータの取得方法は
[verify-problems.md](verify-problems.md)。

## test ファイルの置き場所と名前

**ファイル名は問題 ID にする**。問題 ID は先頭に書く URL の末尾そのもので、大文字・桁の
0 埋めも URL に合わせる（検証するライブラリ名や略称は使わない）。

| ジャッジ | ディレクトリ | 例 |
| --- | --- | --- |
| Library Checker | `test/yosupo/<カテゴリ>/`（Library Checker の分類） | `graph/scc.test.cpp` |
| AOJ のコース問題 | `test/aoj/course/` | `CGL_1_C.test.cpp` |
| AOJ のそれ以外 | `test/aoj/challenge/` | `0558.test.cpp` |
| yukicoder | `test/yukicoder/` | `263.test.cpp` |

同じ問題で複数のライブラリを verify するときは、2 本目以降を
`<問題 ID>.<区別するライブラリ名>.test.cpp` にする（例: `shortest_path.traced.test.cpp`）。
区切りを `.` にするのは、`_` を含む問題 ID と見分けるため。

Library Checker のカテゴリは、library-checker-problems の `categories.toml` にある分類名を
snake_case にしたもの（`Linear Algebra` なら `linear_algebra`）。`categories.toml` に
載っていない問題は、問題が置かれているリポジトリのディレクトリに合わせる。

これらは `mise run test-names`（`tools/check_test_names.py`）と CI が検査する。ただし
Library Checker の問題がそのカテゴリに属するかはネットワークが要るので検査しない。
カテゴリ名の一覧はスクリプトに持たせているので、`categories.toml` に分類が増えたら追随させる。

## ヘッダを変更したとき

まずローカルで構文チェックする。CI ログを取りに行くより速く、失敗の大半はここで再現できる。

```sh
g++ -std=c++23 -I lib -Wall -Wextra -fsyntax-only <test_file>
```

そのヘッダを使う test を洗い出してまとめて確認する（逆依存チェック）。

```sh
grep -rl <header_basename> lib test | grep '\.test\.cpp$' \
  | xargs -I{} g++ -std=c++23 -I lib -fsyntax-only {}
```

transitive な依存は `oj-bundle <test>` で展開して確認する。

標準ヘッダの暗黙依存を外してテストが壊れたら、テスト側に明示 include を補う
（[coding-style.md](coding-style.md)）。

## CI

CI の失敗を追う手順とトークンを使わない調べ方は [ci.md](ci.md)。
