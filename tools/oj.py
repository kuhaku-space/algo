#!/usr/bin/env python3
"""Bundle and compile solutions in workspace/ (the oj tasks of mise.toml).

Subcommands:

- ``build [--debug] [SRC]``: bundle SRC into main.cpp and compile it, using the
  precompiled bits/stdc++.h when it matches.
- ``pch``: create the precompiled bits/stdc++.h in workspace/.pch.  build does
  it by itself, so this is needed only to rebuild it by hand.
- ``random-check [SRC]``: build SRC, then build and run checker/test.cpp.
- ``submit [--yes] [SRC]``: submit main.cpp, built from SRC, to the problem of SRC.
  yukicoder takes it through its API.  Elsewhere main.cpp goes to the
  clipboard and the submit page opens in the browser, since AtCoder's
  requires a CAPTCHA and oj supports neither AOJ nor Library Checker.

Paths other than the library and the PCH are relative to the current
directory, which mise sets to workspace/.

Parsing bits/stdc++.h dominates build time, hence the PCH.  A release build
creates it when it is missing or was made by another g++ or with other base
flags; it takes the optimize pragmas of the template, and a source with other
pragmas compiles without it.  The optimize pragmas move to the command line to
make the PCH usable, so optimizations that are not per function (such as IPA)
may differ slightly from what the judge does.

Compiling is skipped when the command and the source are those that made the
current a.out, so ojs right after ojt does not compile again.  The warnings of
a skipped compile are not shown again.
"""

from __future__ import annotations

import argparse
import functools
import hashlib
import json
import os
import re
import resource
import shutil
import subprocess
import sys
import time
import urllib.error
import urllib.parse
import urllib.request
from collections.abc import Sequence
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
LIB = ROOT / "lib"
PCH = ROOT / "workspace" / ".pch"
PCH_HEADER = PCH / "bits" / "stdc++.h"
PCH_GCH = PCH / "bits" / "stdc++.h.gch"
PCH_KEY = PCH / "key.json"
# Beside the output: what made it, to skip compiling when nothing changed.
BUILD_KEY_SUFFIX = ".hash"

# Prefer the GCC the judges use; fall back to the default g++ where it is not installed.
CXX = "g++-15" if shutil.which("g++-15") else "g++"
# The PCH is used only when it was built with the same flags, so keep them here.
CXX_FLAGS = [
    # Macros defined by the judges this repository targets.
    "-DNOMINMAX",
    "-DONLINE_JUDGE",
    "-DOR_PROTO_DLL=",
    "-DPROTOBUF_USE_DLLS",
    "-DUSE_BOP",
    "-DUSE_CBC",
    "-DUSE_CLP",
    "-DUSE_GLOP",
    "-DUSE_LP_PARSER",
    "-DUSE_MATH_OPT",
    "-DUSE_PDLP",
    "-DUSE_SCIP",
    "-Wall",
    "-Wextra",
    "-fconstexpr-depth=1024",
    "-fconstexpr-loop-limit=524288",
    "-fconstexpr-ops-limit=2097152",
    "-march=native",
    "-pthread",
    "-std=gnu++23",
    "-fopenmp",
]
RELEASE_FLAGS = ["-O2", "-ftrivial-auto-var-init=zero"]
DEBUG_FLAGS = ["-O1", "-g", "-fsanitize=address,undefined", "-D_GLIBCXX_DEBUG"]
LINK_FLAGS = ["-Wl,--as-needed"]

# The problem URL: ojn writes it on this line; ojd leaves it in oj's history.
PROBLEM_LINE = re.compile(r"^// competitive-verifier: PROBLEM[ \t]+(\S+)", re.MULTILINE)
OJ_HISTORY = (
    Path(os.environ.get("XDG_CACHE_HOME") or Path.home() / ".cache")
    / "online-judge-tools"
    / "download-history.jsonl"
)
ATCODER_TASK = re.compile(r"^https://atcoder\.jp/contests/([^/]+)/tasks/([^/?#]+)")
YUKICODER_PROBLEM = re.compile(r"^https://yukicoder\.me/problems/(no/)?([0-9]+)")
YUKICODER = "https://yukicoder.me"
YUKICODER_LANG = "cpp23_gnu"  # GCC 15 with gnu++23, as build uses
# A submit-only token (ysb_...), a secret: keep it out of logs and messages.
YUKICODER_TOKEN = (
    Path(os.environ.get("XDG_CONFIG_HOME") or Path.home() / ".config")
    / "algo-ojs"
    / "yukicoder-token.json"
)

