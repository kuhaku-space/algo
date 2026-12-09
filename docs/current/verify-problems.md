---
title: verify 用問題の探し方
---

# verify 用問題の探し方

どのジャッジを優先するか、見つからないときに保留する方針は [testing.md](testing.md) にある。
ここでは各ジャッジで問題を探す手段と、テストデータを取得する API をまとめる。

## Library Checker

問題は [yosupo06/library-checker-problems](https://github.com/yosupo06/library-checker-problems)
のカテゴリ別ディレクトリにある（`geo`・`data_structure`・`graph` など）。

```sh
gh api repos/yosupo06/library-checker-problems/contents --jq '.[] | select(.type=="dir") | .name'
gh api repos/yosupo06/library-checker-problems/contents/geo --jq '.[].name'
gh api repos/yosupo06/library-checker-problems/contents/geo/static_convex_hull/task.md --jq .content | base64 -d
```

問題文は `<カテゴリ>/<問題名>/task.md`、入力例は `gen/example_*.in` にある。

## yukicoder

全問題の一覧を API から取得し、タイトルで絞り込む。

```sh
curl -sS https://yukicoder.me/api/v1/problems \
  | python3 -I -c "import json,sys; [print(p['No'], p['Title']) for p in json.load(sys.stdin) if '最近' in p['Title']]"
```

問題ページは `https://yukicoder.me/problems/no/<No>`。

## AOJ

### API のホスト

| ホスト | 用途 |
| --- | --- |
| `https://onlinejudge.u-aizu.ac.jp/api/` | メイン API（問題一覧・問題文・提出記録など） |
| `https://judgedat.u-aizu.ac.jp/` | テストデータ |

メイン API は 2026-09-07 に `https://judgeapi.u-aizu.ac.jp/` から移行した。judgeapi には接続できない。
パスは旧 judgeapi と同じなので、旧 API を前提にした記事やツールは基点を差し替えれば使える。
公式の仕様は <http://developers.u-aizu.ac.jp/>（HTTP のみ応答）にある。

### 問題を探す

| 目的 | エンドポイント |
| --- | --- |
| タイトルで検索 | `/api/problems/titles/{keyword}`（例: `Super%20Star`） |
| ID で引く | `/api/problems/ids/{id}`（`/api/problems/{id}` は存在しない） |
| ボリュームの一覧 | `/api/problems/volumes/{volume}` |
| 問題文 | `/api/resources/descriptions/{ja\|en}/{id}`（JSON の `html` に本文） |

`onlinejudge.u-aizu.ac.jp/resources/descriptions/...`（Resource API）の問題文は 500 を返すことがあるので、
メイン API の問題文を使う。

### テストデータを取得する

```sh
curl -sS https://judgedat.u-aizu.ac.jp/testcases/1231/header       # ケースの一覧（serial）
curl -sS https://judgedat.u-aizu.ac.jp/testcases/1231/1/in         # 入力の本文
curl -sS https://judgedat.u-aizu.ac.jp/testcases/1231/1/out        # 出力の本文
```

`/testcases/{id}/{serial}` は入出力を JSON で返す。CI に出す前に全ケースで確かめたいときは、
これらで取得してローカルで実行し、`ERROR` を指定した問題は許容誤差で比べる。

competitive-verifier が AOJ で使うのは judgedat だけなので、メイン API の移行は CI に影響しない。
