#!/bin/bash
# Language conformance suite runner.
#
# Each case is tests/lang/<area>/<name>.st plus one of:
#   <name>.expected  exact stdout the program must print, with exit code 0
#   <name>.error     the program must exit non-zero; every non-empty line of the
#                    file must appear somewhere in its combined stdout+stderr
#
# A case can `use` a module of its own: tests/lang/<area>/src/<module>/init.st (files
# under src/ and deps/ are modules for the cases beside them, not cases).
#
# tests/lang/KNOWN_FAILING lists cases (as <area>/<name>) that describe intended
# behaviour not implemented yet. A listed case that fails is reported as "known".
# A listed case that passes is an error (remove it from the list), and so is an
# unlisted case that fails.
#
# Usage: scripts/test-lang.sh [-v] [--fmt] [--update-known] [filter]
#   -v              show the diff for every failing case, including known ones
#   --fmt           also check that `stratos fmt` output runs to the same result
#   --update-known  rewrite KNOWN_FAILING from this run's failures
#   filter          only run cases whose <area>/<name> contains this text
#   STRATOS_BIN     binary to test (default: src/build/stratos)

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BIN="${STRATOS_BIN:-$ROOT/src/build/stratos}"
SUITE="$ROOT/tests/lang"
KNOWN_FILE="$SUITE/KNOWN_FAILING"
TIMEOUT="${STRATOS_TEST_TIMEOUT:-10}"

VERBOSE=0; CHECK_FMT=0; UPDATE_KNOWN=0; FILTER=""
for arg in "$@"; do
    case "$arg" in
        -v) VERBOSE=1 ;;
        --fmt) CHECK_FMT=1 ;;
        --update-known) UPDATE_KNOWN=1 ;;
        -*) echo "Unknown option: $arg" >&2; exit 2 ;;
        *) FILTER="$arg" ;;
    esac
done

if [ ! -x "$BIN" ]; then
    echo "stratos binary not found at $BIN (set STRATOS_BIN)" >&2
    exit 2
fi

# The interpreter resolves `use` against ./std, so run from the repository root.
cd "$ROOT" || exit 2

WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT

is_known() { [ -f "$KNOWN_FILE" ] && grep -qxF "$1" "$KNOWN_FILE"; }

# Runs one case. Sets REASON on failure.
run_case() {
    local st="$1" base="${1%.st}" out rc
    REASON=""
    if [ -f "$base.expected" ]; then
        out="$(timeout "$TIMEOUT" "$BIN" run "$st" 2>"$WORK/stderr")"; rc=$?
        if [ $rc -eq 124 ]; then REASON="timed out after ${TIMEOUT}s"; return 1; fi
        if [ $rc -ne 0 ]; then
            REASON="exit code $rc: $( (echo "$out"; cat "$WORK/stderr") | grep -v '^$' | head -3 | tr '\n' ' ')"
            return 1
        fi
        if [ "$out" != "$(cat "$base.expected")" ]; then
            REASON="$(diff <(cat "$base.expected") <(echo "$out") | head -12)"
            return 1
        fi
        return 0
    elif [ -f "$base.error" ]; then
        out="$(timeout "$TIMEOUT" "$BIN" run "$st" 2>&1)"; rc=$?
        if [ $rc -eq 124 ]; then REASON="timed out after ${TIMEOUT}s"; return 1; fi
        if [ $rc -eq 0 ]; then
            REASON="expected a failure, but exit code was 0: $(echo "$out" | head -2 | tr '\n' ' ')"
            return 1
        fi
        while IFS= read -r needle; do
            [ -z "$needle" ] && continue
            if ! grep -qiF -- "$needle" <<<"$out"; then
                REASON="output does not mention '$needle': $(echo "$out" | head -2 | tr '\n' ' ')"
                return 1
            fi
        done < "$base.error"
        return 0
    fi
    REASON="no .expected or .error file"
    return 1
}

# Formats a passing case and checks the formatted program prints the same output.
fmt_case() {
    local st="$1" base="${1%.st}" area out tmp
    area="$(basename "$(dirname "$1")")"
    tmp="$WORK/fmt/$area/$(basename "$1")"
    REASON=""
    mkdir -p "$WORK/fmt/$area"
    # The modules of the cases in this area (src/, deps/) are found beside the copy too
    for modules in src deps; do
        if [ -d "$(dirname "$st")/$modules" ] && [ ! -e "$WORK/fmt/$area/$modules" ]; then
            ln -s "$(dirname "$st")/$modules" "$WORK/fmt/$area/$modules"
        fi
    done
    if ! timeout "$TIMEOUT" "$BIN" fmt "$st" >"$tmp" 2>"$WORK/stderr"; then
        REASON="fmt failed: $(head -2 "$WORK/stderr" | tr '\n' ' ')"; return 1
    fi
    out="$(timeout "$TIMEOUT" "$BIN" run "$tmp" 2>/dev/null)"
    if [ "$out" != "$(cat "$base.expected")" ]; then
        REASON="formatted program prints different output (fmt changed or dropped code)"
        return 1
    fi
    return 0
}

pass=0; known=0; fail=0; fixed=0; fmtfail=0; total=0
failures=(); fixed_list=(); now_failing=()

while IFS= read -r st; do
    name="${st#"$SUITE"/}"; name="${name%.st}"
    if [ -n "$FILTER" ] && [[ "$name" != *"$FILTER"* ]]; then continue; fi
    total=$((total + 1))
    if run_case "$st"; then
        if is_known "$name"; then
            fixed=$((fixed + 1)); fixed_list+=("$name")
            echo "FIXED  $name  (listed in KNOWN_FAILING but passes)"
        else
            pass=$((pass + 1))
            [ $VERBOSE -eq 1 ] && echo "ok     $name"
        fi
        if [ $CHECK_FMT -eq 1 ] && [ -f "${st%.st}.expected" ] && ! fmt_case "$st"; then
            fmtfail=$((fmtfail + 1))
            echo "FMT    $name  $REASON"
        fi
    else
        now_failing+=("$name")
        if is_known "$name"; then
            known=$((known + 1))
            if [ $VERBOSE -eq 1 ]; then echo "known  $name"; echo "$REASON" | sed 's/^/         /'; fi
        else
            fail=$((fail + 1)); failures+=("$name")
            echo "FAIL   $name"
            echo "$REASON" | sed 's/^/         /'
        fi
    fi
done < <(find "$SUITE" -name '*.st' -not -path '*/src/*' -not -path '*/deps/*' | sort)

if [ $UPDATE_KNOWN -eq 1 ]; then
    if [ -n "$FILTER" ]; then
        echo "--update-known cannot be combined with a filter" >&2; exit 2
    fi
    printf '%s\n' "${now_failing[@]}" | grep -v '^$' | sort > "$KNOWN_FILE"
    echo "Wrote ${#now_failing[@]} entries to ${KNOWN_FILE#"$ROOT"/}"
    exit 0
fi

echo
echo "Cases: $total   passed: $pass   known failing: $known   unexpected failures: $fail   fixed but still listed: $fixed"
[ $CHECK_FMT -eq 1 ] && echo "Formatter round-trip failures: $fmtfail"

if [ $fail -gt 0 ] || [ $fixed -gt 0 ] || [ $fmtfail -gt 0 ]; then
    [ $fixed -gt 0 ] && echo "Remove the FIXED cases from tests/lang/KNOWN_FAILING."
    exit 1
fi
exit 0
