# Agent Instructions

These instructions and `docs/` are for agents only; `README.md` is for humans. Respond in Japanese. None of this applies when solving problems in `workspace/`.

## What to read

| Task | Read |
| --- | --- |
| Write or change a header in `lib/` | `docs/coding-style.md` |
| Write `///` reference comments | `docs/reference-style.md` |
| Add or rename a test, investigate a CI failure | `docs/testing.md` |
| Find a problem to verify with | `docs/verify-problems.md` |
| Change a config file, workflow or `tools/` script | Comments and docstrings in that file |

## Checks

| After changing | Run |
| --- | --- |
| `lib/` or `test/` | `mise run syntax-check` (changed files and every test that includes them) |
| A test's name or location | `mise run test-names` |
| `///` comments or `tools/reference/` | `mise run docs-check` |
| Python in `tools/` | `mise run lint` and `mise run docs-check` (which runs the unit tests) |
| `uses:` in `.github/` | `gh actions-lock`, and commit `actions.lock` with it |
| `AGENTS.md` or `docs/` | `mise run docs-lint` |

To profile, run `mise run profile <src> [input]`. To compare timings on WSL, alternate old and new in one session and compare CPU time from `/usr/bin/time -f '%U+%S'`.

## Git

- Never commit to `main`. Start each branch from the latest main: `git fetch origin main && git switch -c <branch> origin/main`.
- Name branches `<type>/<kebab-case-summary>` in lowercase English, using the commit types below.
- Commit without being asked whenever a meaningful unit of work is done.
- Write commit messages as Conventional Commits without scope, with types `feat`, `fix`, `perf`, `refactor`, `docs`, `test`, `ci`, `chore`. Write the description and body in Japanese plain form (`〜する`), with no trailing period or PR number.
- Do not switch or stash a branch that has no PR unless asked.
- Push and open a PR only when the user asks. Then enable auto-merge: `gh pr create --fill && gh pr merge --auto --squash`. CI, approval, merge and branch deletion follow automatically.
- Do not add unrelated work to a branch that has a PR; start a new branch. Fixes for that PR's own CI failures go on the same branch.

## Writing docs

- Write for agents: imperative bullets, no preamble, and a reason only where a mistake is likely.
- Put explanations where the reader already is: comments in config files and workflows, docstrings in `tools/`, messages of checks. `docs/` holds only rules that fit nowhere in the code.
- State current rules only. History stays in git; open work goes to GitHub Issues.
- List every file in `docs/` in the table above. `mise run docs-lint` enforces this and a character budget; when over it, cut or move text into code rather than raising the limit.
