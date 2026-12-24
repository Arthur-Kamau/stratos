# Testing Stratos

How the interpreter, the command line, the examples and the documentation are tested. Every suite below runs in CI on each push (`.github/workflows/ci.yml`), on a Linux build without GUI support.

All scripts are run from the repository root and test `src/build/stratos` unless `STRATOS_BIN` names another binary.

## The Suites

| Command | What it checks |
|---------|----------------|
| `scripts/test-lang.sh` | Language conformance: every case under `tests/lang/` |
| `scripts/test-lang.sh --fmt` | ...and that `stratos fmt` output runs to the same result |
| `scripts/test-cli.sh` | The `stratos` command itself (options, exit codes, `check`, `fmt`, `build`, `test`, ...) |
| `scripts/test-all.sh` | Every project under `examples/`, against the status in `examples/SUITE.txt` |
| `python3 scripts/std-natives.py` | Every function declared in `std/` has an implementation |
| `python3 scripts/check-doc-snippets.py` | Every Stratos code block in the documentation parses |
| `stratos --features` | What the build supports (`gui yes`/`gui no`, `net`) |

## Language Conformance (`tests/lang/`)

A case is `tests/lang/<area>/<name>.st` plus one of:

- `<name>.expected`: the exact output the program must print, with exit status 0
- `<name>.error`: the program must fail, and every non-empty line of the file must appear in its output

A case can `use` a module of its own from `tests/lang/<area>/src/<module>/init.st`.

```bash
scripts/test-lang.sh                  # all cases
scripts/test-lang.sh optional/        # only cases whose <area>/<name> contains the text
scripts/test-lang.sh -v               # show the diff for failing cases
scripts/test-lang.sh --update-known   # rewrite tests/lang/KNOWN_FAILING from this run
```

`tests/lang/KNOWN_FAILING` lists cases that describe intended behaviour not implemented yet. A listed case that passes fails the run (remove it from the list), and so does an unlisted case that fails.

To add a case, write the `.st` file and the `.expected` or `.error` file next to it. Use an `.error` case for a compile error or a runtime failure the language promises.

## Command-Line Suite

`scripts/test-cli.sh` runs the binary with different commands and options in a temporary directory and checks exit codes and output. Add a check there when you change what a command or option does.

## Examples Suite

`scripts/test-all.sh` runs each project under `examples/` from a temporary copy.

```bash
scripts/test-all.sh                   # rebuilds first
scripts/test-all.sh --no-rebuild      # use the existing binary
scripts/test-all.sh -v                # print each project's output
scripts/test-all.sh --test hello-world
scripts/test-all.sh --stop-on-fail
scripts/test-all.sh --timeout 30      # per-project limit in seconds (default 10)
```

`examples/SUITE.txt` has one line per project with its status:

| Status | Meaning |
|--------|---------|
| `pass` | Must exit 0 within the timeout |
| `fail` | Known failure (the note says why); the run fails if it starts passing, until the line is changed |
| `gui` | Opens a window: not run, but must pass `stratos check` |
| `needsgui` | Creates widgets without a display: run on a build with GUI support, skipped when `stratos --features` says `gui no` |
| `server` | Runs until stopped: skipped |
| `manual` | Needs setup the suite does not do: skipped |

A project directory that is not listed fails the run, so add a line when you add an example.

## Documentation Snippets

`scripts/check-doc-snippets.py` gives every code block fenced as `stratos` in `docs/src`, `docs/user`, `README.md` and `CLAUDE.md` to `stratos check --syntax`. Blocks with another fence are skipped; the documentation uses:

- `stratos-invalid` for code that is meant not to compile
- `stratos-api` for listings of function signatures
- `stratos-proposed` for syntax that is proposed but not implemented

`scripts/doc-snippets-known-bad.txt` lists blocks known not to parse. It is empty and should stay that way.

## Testing a Stratos Project

`stratos test [path]` is for programs written in Stratos, not for the interpreter: it runs every `*_test.st` file under the path. See the [testing guide](../src/guide/testing.md).

## Before You Push

```bash
cd src && bash build.sh && cd ..
scripts/test-lang.sh --fmt
scripts/test-cli.sh
scripts/test-all.sh --no-rebuild
python3 scripts/std-natives.py
python3 scripts/check-doc-snippets.py
```