STDCXX_INCLUDE = re.compile(r"^#include <bits/stdc\+\+\.h>")
OPTIMIZE_PRAGMA = re.compile(r"^#pragma GCC optimize\((.*)\)")
# Doxygen comments in lib/ only feed the reference docs.  ``////`` is not one.
DOC_COMMENT_LINE = re.compile(r"^\s*///(?!/)")
TRAILING_DOC_COMMENT = re.compile(r"\s+///<.*$")


class TaskError(Exception):
    """A failure whose message is shown to the user."""


def run(cmd: Sequence[str | Path], **kwargs) -> subprocess.CompletedProcess:
    """Run cmd, raising TaskError with its exit status on failure."""
    result = subprocess.run([str(c) for c in cmd], check=False, **kwargs)
    if result.returncode != 0:
        if result.stderr:  # captured output (oj-bundle logs) is shown only on failure
            sys.stderr.write(result.stderr)
        raise TaskError(
            f"{Path(str(cmd[0])).name} が失敗しました（終了コード {result.returncode}）"
        )
    return result


# --- source transformations ------------------------------------------------


def clean_bundled(text: str) -> str:
    """Drop #line, #pragma once, Doxygen comments and blank lines from oj-bundle output.

    Lines that are only a ``///`` comment are dropped, and a trailing ``///<``
    comment is cut off.  String literals are not parsed, so a ``///`` inside one
    would be treated as a comment too.
    """
    lines = (
        TRAILING_DOC_COMMENT.sub("", line)
        for line in text.splitlines()
        if not DOC_COMMENT_LINE.match(line)
    )
    return "".join(
        f"{line}\n"
        for line in lines
        if line and not line.startswith("#line ") and not line.startswith("#pragma once")
    )


def _preamble(source: str) -> list[str]:
    """Lines before ``#include <bits/stdc++.h>`` (all lines if it is absent)."""
    lines = source.splitlines()
    for i, line in enumerate(lines):
        if STDCXX_INCLUDE.match(line):
            return lines[:i]
    return lines


def optimize_option_to_flag(option: str) -> str:
    """Map a ``#pragma GCC optimize`` option to the flag GCC treats it as."""
    if option.startswith("-"):
        return option
    if option.startswith("O"):
        return f"-{option}"
    return f"-f{option}"


def pragma_flags(source: str) -> list[str]:
    """Flags equivalent to the optimize pragmas before ``#include <bits/stdc++.h>``.

    GCC rejects the PCH when such pragmas precede the include, so build passes
    them as flags instead (e.g. ``"Ofast"`` -> ``-Ofast``, ``"unroll-loops"`` ->
    ``-funroll-loops``).
    """
    flags = []
    for line in _preamble(source):
        if match := OPTIMIZE_PRAGMA.match(line):
            for option in match.group(1).split(","):
                option = option.strip().strip('"').strip()
                if option:
                    flags.append(optimize_option_to_flag(option))
    return flags


def strip_preamble_pragmas(source: str) -> str:
    """Blank the optimize pragmas before ``#include <bits/stdc++.h>``.

    The lines are emptied rather than removed so line numbers stay the same.
    """
    lines = source.splitlines()
    preamble_len = len(_preamble(source))
    for i in range(preamble_len):
        if OPTIMIZE_PRAGMA.match(lines[i]):
            lines[i] = ""
    return "".join(f"{line}\n" for line in lines)


# --- external tools --------------------------------------------------------


def bundle(src: Path) -> str:
    if not src.is_file():
        raise TaskError(f"{src} が見つかりません")
    result = run(["oj-bundle", "-I", LIB, src], capture_output=True, text=True)
    return clean_bundled(result.stdout)


@functools.cache
def compiler_id() -> str:
    """The first line of ``CXX --version``, which names the package version too."""
    result = run([CXX, "--version"], capture_output=True, text=True)
    return result.stdout.partition("\n")[0]


def build_key(cmd: Sequence[str | Path], source: str) -> str:
    """A digest of what decides the output: the compiler, the command and the source."""
    data = json.dumps([compiler_id(), [str(c) for c in cmd], source])
    return hashlib.sha256(data.encode()).hexdigest()


def is_built(out: Path, key: str) -> bool:
    """Whether out exists, unchanged since it was built from key."""
    try:
        saved = json.loads(Path(f"{out}{BUILD_KEY_SUFFIX}").read_text())
        st = out.stat()
    except (OSError, json.JSONDecodeError):
        return False
    return saved == {"key": key, "mtime_ns": st.st_mtime_ns, "size": st.st_size}


def save_build_key(out: Path, key: str) -> None:
    st = out.stat()
    record = {"key": key, "mtime_ns": st.st_mtime_ns, "size": st.st_size}
    Path(f"{out}{BUILD_KEY_SUFFIX}").write_text(json.dumps(record) + "\n")


