# verify 用問題の探し方

## Library Checker

問題は yosupo06/library-checker-problems の `<カテゴリ>/<問題名>/` にある。問題文は `task.md`、入力例は `gen/example_*.in`。

```sh
gh api repos/yosupo06/library-checker-problems/contents --jq '.[] | select(.type=="dir") | .name'
gh api repos/yosupo06/library-checker-problems/contents/geo --jq '.[].name'
gh api repos/yosupo06/library-checker-problems/contents/geo/static_convex_hull/task.md --jq .content | base64 -d
```

## yukicoder

全問題の一覧を取ってタイトルで絞る。問題ページは `https://yukicoder.me/problems/no/<No>`。

```sh
curl -sS https://yukicoder.me/api/v1/problems | python3 -I -c "import json,sys; [print(p['No'], p['Title']) for p in json.load(sys.stdin) if '最近' in p['Title']]"
```

## AOJ

- メイン API は `https://onlinejudge.u-aizu.ac.jp/api/`、テストデータは `https://judgedat.u-aizu.ac.jp/`。旧 `judgeapi.u-aizu.ac.jp` は接続できない（パスは同じなので、古い記事の URL は基点を差し替えれば使える）。
- タイトルで検索: `/api/problems/titles/{keyword}`（例: `Super%20Star`）
- ID で引く: `/api/problems/ids/{id}`（`/api/problems/{id}` は無い）
- ボリュームの一覧: `/api/problems/volumes/{volume}`
- 問題文: `/api/resources/descriptions/{ja|en}/{id}`（JSON の `html`）。`onlinejudge.u-aizu.ac.jp/resources/...` は 500 を返すことがあるので使わない。

テストデータ（`/testcases/{id}/{serial}` は入出力を JSON で返す）:

```sh
curl -sS https://judgedat.u-aizu.ac.jp/testcases/1231/header   # ケースの一覧（serial）
curl -sS https://judgedat.u-aizu.ac.jp/testcases/1231/1/in     # 入力
curl -sS https://judgedat.u-aizu.ac.jp/testcases/1231/1/out    # 出力
```

CI に出す前に全ケースで確かめたいときは、これで取得してローカルで実行する。`ERROR` を指定した問題は許容誤差で比べる。
