"""cpprefjp 風の日本語リファレンスをヘッダのDoxygenコメントから生成するツール群。

    lib/**/*.hpp ─parse→ モデル ─render→ docs/generated/**.md ─render_reference_site→ _jekyll/
                           └─check→ 品質ゲート

- `tools/reference_docs.py`: ドライバ。`build` で生成、`check` で生成して検査する
- `parse`: ヘッダの `///` を読みモデルを組み立てる
- `model`: 中間表現
- `render`: モデルから Markdown を書き出す
- `check`: 生成物ではなくヘッダ側の記述を検査する
- `tools/render_reference_site.py`: 生成済みページから Jekyll のソースを組み立てる

説明はヘッダのコメントだけを情報源にし、`docs/generated/` はコミットしない
（差分が実装の変更に埋もれるため）。
"""