def compile_cxx(
    args: Sequence[str | Path],
    *,
    source: str,
    debug: bool = False,
    cwd: Path | None = None,
    stdin: str | None = None,
) -> None:
    """Compile and link to a.out with the shared flags; args come last to override them.

    source is the text compiled, read from a file in args or given as stdin.
    Compiling is skipped when a.out was built from the same command and source.
    """
    opt_flags = DEBUG_FLAGS if debug else RELEASE_FLAGS
    cmd = [CXX, *CXX_FLAGS, *opt_flags, *LINK_FLAGS, *args]
    out = (cwd or Path()) / "a.out"
    key = build_key(cmd, source)
    if is_built(out, key):
        print("変更が無いのでコンパイルを省略しました。", file=sys.stderr)
        return
    Path(f"{out}{BUILD_KEY_SUFFIX}").unlink(missing_ok=True)
    run(cmd, cwd=cwd, input=stdin, text=True)
    save_build_key(out, key)


def raise_stack_limit() -> None:
    """Raise the stack limit as far as allowed; child processes inherit it.

    Deeply recursive solutions would otherwise crash locally only.
    """
    _, hard = resource.getrlimit(resource.RLIMIT_STACK)
    resource.setrlimit(resource.RLIMIT_STACK, (hard, hard))


def pch_key(pragma: Sequence[str]) -> dict[str, object]:
    """What a PCH must have been made with to be used: GCC rejects it otherwise."""
    return {
        "compiler": compiler_id(),
        "flags": [*CXX_FLAGS, *RELEASE_FLAGS],
        "pragma": list(pragma),
    }


def saved_pch_key(path: Path = PCH_KEY) -> dict[str, object] | None:
    if not PCH_GCH.is_file():
        return None
    try:
        saved = json.loads(path.read_text())
    except (OSError, json.JSONDecodeError):
        return None
    return saved if isinstance(saved, dict) else None


def pch_matches(flags: Sequence[str], path: Path = PCH_KEY) -> bool:
    return saved_pch_key(path) == pch_key(flags)


def pch_is_current(path: Path = PCH_KEY) -> bool:
    """Whether the PCH was made by this g++ with the base flags, whatever its pragmas."""
    saved = saved_pch_key(path)
    pragma = saved and saved.get("pragma")
    return isinstance(pragma, list) and saved == pch_key(pragma)


def ensure_pch() -> None:
    """Create the PCH when it is missing or stale, warning instead of failing."""
    if pch_is_current():
        return
    print(
        "PCH を作成します（十数秒かかります。g++ かフラグが変わるまで再作成しません）。",
        file=sys.stderr,
    )
    try:
        pch()
    except TaskError as e:
        print(
            f"警告: PCH を作成できませんでした（{e}）。PCH なしでコンパイルします。",
            file=sys.stderr,
        )


# --- subcommands -----------------------------------------------------------


def build(src: Path, *, debug: bool = False) -> None:
    source = bundle(src)
    main = Path("main.cpp")
    main.write_text(source)
    flags = pragma_flags(source)
    if not debug:
        ensure_pch()
    if not debug and pch_matches(flags):
        # main.cpp is submitted as is; the compiler reads a copy without the
        # pragmas, with #line keeping diagnostics pointing at main.cpp.
        stdin = '#line 1 "main.cpp"\n' + strip_preamble_pragmas(source)
        args = ["-I", PCH, "-Winvalid-pch", *flags, "-x", "c++", "-"]
        compile_cxx(args, source=stdin, stdin=stdin)
    else:
        compile_cxx([main], source=source, debug=debug)


def find_stdcxx_header() -> Path:
    result = subprocess.run(
        [CXX, "-std=gnu++23", "-x", "c++", "-H", "-fsyntax-only", "-"],
        input="#include <bits/stdc++.h>\n",
        capture_output=True,
        text=True,
        check=False,
    )
    first = result.stderr.splitlines()[:1]
    header = Path(first[0].split()[1]) if first and len(first[0].split()) > 1 else None
    if header is None or not header.is_file():
        raise TaskError("bits/stdc++.h が見つかりません")
    return header


