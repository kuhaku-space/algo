---
title: verify ワークフローの設計
---

# verify ワークフローの設計

`.github/workflows/verify.yml` と `.verify-helper/config.toml` の設計意図。
CI が落ちたときの**調べ方**は [ci.md](ci.md)。

## ジョブ構成

```
setup ──> verify（作業のある shard だけ）──┬──> docs-and-check ──> deploy（main のみ）
reference ────────────────────────────────┘
```

| ジョブ | 役割 |
| --- | --- |
| `reference` | ツールのテスト・`docs-check`・test の名前の検査 |
| `setup` | `oj-resolve` で `verify_files.json` を作り、前回の結果を取り、起動する shard を決める |
| `verify` | `SPLIT_SIZE`（10）分割のうち作業のある shard だけで検証を走らせ、shard ごとに `result.json` を上げる |
| `docs-and-check` | 結果をマージし、サイトを組み立て、最終的な合否を出す |
| `deploy` | `main` のときだけ GitHub Pages に公開する |

**必須チェックは `docs-and-check`**。`if: always()` で verify や reference が失敗しても必ず走らせ、
失敗を集約してこのジョブ自体の結論に伝播させることで、CI 失敗時のマージを確実にブロックする。

**`setup → verify → docs-and-check` が所要時間を決める経路**なので、verify に要らない仕事はここに置かない。

- `reference` は verify の入力を作らないので、`setup` から分けて並行に走らせる。
  `docs-check` が落ちても verify は走り、検証結果はキャッシュに残る。
- `verify_files.json` の受け渡しには competitive-verifier の `upload-verify-artifact` /
  `download-verify-artifact` を使わず、`actions/upload-artifact` / `actions/download-artifact` を直接使う。
  ラッパーはパスを得るためだけに pwsh を 2 回起動し、ジョブごとに約 5 秒かかっていた。

## 失敗を取りこぼさないための仕掛け

- **`fail-fast: false`** — 1 つの shard が失敗しても他をキャンセルしない。巻き添えキャンセルすると
  `result.json` が欠けたまま `docs-and-check` に渡り、不完全な結果で Check が緑になりうる。
- **欠損 shard のガード** — `needs.verify.result != 'success'` なら `docs-and-check` の先頭で即失敗させる。
  competitive-verifier の Check は欠損 shard を検知しないので、ジョブ結論への失敗伝播はこのガードに依存する。
