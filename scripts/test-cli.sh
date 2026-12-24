#!/bin/bash
# Command-line suite: what the `stratos` command itself does, beyond running a program
# (scripts/test-lang.sh covers the language, scripts/test-all.sh the examples).
#
# Usage: scripts/test-cli.sh
#   STRATOS_BIN      binary to test (default: src/build/stratos)
# Everything is written to a temporary directory.

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BIN="${STRATOS_BIN:-$ROOT/src/build/stratos}"
if [ ! -x "$BIN" ]; then
    echo "stratos binary not found at $BIN (build it, or set STRATOS_BIN)" >&2
    exit 2
fi
export STRATOS_STD="${STRATOS_STD:-$ROOT/std}"
WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT
cd "$WORK" || exit 2

pass=0; bad=0
# check <name> <expected exit code> <text the output must contain, or ""> <command...>
check() {
    local name="$1" want="$2" text="$3"; shift 3
    local out rc
    out="$("$@" 2>&1 < /dev/null)"; rc=$?
    if [ "$rc" -ne "$want" ]; then
        bad=$((bad + 1)); echo "FAIL   $name  (exit $rc, expected $want)"; echo "$out" | head -5 | sed 's/^/         /'
    elif [ -n "$text" ] && ! grep -qF -- "$text" <<<"$out"; then
        bad=$((bad + 1)); echo "FAIL   $name  (output lacks: $text)"; echo "$out" | head -5 | sed 's/^/         /'
    else
        pass=$((pass + 1))
    fi
}

cat > hello.st <<'ST'
package main;

/// Adds two numbers.
/// @param a the first
/// @param b the second
/// @returns their sum
fn add(a: int, b: int) int {
    return a + b;
}

fn main() {
    println(add(2, 3));
}
ST
printf 'package main;\nfn main() {\n    println(1 +);\n}\n' > broken.st
printf 'package main;\nfn main() {\n    println(missing);\n}\n' > undefined.st

# --features: one "name yes|no" per line
check "features lists gui" 0 "gui " "$BIN" --features
check "features lists net" 0 "net " "$BIN" --features

# Options before and after the path
check "run"                       0 "5" "$BIN" run hello.st
check "run, option after"         0 "5" "$BIN" run hello.st -v
check "run, option before"        0 "5" "$BIN" run -v hello.st
check "check"                     0 "is valid" "$BIN" check hello.st
check "check --syntax after"      0 "is valid" "$BIN" check undefined.st --syntax
check "check --syntax before"     0 "is valid" "$BIN" check --syntax undefined.st
check "check finds undefined"     1 "Undefined variable" "$BIN" check undefined.st
check "check -v before"           0 "Parser OK" "$BIN" check -v hello.st
check "check syntax error"        1 "" "$BIN" check --syntax broken.st
check "fmt --check before"        0 "" "$BIN" fmt --check hello.st
check "fmt --check after"         0 "" "$BIN" fmt hello.st --check

# A program's own arguments stay as they are
printf 'package main;\nuse os;\nfn main() {\n    println(os.args());\n}\n' > args.st
check "program arguments"         0 "-v" "$BIN" run args.st -- -v file

# `///` doc comments reach the generated documentation
mkdir -p docsrc && cp hello.st docsrc/
check "doc generate"              0 "" "$BIN" doc generate -s docsrc -f md -o docout
check "doc has the summary"       0 "Adds two numbers." cat docout/main.md
check "doc has @param"            0 "the first" cat docout/main.md
check "doc has @returns"          0 "their sum" cat docout/main.md
check "doc, options first"        0 "" "$BIN" doc -f json -o docjson -s docsrc generate

# A project: `run .` applies the checks `check .` does (another package's private function)
mkdir -p proj/src/util
printf 'project {\n  name = proj\n  version = "1.0.0"\n}\nbuild {\n  entry = src/main.st\n}\n' > proj/stratos.conf
printf 'package util;\n\nprivate fn secret() int { return 42; }\n\nfn open() int { return secret() + 1; }\n' > proj/src/util/init.st
printf 'package main;\nuse util;\n\nfn main() {\n    println(util.open());\n}\n' > proj/src/main.st
check "project runs"              0 "43" bash -c "cd proj && '$BIN' run ."
printf 'package main;\nuse util;\n\nfn main() {\n    println(util.secret());\n}\n' > proj/src/main.st
check "run refuses a private fn"  1 "is private to package 'util'" bash -c "cd proj && '$BIN' run ."
check "check refuses it too"      1 "is private to package 'util'" bash -c "cd proj && '$BIN' check ."

# Files of a project load in name order with the entry point last, whatever order the
# file system lists them in: the entry point's `main` is the one that runs
mkdir -p order/src
printf 'project {\n  name = order\n  version = "1.0.0"\n}\nbuild {\n  entry = src/main.st\n}\n' > order/stratos.conf
printf 'package main;\nfn main() {\n    println("entry");\n}\n' > order/src/main.st
printf 'package main;\nfn main() {\n    println("other a");\n}\n' > order/src/a_other.st
printf 'package main;\nfn main() {\n    println("other z");\n}\n' > order/src/z_other.st
check "entry point's main runs"   0 "entry" bash -c "cd order && '$BIN' run ."

# build and compile find the standard library the way run does: here, in a std/ two
# levels above the working directory, with no STRATOS_STD
mkdir -p tree/std tree/a/b
cp -r "$ROOT/std/math" tree/std/
printf 'package main;\nuse math;\nfn main() {\n    println(math.abs(-2.0));\n}\n' > tree/a/b/m.st
check "run finds std above"       0 "2" bash -c "cd tree/a/b && env -u STRATOS_STD '$BIN' run m.st"
check "compile finds std above"   0 "Built" bash -c "cd tree/a/b && env -u STRATOS_STD '$BIN' compile m.st"
check "the built program runs"    0 "2" bash -c "cd tree/a/b && env -u STRATOS_STD ./build/m"

echo
echo "CLI checks: passed $pass   failed $bad"
[ $bad -gt 0 ] && exit 1
exit 0
