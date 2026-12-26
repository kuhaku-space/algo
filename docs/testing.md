# テストと verify

## 正しさの確かめ方

- ランダムな入力で naive 実装と突き合わせる。
- verify 用の問題は Library Checker、yukicoder、AOJ の順に探す（探し方は `docs/verify-problems.md`）。素直に対応する問題がなければ verify を保留する。competitive-verifier の UNIT_TEST は使わない。

## test の置き場所と名前

- 先頭行に `// competitive-verifier: PROBLEM <URL>` を書く。
- ファイル名は問題 ID にする。ID は URL の末尾そのまま（大文字や 0 埋めも合わせる）。
- 同じ問題で 2 本目以降は `<問題 ID>.<ライブラリ名>.test.cpp` にする（`_` を含む ID と区別するため `.` で区切る）。

| ジャッジ | ディレクトリ |
| --- | --- |
| Library Checker | `test/yosupo/<分類>/`。分類は library-checker-problems の `categories.toml` の名前を snake_case にしたもの。載っていない問題はリポジトリのディレクトリ名 |
| AOJ のコース問題 | `test/aoj/course/` |
| AOJ のそれ以外 | `test/aoj/challenge/` |
| yukicoder | `test/yukicoder/` |

## Library Checker の test

そのまま提出して他の提出と速度を比べられるように書く。

- 1 ファイルで動かす実装は 1 つにする。同じ問題を解く別の実装は、assert で突き合わせずに別ファイルへ分け、それぞれの出力をジャッジに判定させる。
- 答えに要らない検算をしない。
- 入出力の同期を切るのは、切ると 3 倍以上かつ 0.3 秒以上速くなる問題だけにする。同じ問題のファイルではそろえる。
- 提出は `mise run submit -f ../test/yosupo/<分類>/<ファイル>`（bundle してクリップボードに入れ、問題ページを開く）。

## CI が落ちたとき

- まず `mise run syntax-check` で再現する。失敗の大半はコンパイルエラー。
- 状態は `gh ... --json <field> -q <expr>` で必要な所だけ取る。ログは `gh run view --job <id> --log-failed` で 1 ジョブだけ見る。全シャードの `--log` を回さない。
- 落ちた test は、`docs-and-check` ジョブの `Report merged result summary` にある `N file(s) still failing` の行で特定する。
- CI をポーリングしない。auto-merge に任せる。
- 同じ URL を取り直さない。巨大なログや外部ファイルを読む必要があるときはサブエージェントに任せ、結論だけ受け取る。
- 実行時間の変化は `Report timing summary` に出るが、ばらつきが大きいので参考値として扱う。