- **起動する shard の判定は Verify の判定と一致していなければならない**（起動しなかった shard の
  test はその run で検証されない）。理由と前提は「[作業のある shard だけ起動する](#作業のある-shard-だけ起動する)」。

## 同時実行（concurrency）

- **workflow 全体は ref ごとのグループ**（`verify-<ref>`）にする。グループを全ブランチで
  共有すると、別 PR の CI が始まっただけで実行中の CI がキャンセルされ、`docs-and-check` が
  欠損 shard のガードで落ちる（2 つの PR を続けて出したときに実際に起きた）。
- **PR だけ `cancel-in-progress`**。同じ PR への push で古い実行を止めるのは無駄を省くだけで害が無い。
  `main` は push の実行をキャンセルせず順番待ちにする
  （待ちが 2 つ以上溜まったら古い待ちだけが捨てられる）。
- **`deploy` ジョブだけ全体で 1 つの `pages` グループ**にし、実行中のデプロイはキャンセルしない
  （途中で止めると Pages が中途半端な状態になりうる）。

## キャッシュ

### 検証結果（`merged-result.json`）

キーはブランチ名 + SHA。`restore-keys` で「自分のブランチの最新 → `main` → 任意のブランチ」の順に
フォールバックする。ブランチ毎のキーにしてあるのは、失敗している PR が他ブランチの基準を汚さないため。

**Pages にも公開し、キャッシュに無ければそこから取る**（`.github/actions/fetch-published-result`）。
`docs-and-check` が `verify-result.json` としてサイトに含め、`main` の deploy で公開する。
Actions のキャッシュは**アクセスが無いまま 7 日**で退避されるので、これが無いと放置後の run で
全 test を検証し直し、テストケースも全部取り直すことになる。

- 公開版は `main` の最新の結果で、キャッシュより古いことがある。古い結果で困ることは無い。
  タイムスタンプが古いほど再検証する test が増えるだけで、減ることは無い。
- 復元はキャッシュと同じパス（`$GITHUB_WORKSPACE/merged-result.json`）に置く。キャッシュは保存時の
  パスにしか復元できないので、基準結果（`baseline-result.json`）も一度ここに復元してから移す。
- **取るのは `setup` で 1 回だけ**で、artifact（`<OS>-prev-result`）で各 shard に渡す。起動する shard の
  判定と各 shard の Verify が同じ結果から判断するため。shard ごとに復元すると、その間に別の run が
  新しい結果を保存したとき食い違いうる。

**常に保存する**（verify が失敗していても）。competitive-verifier は次回、`failure` のテストを
prev-result に関わらず再検証し、`success` のテストだけタイムスタンプで省略する。だから部分的な結果を
保存しても本物の失敗を隠すことはなく、通っている多数のテストの再検証を省ける。

### 問題（テストケース）

`.competitive-verifier/cache` にテストケースとコンパイル済みバイナリが入る。これが無いと重いテストの
再検証のたびにジャッジから再ダウンロードが走り、実行時間を支配する（yosupo の 1 テストで約 107 秒の
ダウンロードが観測された）。

- **shard ごとのキー**。分割ごとにダウンロードする問題が違うので、共有キーだと最後の shard の保存が
  他を上書きしてしまう。
- **キーの末尾は中身のハッシュ**（ファイル名とサイズ。毎回コンパイルし直す `a.out` は除く）。
  復元は shard の最新エントリを取り、ハッシュが復元したキーと同じなら保存しない。キャッシュは
  上書きできないので、以前は `run_id` で毎回新しいエントリを作っていたが、何も変わらない run でも
  全 shard で約 4.4 GB をアップロードし、リポジトリ毎 10 GB の上限を押し上げていた。
- verify が失敗しても `if: always()` で保存する。部分的なダウンロードキャッシュを次に持ち越すため。
- **何も検証しない shard 00 は復元も保存もしない**
  （[作業のある shard だけ起動する](#作業のある-shard-だけ起動する)）。キャッシュ置き場には Verify が
  clone した Library Checker のリポジトリしか無く、保存するとその shard の最新エントリになって、
  次の run が本来のキャッシュではなくそれを復元してしまう。

問題キャッシュは退避されても困らない。取り直すのは、その後に検証が必要になった test の分だけで済む。

#### 注意: キャッシュの中身は shard と結び付いていない

分けるのは再検証が必要な test の並びなので、ある test がどの shard に入るかは run ごとに変わる。
各 shard のキャッシュは「過去にその shard が担当した問題」の寄せ集めで、検証する test の問題が
入っているとは限らない（入っていなければ取り直す）。

### 定期実行はしない

キャッシュを温存するための `schedule` は置かない。検証結果は Pages に残り、問題キャッシュは
退避されても必要な分だけ取り直せばよいので、温存するものが無い。外部ジャッジの再チェックにもならない。
変更の無い test は再検証しないので、定期実行で検証されるのは前回失敗した test ぐらいだった。

## 作業のある shard だけ起動する

competitive-verifier は**再検証が必要な test だけ**を shard に分けるので、変更の少ない run では
ほとんどの shard が何も検証しない。それでもジョブの起動・checkout・competitive-verifier の導入・
問題キャッシュの復元（数百 MiB〜1.3 GiB、最大約 20 秒）は毎回かかっていた。

そこで `setup` の `tools/verify_shards.py` が、Verify と同じ判定で shard ごとに検証するファイル数を数え、
**作業のある shard と shard 00 だけ**を matrix にする（`{index, work}` の並び）。
`work` が偽の shard（何も検証しない shard 00）は問題キャッシュを復元しない。

- **shard 00 は常に起動する**。各 shard の `result.json` には前回の結果の全ファイル分のコピー
  （`newest: false`）が入り、マージは `newest` を優先するだけなので、何も検証しない shard の結果は
  shard 00 の結果に含まれる（shard 00 だけのマージ結果と、何も検証しない shard を加えた
  マージ結果が一致することを確認済み）。また毎回走る軽い検証（`IGNORE` などの定数の結果）は
  shard 00 だけが出す。
- **判定は Verify と同じ材料から同じ関数で出す**。材料は verify_files.json（同じ artifact）・前回の結果
  （同じ artifact）・git のタイムスタンプ（同じコミット）・テストデータのハッシュ。ハッシュを持つのは
  Library Checker（リポジトリにコミットされた `hash.json`）と `LOCALCASE`（リポジトリ内）だけで、
  AOJ・yukicoder は常に `None` を返す。だから**判定は問題キャッシュに依存しない**。
  Library Checker のリポジトリ（約 26 MB）は判定のために clone する。
- **食い違いうるのは Library Checker の上流が `setup` と shard の起動の間に更新されたときだけ**。
  そのとき漏れうるのは「上流のテストデータが変わった test」の再検証で、こちらのコードの変更が
  検証から漏れることはない（次の run で拾われる）。
- 各 shard の数を足して再検証が必要なファイル数と一致しなければ、分割の仕組みが変わったとみなす。
  判定に失敗したとき（import できない・前回の結果が読めないなど）と同様に、警告を出して
  **全 shard を起動する**（従来の動き）。
- competitive-verifier の内部（`Verifier.current_verification_files`）を呼ぶので、
  **固定しているバージョン（`verify.yml` の `COMPETITIVE_VERIFIER_PACKAGE`）を上げたら、
  `verify/main.py` の `Verify._run` と引数が揃っているか確かめる**。

## AOJ のダウンロードに patch を当てる

verify ジョブは competitive-verifier を入れた直後に `tools/patches/competitive-verifier-aoj.patch` を当て、
AOJ のテストケース取得（`oj/problem.py` の `AOJProblem.download_cases`）を次のように変える。

- **1 つの `requests.Session` を使い回す**（keep-alive）。元の実装は 1 リクエストごとに
  TCP・TLS 1.2 の接続を張り直す。
- **一時的な失敗は 5 秒から倍々で待って最大 5 回再試行する**（接続失敗・タイムアウト・429/5xx）。
  read timeout は 10 秒から 30 秒に延ばす。

理由は、runner（米国の Azure）と AOJ（日本）の往復時間が長いこと。接続を毎回張り直すと
1 リクエストに約 5 往復かかり、CI では 1 リクエストあたり 0.55〜0.74 秒かかっていた（日本からは 0.08 秒）。
competitive-verifier は AOJ の test を全部 shard 00 に入れて順に取得するので、キャッシュが空だと
全 122 問・約 6,700 リクエスト・約 1.9 GiB を 1 つの IP から取ることになる。このとき連続取得の
約 20 分後から数分間、接続タイムアウトや接続拒否が続いたことがある。

- **バージョンを固定している**。setup action は既定でバージョンを指定せずに入れるので、
  `verify.yml` の `COMPETITIVE_VERIFIER_PACKAGE` で固定し、3 つのジョブすべてで同じものを入れる。
  上げるときは新しいバージョンの `oj/problem.py` に対して patch を作り直す。
- **patch が当たらなければステップごと失敗する**。黙って patch なしで走らせない。
- 再試行時の警告は**例外のクラス名だけ**を出す（例: `AOJ retry 1/5 in 5s (ReadTimeout)`）。
  メッセージ本文を出すと、次節の読み替えが再試行で回復した失敗にまで反応しうる。
- 手元で確かめるには、使い捨ての venv に固定バージョンを入れ、`patch -d <site-packages>/competitive_verifier -p1`
  で当てて `AOJProblem.download_cases("<問題 ID>")` を呼ぶ。

## AOJ の一時的な接続失敗を skipped に読み替える

`Reclassify transient AOJ failures as skipped` ステップ（`tools/verify_reclassify.py`）が、
verify ジョブのログを読み、一時的な接続失敗によるダウンロード失敗を `failure` から `skipped` に書き換える。
前節の再試行をすべて使い切っても失敗したときのための安全網。

- 対象は **AOJ（`judgedat.u-aizu.ac.jp`）だけ**、パターンは**実際に観測したものだけ**にする。
  観測していないパターンまで一般化すると、本物の失敗を黙って握り潰す危険がある。
  - read/connect timeout と TLS ハンドシェイクのタイムアウト。
  - 接続拒否（`[Errno 111] Connection refused`）。多数の AOJ の test をまとめて取得したとき
    （test の改名で全件を verify し直した run など）に、途中から接続を拒否されたことがある。
    AOJ の URL が恒久的に変わった場合もこの形で落ちうるので、同じ test が何度も skipped に
    なり続けるなら疑う。
- `Failed to download` の行は失敗を示す行の数行あとに続くので、その行の後ろ 30 行だけを走査する。
- ログ取得は `gh api` で行う。verify のログは ANSI 色付きで、新しい `gh` は `--allow-escape-sequences`
  なしだとエスケープを含むレスポンスの出力を拒否する。古い `gh` にはこのフラグが無いので、
  **付きで試して失敗したら無しで再試行**する。
- 取得できないと一時的な接続失敗を判別できず Check が落ちるので、失敗は握り潰さず
  `::warning::` で必ず可視化する。

書き換えた結果は各 shard の `result.json` にも反映する（Check は merged ではなく shard 側を読む）。
ログ判定と書き換えは `tools/tests/test_verify_reclassify.py` でテストしている。

## 参考情報として出すもの

合否のゲートは最後の `Check` ステップだけで、次の 2 つは**参考情報**。

- `Report merged result summary` — 落ちているファイルの一覧（`N file(s) still failing`）。
  「どのテストが落ちたか」はこの行で特定できる。
- `Report timing summary` — `tools/verify_timing_summary.py` の出力。基準は退避しておいた `main` の
  結果なので、PR では「main と比べてどう変わったか」になる（基準が無ければ差分なしで合計と上位のみ）。

### 実行時間サマリーの読み方

共有 runner の実行時間は同一内容でも 2 倍程度ぶれるので、**ゲートではなく桁違いの退行を見つけるための数字**。
退行として報告するのは相対にも絶対にも大きいものだけにしてある（ミリ秒のテストはノイズだけで +80% に達する）。

検証パイプラインの性質が出力の形を決めている。

- 前回の結果が有効なテストは省略され、計測値がそのまま引き継がれる。したがって基準との差分は
  **この実行で再実行されたテストの一覧**になる。
- `skipped` の検証は計測値を持たない（`elapsed` は帳簿上のオーバーヘッド、`slowest` は null）ので、
  すべての集計から除外する。
- `elapsed` はテストケースの実行時間の合計で、コンパイルとテストケースのダウンロードは含まない。
  `slowest` は最も遅い単一テストケース。

## oj-resolve を並列に走らせる

`setup` は `oj-resolve` を `tools/verify_resolve.py` 経由で呼ぶ。追跡しているファイルを runner の
コア数に振り分け、`competitive-verifier oj-resolve --include <ファイル…>` を並列に走らせて
`files` をマージする。

- oj-resolve はファイルを 1 つずつ g++ にかけて依存を解決するので、単独では 1 コアしか使わない。
  約 470 ファイルで約 32 秒かかり、`setup` の大半を占めていた。
- ファイルごとに独立して解決されるので、分けても結果は変わらない（出力・バンドルとも一致を確認済み）。
  同じファイルが 2 つの塊から出てきたらマージで失敗させる。
- 公開 CLI だけを使い、competitive-verifier の内部には触れない。`--include` は `git ls-files` の
  pathspec として解釈されるので、グロブ文字を含むファイル名があれば失敗させる。
- action 版の `oj-resolve` は出力パスを得るためだけに pwsh を起動し、約 6 秒かかっていた。

## oj-resolve の設定

`.verify-helper/config.toml`:

- `read_macros = false` — `test/` は全ファイルが special comments 済みで未使用。`lib/` のヘッダに対する
  無駄な `g++ -dM -E` 呼び出し（oj-resolve の主要コスト）を避ける。
- `CXXFLAGS` は
  [AtCoder の言語アップデート](https://img.atcoder.jp/file/language-update/2025-10/language-list.html)
  に合わせている。