def pch() -> None:
    # Use the template's pragmas; build uses the PCH only when they match.
    flags = pragma_flags(bundle(Path("template/template.cpp")))
    header = find_stdcxx_header()
    PCH_KEY.unlink(missing_ok=True)
    # Keep the plain header beside the PCH so it is read when the PCH is rejected.
    PCH_HEADER.parent.mkdir(parents=True, exist_ok=True)
    shutil.copyfile(header, PCH_HEADER)
    run([CXX, *CXX_FLAGS, *RELEASE_FLAGS, *flags, "-x", "c++-header", PCH_HEADER, "-o", PCH_GCH])
    PCH_KEY.write_text(json.dumps(pch_key(flags)) + "\n")
    print(f"PCH を作成しました: {PCH}（optimize pragma 由来のフラグ: {' '.join(flags) or 'なし'}）")


def random_check(src: Path) -> None:
    source = bundle(src)
    Path("main.cpp").write_text(source)
    compile_cxx(["main.cpp"], source=source)
    checker = Path("checker")
    test_dir = checker / "test"
    test_dir.mkdir(parents=True, exist_ok=True)
    checker_source = bundle(checker / "test.cpp")
    (test_dir / "main.cpp").write_text(checker_source)
    compile_cxx(["main.cpp"], source=checker_source, cwd=test_dir)
    raise_stack_limit()
    run(["./a.out"], cwd=test_dir)


# --- submission ------------------------------------------------------------


def problem_url(source: str, cwd: Path, history: Path = OJ_HISTORY) -> str | None:
    """The URL on the PROBLEM line, else the last one oj d recorded for cwd.

    ojn fetches with ``oj d -d``, which oj does not record, so the PROBLEM
    line comes first.
    """
    if match := PROBLEM_LINE.search(source):
        return match.group(1)
    url = None
    if history.is_file():
        for line in history.read_text().splitlines():
            try:
                entry = json.loads(line)
            except json.JSONDecodeError:
                continue
            if Path(entry.get("directory", "")) == cwd:
                url = entry.get("url")
    return url


def submit_page(url: str) -> str:
    """The page to submit to the problem at url (the problem page if unknown)."""
    if match := ATCODER_TASK.match(url):
        contest, task = match.groups()
        return f"https://atcoder.jp/contests/{contest}/submit?taskScreenName={task}"
    if match := YUKICODER_PROBLEM.match(url):
        return f"{match.group(0)}/submit"
    return url


def yukicoder_submit_api(url: str) -> str | None:
    """The submit API path for a yukicoder problem URL, None for other sites."""
    if match := YUKICODER_PROBLEM.match(url):
        no, problem = match.groups()
        return f"/api/v1/problems/{no or ''}{problem}/submit"
    return None


def open_url(url: str) -> None:
    """Open url in the browser, Windows' default one on WSL, and print it."""
    # Not explorer.exe: it opens a File Explorer window for some URLs, such as
    # ones with a query string.
    rundll32 = Path("/mnt/c/Windows/System32/rundll32.exe")
    if browser := os.environ.get("BROWSER"):
        cmd = [browser]
    elif opener := shutil.which("wslview"):
        cmd = [opener]
    elif rundll32.is_file():
        cmd = [str(rundll32), "url.dll,FileProtocolHandler"]
    elif opener := shutil.which("xdg-open"):
        cmd = [opener]
    else:
        cmd = []
    if cmd:
        subprocess.run([*cmd, url], check=False)
    print(f"ブラウザで開きます: {url}")


def copy_to_clipboard(path: Path) -> None:
    # xclip stays in the background to own the clipboard; give it no pipe to
    # hold open, or a caller reading our output would wait for it.
    with path.open("rb") as f:
        run(
            ["xclip", "-selection", "clipboard"],
            stdin=f,
            stdout=subprocess.DEVNULL,
            stderr=subprocess.DEVNULL,
        )
    print(f"{path} をクリップボードにコピーしました。")


def confirm(question: str) -> bool:
    try:
        return input(f"{question} [y/N] ").strip().lower() == "y"
    except EOFError:
        return False


def yukicoder_post(path: str, data: dict[str, str], token: str | None = None) -> tuple[int, dict]:
    """POST form data to the yukicoder API, returning the status and JSON body."""
    request = urllib.request.Request(
        YUKICODER + path, data=urllib.parse.urlencode(data).encode(), method="POST"
    )
    if token:
        request.add_header("Authorization", f"Bearer {token}")
    try:
        with urllib.request.urlopen(request, timeout=30) as response:
            status, body = response.status, response.read()
    except urllib.error.HTTPError as e:
        status, body = e.code, e.read()
    except urllib.error.URLError as e:
        raise TaskError(f"yukicoder に接続できません: {e.reason}") from e
    try:
        return status, json.loads(body)
    except json.JSONDecodeError:
        return status, {"error": body.decode(errors="replace")[:200]}


