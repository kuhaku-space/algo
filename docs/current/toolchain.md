---
title: 開発ツールの構成
---

# 開発ツールの構成

設定は `mise.toml`・`ruff.toml`・`ty.toml`・`.clang-format`・`.githooks/pre-commit` にある。
ここにはその**設定意図**を書く。コマンドそのものは [commands.md](../commands.md)。

## mise が単一の入口

必要なツールは `mise.toml` の `[tools]` にまとめ、`mise run setup` で一括導入する。
setup がやることは 5 つ。

1. `mise install`（`[tools]` の宣言をすべて導入）
2. CLI でしか入らないシステムパッケージ（`xclip`・`g++-15`）を apt で導入
3. プロファイラ `perf` の導入と設定（[下記](#プロファイラperf)）
4. `git config core.hooksPath .githooks`（pre-commit フックの有効化。リポジトリ毎のローカル設定）
5. `mise run install-shims`

## バージョンは固定する

`[tools]` のバージョンは固定し、`latest` は使わない。

- `latest` だと導入した時期によって環境が変わり、ツールの更新だけで結果が変わる。
  特に clang-format は版ごとに整形結果が変わり、pre-commit フックが無関係な差分を出す。
  ruff・ty も版ごとに診断が増減し、`mise run lint` が無関係な変更で落ちる。
- 固定する桁は、**挙動が変わりうる桁まで**にする。それより下は前方一致にして、バグ修正は
  `mise up` で範囲内の最新に上がるようにする（入っている版が範囲内なら `mise install` は何もしない）。

  | ツール | 指定 | 理由 |
  | --- | --- | --- |
  | ruff | `0.17` | 破壊的変更はマイナー版で入る。パッチ版はバグ修正と preview の変更が中心 |
  | ty | `1.2` | 新しい型エラーを出す変更はマイナー版で入る。パッチ版はバグ修正のみ |
  | clang-format | `23` | LLVM のパッチ版はバグ修正のみ |
  | jq・uv | `1.8`・`0.13` | パッチ版で出力や挙動は変わらない |
  | oj 系・daily | 完全一致 | 更新がほぼ無い／自前のツールなので、上げたいときに上げる |

- `mise.lock` はユーザ設定（グローバル gitignore）の都合でコミットしていないので、固定は
  `mise.toml` で行う。
- Dependabot は mise に対応していないので、範囲そのものを上げる更新は手動。`mise outdated --bump` で新しい版を確認し、
  `mise.toml` を書き換えて `mise install` する。clang-format を上げたら `lib`・`test` に当てて
  差分が出ないかを確かめ（出たら同じコミットで整形し直す）、ruff・ty を上げたら `mise run lint` を通す。
- `daily-problems-cli` は git+ でインストールしているが、GitHub Release のタグ名（`0.2.1` など）で固定できる。

## プロファイラ（perf）

ライブラリの高速化でホットスポットを探すために `perf` を入れる。使い方は [commands.md](../commands.md#プロファイル)。

- **パッケージは `linux-perf`**。`linux-tools-common` の `/usr/bin/perf` は
  `/usr/lib/linux-tools/$(uname -r)/perf` を探すラッパーで、WSL のカーネル（`*-microsoft-standard-WSL2`）向けの
  実体は配布されないので動かない。`linux-perf`（Ubuntu 26.04〜）は実体を `/usr/bin/perf` に置くので
  カーネル版に依存しない。ラッパーだけ入っている環境でも導入されるよう、`which` ではなく
  `perf --version` が通るかで判定する。
- **`kernel.perf_event_paranoid=1`** を `/etc/sysctl.d/60-perf.conf` に書いて永続化する。
  既定の 2 では自プロセスの平坦なプロファイルは取れるが、`-g`（コールグラフ）がイベントを開けずに失敗する。
  WSL でも systemd が動いていれば起動時に適用される。
- **WSL2 ではハードウェアカウンタ（`cycles`）が使えない**。既定イベントのままだと
  `Failure to open any events` で止まるので、ソフトウェアイベント `-e cpu-clock` を指定する。

## Python CLI は pipx（実体は uv）で入れる

`oj` / `oj-bundle` / `oj-verify` / `daily` は**import するライブラリではなく CLI アプリ**なので、
`pip` ではなく pipx バックエンドでアプリごとの隔離 venv に入れ、entry point を PATH に通す。
`pip` は共有環境を汚すうえ、PEP 668 の環境では弾かれる。

| 宣言 | 入るコマンド |
| --- | --- |
| `pipx:online-judge-tools` | `oj` |
| `pipx:online-judge-verify-helper` | `oj-bundle`、`oj-verify` |
| `pipx:git+…/daily-problems-cli` | `daily`（stdlib のみで依存なし、git+ 直インストール） |

- `uv` を `[tools]` に置いてあるのは pipx バックエンドの実体だから。uv は隔離 venv 用の Python も
  自前で用意するので、`python` を別途宣言する必要はない（`uv tool install` / `uvx` が速い）。
- **`setuptools<81` のピン**: `oj` は `distutils` / `pkg_resources`（どちらも setuptools 提供）を
  実行時に import するが、Python 3.12+ では stdlib から外れたので各 venv に同梱する必要がある。
  さらに `setuptools>=81` は `pkg_resources` を同梱しなくなったため、上限を切っている
  （`oj-verify` が `pkg_resources` を import する）。
- `uvx_args`（`--with`）と `pipx_args`（`--preinstall`）を両方書いてあるのは、mise が uv の有無で
  経路を変えるため。使われない側は無視される。

## shim

`mise run install-shims` が `~/.local/bin` に `ojd` / `ojn` / `ojc` / `ojg` / `ojb` / `ojt` / `ojs` /
`ojtc` / `ojrc` を生成する。中身は `mise -C <repo> run <task>` を exec するだけの薄いラッパーで、
リポジトリのパス（`config_root`）を埋め込むので**どのディレクトリからでも実行できる**し、
クローン先が変わっても正しく動く。`~/.local/bin` が PATH に無ければ警告を出す。

## workspace/ のタスク設計

`workspace/` で問題を解くための `oj` 系タスクは、ライブラリ開発とは別系統のもの。

- **正名は動詞**（`download` / `new` / `build` / `test` / `submit` / `test-clip` / `random-check` /
  `clean` / `gen-tests`。名詞の `pch` は例外）。旧エイリアス互換の短縮名（`ojd` 等）は `alias` で併設し、shim は短縮名で作る。
- mise タスクはタスク定義位置ではなく **`dir` で指定したディレクトリ**で実行される。
  `oj` 系は `workspace/` で動かす前提なので、各タスクの `dir` に mise の `config_root` 変数を使って
  `workspace/` を指定する（書き方は `mise.toml` を参照）。
- `build` / `pch` / `random-check` の中身は **`tools/oj.py`** に置き、タスクはそれを呼ぶだけにする。
  pragma の解釈や PCH を使うかの判定はシェルだと壊れやすいので、Python にして ruff・ty・unittest
  （`tools/tests/test_oj.py`）の対象にする。`download` / `new` / `clean` などコマンドを呼ぶだけの短い
  タスクはシェルのまま。
- `new` は `a.cpp` を常にテンプレートで上書きする（新しい問題を始める前提）。テストだけ取り直したい
  ときは `download` を使う。URL の埋め込みは sed のメタ文字で壊れないよう awk で行い、
  サンプル取得に成功してから `test/` を差し替える。
- `test` / `random-check` は解答を動かす前に**スタック上限**を上げる（`test` は `ulimit -s`、
  `random-check` は `resource.setrlimit`）。システム既定（多くの Linux で 8MB）だと
  再帰の深い解法がローカルでだけ SIGSEGV しうるため。どちらも子プロセスに継承されるので、
  `oj t` や checker が fork/exec するバイナリにも効く。
- `submit` は既定で提出前にローカルテストを走らせ、落ちたら止める（誤提出ガード）。`-f` で省略できる。
- `build -g` はデバッグビルド。最適化を落として ASan/UBSan と `_GLIBCXX_DEBUG` を足す。
- コンパイルフラグは `tools/oj.py` の `CXX_FLAGS` / `RELEASE_FLAGS` に一本化する。PCH は作成時と
  フラグが一致しないと使われないため。

### PCH（`mise run pch`）

ビルド時間の大半は `bits/stdc++.h` の解析なので、`pch` で `workspace/.pch/` に PCH を作り、
`build`（`-g` 以外）がそれを使う。g++ やフラグを変えたら作り直す（古いと `-Winvalid-pch` が警告する）。

- テンプレートは `#pragma GCC optimize(...)` を `#include <bits/stdc++.h>` より前に置いており、
  この並びだと GCC は PCH を使わない。そこで `build` は pragma を GCC と同じ規則でフラグ
  （`"Ofast"` → `-Ofast`、`"fast-math"` → `-ffast-math`）に直し、pragma を空行にしたソースを
  そのフラグ付きでコンパイルする。pragma は先頭にあって全関数に効くので結果はほぼ同じだが、
  IPA など関数単位でない最適化はコマンドライン側にしか効かないため、提出先と完全には一致しない。
- PCH は `oj-bundle` した `template/template.cpp` の pragma 由来のフラグで作り、`.pch/flags` に記録する。
  `main.cpp` の pragma 由来のフラグがこれと違うときは PCH を使わず従来どおりコンパイルする。
- 提出する `main.cpp` は書き換えない。標準入力から `#line 1 "main.cpp"` を付けて渡し、
  診断のファイル名と行番号を `main.cpp` に揃える。
- `.pch/bits/` には元のヘッダの複製も置き、PCH が無効なときはそれが読まれる。

## pre-commit フック

`.githooks/pre-commit` が、ステージ済みで追加・変更・コピー・リネームされた `.cpp`/`.hpp`
（`--diff-filter=ACMR`、削除は除外）を clang-format で整形し、**再 stage** する。
コミットには整形後の内容が入る。

clang-format は mise の `[tools]` 管理なので、PATH に shim が無い環境でも解決できるよう
`mise exec -- clang-format` 経由で呼ぶ。mise が無ければ素の `clang-format` にフォールバックし、
どちらも無ければエラーで止める。

## clang-format の設定

`.clang-format` は Google ベース。既定から外している主なものと理由は次のとおり。

| 設定 | 理由 |
| --- | --- |
| `ForEachMacros: [rep, repn, repr, repnr]` | `atcoder.hpp` のループマクロを範囲 for と同様に整形する（`rep (...) { ... }` の括弧前空白など） |
| `MainIncludeChar: AngleBracket` | 主ヘッダ判定を `<...>` 限定にし、basename が一致しただけの引用符ライブラリヘッダが先頭固定されないようにする。include 順は「標準 `<...>` 先頭」に統一 |
| `IncludeCategories`（`"template/template.hpp"` に `Priority: -1`） | `lib/template/{atcoder,library_checker}.hpp` は `<bits/stdc++.h>` を引く `template/template.hpp` を必ず先頭に置く必要がある。ソートを効かせたまま負の優先度で先頭固定する |
| `CommentPragmas: 'competitive-verifier:'` | competitive-verifier の特殊コメント行を折り返させない |

## ruff の設定

`ruff.toml` は `tools/` の Python（リファレンス生成・CI 集計・`oj` 系タスク）用。実行は `mise run lint`。

- `line-length = 100` — 日本語コメントは**全角幅で数えられる**ので、実測の最長行に合わせた値。
- `select` — 既定（F・E4/E7/E9）に、import 順（I）、行長・空白（E5/W）、非推奨構文の置き換え（UP）、
  バグ検出（B）、簡約（SIM/C4/PIE/FURB）、ruff 固有（RUF）を足している。
- `ignore = ["RUF001", "RUF002", "RUF003"]` — 全角の括弧・記号は日本語のコメントやメッセージとして
  意図的に使っている。

## ty の設定

`ty.toml` は `tools/` の Python の型検査用。実行は ruff と同じく `mise run lint`。

- マイナー版ごとに診断が増えうる。バージョン固定の方針は[上記](#バージョンは固定する)。
- `python-version = "3.12"` — ruff の `target-version` に合わせる。
- mypy ではなく ty にしたのは、ruff と同じく mise で単体バイナリを入れるだけで動き、`tools/` 全体を
  0.1 秒未満で検査できるため。mypy `--strict` より検査は緩い（`no-any-return` などは出ない）。

## GitHub Actions の lockfile

workflow が使う action は `.github/workflows/actions.lock` で commit に固定している（直接・推移的依存とも）。
`uses:` は SHA ではなくタグのまま書く。

- workflow を足したり `uses:` を変えたりしたら `gh actions-lock` を再実行し、`actions.lock` も一緒にコミットする
  （拡張は `gh extension install github/gh-actions-lock`）。
- 鮮度は `verify-lockfile.yml` が `gh actions-lock --verify` で検査する。
- **ローカルの action（`uses: ./.github/actions/...`）には `run:` のステップだけを書く。** 中で別の action を
  `uses:` すると lockfile がそれを固定できず、`--verify` がエラーにする。`gh actions-lock` が勧める
  `$/` 参照への移行（`--migrate-local-actions`）は、actionlint 1.7.12 が `$/` を解釈できないので使わない。
  action が必要なステップは workflow 側に書く。
- Dependabot の更新 PR は lockfile も同時に更新する。

## actionlint の設定

`.github/actionlint.yaml` は、actionlint がまだ認識しない GitHub-hosted ランナーのラベル（`ubuntu-26.04`）を
`self-hosted-runner.labels` で許可するためのもの。actionlint の既知ラベルに追加されたら削除する。
