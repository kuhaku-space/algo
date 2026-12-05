"""生成したリファレンスの品質ゲート。

検査対象は生成物の書式ではなくヘッダ側の記述。守る 3 点は
docs/current/reference-pipeline.md を参照。
"""

from __future__ import annotations

import re
import subprocess
import tomllib
from dataclasses import dataclass
from pathlib import Path

from .model import Entity, Header
from .parse import ROOT

CONFIG_PATH = ROOT / "docs" / "reference.toml"
NEEDS_COMPLEXITY = frozenset({"function", "operator", "constructor"})

# 数式は $...$ で書く（MathJax は $ の外を組版しない）。
_MATH_SPAN = re.compile(r"\$[^$\n]*\$")
_CODE_SPAN = re.compile(r"`[^`\n]*`")
_URL = re.compile(r"https?://\S+")
_UNFORMATTED_MATH = re.compile(
    r"(?<![0-9A-Za-z_])[O\u0398\u03a9]\s*\("  # 生の O(...) / Θ(...) / Ω(...)
    r"|(?<![0-9A-Za-z_\\])(?:log|sqrt|sum_|prod_)(?![0-9A-Za-z_])"
    r"|\\[a-zA-Z]+"  # $ の外に置かれた LaTeX コマンド
    r"|[_^]\{"  # 添字・冪の {...}
    r"|\^[0-9A-Za-z(]"  # 2^24 のような冪
    r"|[\u03a3\u03a0\u221a\u03b1\u222b\u230a\u230b\u2261\u2264\u2265\u2260]"
)
# Jekyll はページ本文を Liquid テンプレートとして読むので、`{{` と `{%` は書けない。
_LIQUID = re.compile(r"\{\{|\{%")
_SOURCE = re.compile(r'^reference_source: "(.*)"$')


@dataclass(frozen=True)
class Config:
    excluded_directories: frozenset[str]
    minimum_headers: int
    minimum_entity_pages: int
    minimum_complexity: int
    maximum_undocumented: int


def load_config(path: Path = CONFIG_PATH) -> Config:
    with path.open("rb") as file:
        data = tomllib.load(file)
    coverage = data["coverage"]
    return Config(
        excluded_directories=frozenset(coverage["excluded_directories"]),
        minimum_headers=coverage["minimum_documented_headers"],
        minimum_entity_pages=coverage["minimum_entity_pages"],
        minimum_complexity=coverage["minimum_documented_complexities"],
        maximum_undocumented=coverage["maximum_undocumented_entities"],
    )


def is_public(header: Header, config: Config) -> bool:
    return header.category not in config.excluded_directories


def undocumented_entities(header: Header) -> list[Entity]:
    return [
        entity
        for entity in header.iter_entities()
        if not entity.doc.brief and not entity.doc.details
    ]


def documented_complexities(header: Header) -> int:
    return sum(
        1
        for entity in header.iter_entities()
        if entity.kind in NEEDS_COMPLEXITY and entity.complexities()
    )


def missing_complexities(header: Header) -> list[Entity]:
    return [
        entity
        for entity in header.iter_entities()
        if entity.kind in NEEDS_COMPLEXITY and not entity.complexities()
    ]


def run_example(source: str, workdir: Path) -> tuple[str | None, str]:
    """例をコンパイルして実行し、(エラー, 標準出力) を返す。"""
    binary = workdir / "example"
    build = subprocess.run(
        [
            "g++",
            "-std=c++23",
            "-I",
            str(ROOT / "lib"),
            "-Wall",
            "-Wextra",
            "-o",
            str(binary),
            "-x",
            "c++",
            "-",
        ],
        input=source,
        text=True,
        capture_output=True,
        check=False,
    )
    if build.returncode != 0:
        return build.stderr.strip(), ""
    try:
        run = subprocess.run(
            [str(binary)],
            input="",
            text=True,
            capture_output=True,
            check=False,
            timeout=20,
        )
    except subprocess.TimeoutExpired:
        return "例の実行がタイムアウトしました", ""
    if run.returncode != 0:
        return f"例の実行に失敗しました (exit {run.returncode})\n{run.stderr}", ""
    return None, run.stdout


def broken_links(destination: Path) -> list[str]:
    """生成ページ同士の相対リンクが実在するか調べる。"""
    import re

    link_re = re.compile(r"\]\(([^)]+\.md)(?:#[^)]*)?\)")
    errors: list[str] = []
    for path in sorted(destination.glob("**/*.md")):
        text = path.read_text(encoding="utf-8")
        for target in link_re.findall(text):
            if target.startswith(("http://", "https://", "/")):
                continue
            if not (path.parent / target).resolve().is_file():
                relative = path.relative_to(destination).as_posix()
                errors.append(f"{relative}: リンク切れ {target}")
    return errors


def liquid_syntax(destination: Path, docs_root: Path = ROOT / "docs") -> list[str]:
    """サイトに載るページの本文から、Jekyll の Liquid が解釈する `{{` / `{%` を拾う。

    生成ページ（`destination`）と、`docs_root` 以下の手書きページ（生成ページを除く）を見る。
    Liquid はコードブロックやコードスパンの中も解釈するので、例の入れ子の初期化子も
    サイトのビルドを止める。front matter は Liquid を通らないので見ない。
    """
    generated = sorted(destination.glob("**/*.md"))
    handwritten = sorted(
        path for path in docs_root.glob("**/*.md") if not path.is_relative_to(destination)
    )
    errors: list[str] = []
    for path in [*generated, *handwritten]:
        lines = path.read_text(encoding="utf-8").splitlines()
        body, source = 0, None
        if lines and lines[0] == "---" and "---" in lines[1:]:
            body = lines.index("---", 1) + 1
            for line in lines[1 : body - 1]:
                if match := _SOURCE.match(line):
                    source = match.group(1)
        for number, line in enumerate(lines[body:], body + 1):
            found = _LIQUID.search(line)
            if not found:
                continue
            if source is None:
                # 手書きページはそのファイル自体を直すので行番号を付ける
                base = docs_root.parent if path in handwritten else destination
                location = f"{path.relative_to(base).as_posix()}:{number}"
            else:
                location = source
            errors.append(
                f"{location}: {found.group(0)!r} は Jekyll の Liquid が解釈するので"
                f"サイトのビルドが失敗するか表示が崩れます（{line.strip()}）"
            )
    return errors


def unformatted_math(lib_root: Path = ROOT / "lib") -> list[str]:
    """`///` コメントのうち、$...$ で囲われていない数式を拾う。"""
    errors: list[str] = []
    for path in sorted(lib_root.rglob("*.hpp")):
        in_example = False
        for number, raw in enumerate(path.read_text(encoding="utf-8").splitlines(), 1):
            line = raw.strip()
            if not line.startswith("///"):
                continue
            body = line[3:]
            if "@code" in body:
                in_example = True
                continue
            if "@endcode" in body:
                in_example = False
                continue
            if in_example:
                continue
            text = _CODE_SPAN.sub(" ", _MATH_SPAN.sub(" ", _URL.sub(" ", body)))
            found = _UNFORMATTED_MATH.search(text)
            if found:
                relative = path.as_posix()
                if path.is_relative_to(ROOT):
                    relative = path.relative_to(ROOT).as_posix()
                errors.append(
                    f"{relative}:{number}: 数式が $...$ で囲われていません"
                    f"（{found.group(0)!r}）"
                )
    return errors