def load_token(path: Path | None = None, now: float | None = None) -> str | None:
    """The saved token, or None when there is none or it has expired."""
    path = path or YUKICODER_TOKEN
    try:
        saved = json.loads(path.read_text())
    except (OSError, json.JSONDecodeError):
        return None
    expires_at = saved.get("expires_at")
    if expires_at is not None and (now or time.time()) >= expires_at - 60:
        return None
    return saved.get("access_token")


def save_token(
    token: str, expires_in: float | None, path: Path | None = None, now: float | None = None
) -> None:
    """Save the token readable only by the user (expires_in None: no expiry)."""
    path = path or YUKICODER_TOKEN
    expires_at = None if expires_in is None else (now or time.time()) + expires_in
    path.parent.mkdir(mode=0o700, parents=True, exist_ok=True)
    path.unlink(missing_ok=True)  # recreate so the mode below applies
    fd = os.open(path, os.O_WRONLY | os.O_CREAT | os.O_EXCL, 0o600)
    with os.fdopen(fd, "w") as f:
        json.dump({"access_token": token, "expires_at": expires_at}, f)


def yukicoder_login() -> str:
    """Get a submit-only token by device authorization and save it.

    See https://yukicoder.me/help/cli.  The user approves in the browser.
    """
    status, code = yukicoder_post("/api/v1/device/code", {"client_name": "ojs"})
    if status != 200:
        raise TaskError(f"yukicoder のログインを始められません: {code.get('error')}")
    print(
        f"yukicoder にログインします。ブラウザで {code['verification_uri']} を開き、"
        f"コード {code['user_code']} を確かめて許可してください。"
    )
    open_url(code["verification_uri_complete"])
    interval = code.get("interval", 5)
    deadline = time.time() + code.get("expires_in", 600)
    while time.time() < deadline:
        time.sleep(interval)
        status, res = yukicoder_post(
            "/api/v1/device/token",
            {
                "grant_type": "urn:ietf:params:oauth:grant-type:device_code",
                "device_code": code["device_code"],
            },
        )
        if status == 200:
            save_token(res["access_token"], res.get("expires_in"))
            print(f"ログインしました。トークンを {YUKICODER_TOKEN} に保存しました。")
            return res["access_token"]
        error = res.get("error")
        if error == "slow_down":
            interval += 5
        elif error != "authorization_pending":
            raise TaskError(f"yukicoder のログインに失敗しました: {error}")
    raise TaskError("yukicoder のログインが時間切れになりました。もう一度実行してください。")


def submit_yukicoder(api: str, source: str) -> None:
    data = {"lang": YUKICODER_LANG, "source": source}
    token = load_token() or yukicoder_login()
    status, res = yukicoder_post(api, data, token)
    if status == 401:  # expired or revoked
        YUKICODER_TOKEN.unlink(missing_ok=True)
        status, res = yukicoder_post(api, data, yukicoder_login())
    if status != 200 or "SubmissionId" not in res:
        message = res.get("error") or res.get("Message") or res
        raise TaskError(f"yukicoder への提出に失敗しました（{status}）: {message}")
    print("yukicoder に提出しました。")
    open_url(f"{YUKICODER}/submissions/{res['SubmissionId']}")


def submit(src: Path, *, yes: bool = False) -> None:
    if not src.is_file():
        raise TaskError(f"{src} が見つかりません")
    url = problem_url(src.read_text(), Path.cwd())
    if url is None:
        raise TaskError("問題 URL が分かりません。ojn か ojd で問題を取得してください。")
    main_cpp = Path("main.cpp")
    if api := yukicoder_submit_api(url):
        if not yes and not confirm(f"{src} を {url} に提出しますか?"):
            raise TaskError("中止しました。")
        submit_yukicoder(api, main_cpp.read_text())
    else:
        copy_to_clipboard(main_cpp)
        open_url(submit_page(url))


def main(argv: Sequence[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    sub = parser.add_subparsers(dest="command", required=True)
    p_build = sub.add_parser("build")
    p_build.add_argument("--debug", action="store_true")
    p_build.add_argument("src", nargs="?", default="a.cpp", type=Path)
    sub.add_parser("pch")
    p_rc = sub.add_parser("random-check")
    p_rc.add_argument("src", nargs="?", default="a.cpp", type=Path)
    p_submit = sub.add_parser("submit")
    p_submit.add_argument("--yes", action="store_true")
    p_submit.add_argument("src", nargs="?", default="a.cpp", type=Path)
    args = parser.parse_args(argv)
    try:
        if args.command == "build":
            build(args.src, debug=args.debug)
        elif args.command == "pch":
            pch()
        elif args.command == "submit":
            submit(args.src, yes=args.yes)
        else:
            random_check(args.src)
    except TaskError as e:
        print(e, file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
