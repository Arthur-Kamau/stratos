#!/bin/bash
# Examples suite: runs every project under examples/ and checks it against the status
# recorded for it in examples/SUITE.txt.
#
# examples/SUITE.txt has one line per project: <path under examples/> <status> [# note]
#   pass    must exit 0 within the timeout
#   fail    known to fail (the note says why); reported as "known". If it starts
#           passing, the run fails until the line is changed to `pass`.
#   gui     opens a window; not run (needs a display), but it must pass `stratos check`
#   needsgui  runs without a display, but only on a build with GUI support (it creates
#           widgets): must exit 0 there, and is skipped when `stratos --features` says
#           "gui no"
#   server  runs until stopped; skipped
#   manual  needs setup the suite does not do (network, a compiled library); skipped
# An example whose stratos.conf names a package under external/ is skipped, with the reason
# printed, when that directory is empty (a checkout without the submodules).
# A project directory that is not listed fails the run, so new examples cannot be
# forgotten. Projects run from a temporary copy, so they cannot dirty the repository.
#
# Usage: scripts/test-all.sh [options]
#   --no-rebuild     do not run src/build.sh first (implied when STRATOS_BIN is set)
#   -v, --verbose    print each project's output
#   --test <name>    run one project
#   --stop-on-fail   stop at the first unexpected result
#   --timeout <s>    per-project limit in seconds (default 10)
#   -h, --help
#   STRATOS_BIN      binary to test (default: src/build/stratos)
#
# The language conformance suite is separate: scripts/test-lang.sh

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
EXAMPLES="$ROOT/examples"
MANIFEST="$EXAMPLES/SUITE.txt"

REBUILD=true; VERBOSE=false; STOP_ON_FAIL=false; ONLY=""; TIMEOUT=10
[ -n "$STRATOS_BIN" ] && REBUILD=false
BIN="${STRATOS_BIN:-$ROOT/src/build/stratos}"

while [[ $# -gt 0 ]]; do
    case $1 in
        --no-rebuild) REBUILD=false; shift ;;
        -v|--verbose) VERBOSE=true; shift ;;
        --stop-on-fail) STOP_ON_FAIL=true; shift ;;
        --test) ONLY="$2"; shift 2 ;;
        --timeout) TIMEOUT="$2"; shift 2 ;;
        -h|--help) sed -n '2,30p' "${BASH_SOURCE[0]}" | sed 's/^# \{0,1\}//'; exit 0 ;;
        *) echo "Unknown option: $1" >&2; exit 2 ;;
    esac
done

if [ "$REBUILD" = true ]; then
    echo "Building interpreter (src/build.sh)..."
    if ! (cd "$ROOT/src" && bash build.sh) > "${TMPDIR:-/tmp}/stratos-build.log" 2>&1; then
        echo "Build failed. Last lines of ${TMPDIR:-/tmp}/stratos-build.log:" >&2
        tail -15 "${TMPDIR:-/tmp}/stratos-build.log" >&2
        exit 1
    fi
fi
if [ ! -x "$BIN" ]; then
    echo "stratos binary not found at $BIN (build it, or set STRATOS_BIN)" >&2
    exit 2
fi
if [ ! -f "$MANIFEST" ]; then
    echo "Missing $MANIFEST" >&2
    exit 2
fi

# A project is a directory with a stratos.conf, or one with src/main.st.
list_projects() {
    (
        cd "$EXAMPLES" || exit 1
        find . -maxdepth 3 -name stratos.conf -not -path '*/deps/*' -not -path '*/build/*' \
            | sed 's|^\./||; s|/stratos.conf$||'
        find . -maxdepth 3 -path '*/src/main.st' -not -path '*/deps/*' \
            | sed 's|^\./||; s|/src/main.st$||'
    ) | sort -u
}

# Work on a copy: examples write files (databases, logs). `use` resolves the standard
# library relative to the project, so the copy gets a std/ beside examples/.
WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT
cp -r "$EXAMPLES" "$WORK/examples"
ln -s "$ROOT/std" "$WORK/std"
[ -d "$ROOT/external" ] && ln -s "$ROOT/external" "$WORK/external"

pass=0; known=0; skipped=0; bad=0
problems=()

# Does this build have GUI support? (A binary too old to answer is taken to have it.)
HAS_GUI=true
"$BIN" --features 2>/dev/null | grep -qx 'gui no' && HAS_GUI=false

# The packages under external/ that the project's stratos.conf depends on and that are
# not there: an empty directory is a submodule that was not checked out.
missing_external() {
    local conf="$EXAMPLES/$1/stratos.conf" url dir
    [ -f "$conf" ] || return 0
    grep -oE 'url[[:space:]]*=[[:space:]]*"[^"]*external/[^"]*"' "$conf" | sed -E 's/^[^"]*"//; s/"$//' |
    while IFS= read -r url; do
        dir="$(cd "$EXAMPLES/$1" 2>/dev/null && realpath -m "$url")"
        if [ ! -d "$dir" ] || [ -z "$(ls -A "$dir" 2>/dev/null)" ]; then
            echo "external/${url##*external/}"
        fi
    done
}

report_problem() {
    bad=$((bad + 1)); problems+=("$1")
    echo "$1"
    if [ "$STOP_ON_FAIL" = true ]; then echo; echo "Stopping (--stop-on-fail)."; exit 1; fi
}

# Unlisted projects, and listed projects that no longer exist
# A manifest line is "<name> <status> [# note]"; the name may contain spaces.
entry_name() { sed -E 's/#.*$//; s/[[:space:]]+[a-z]+[[:space:]]*$//' <<<"$1"; }
entry_status() { sed -E 's/#.*$//' <<<"$1" | awk '{print $NF}'; }
listed="$(grep -vE '^\s*(#|$)' "$MANIFEST" | while IFS= read -r l; do entry_name "$l"; done | sort -u)"
if [ -z "$ONLY" ]; then
    while IFS= read -r project; do
        grep -qxF "$project" <<<"$listed" || report_problem "UNLISTED  $project  (add it to examples/SUITE.txt)"
    done < <(list_projects)
fi

while IFS= read -r line; do
    [[ "$line" =~ ^[[:space:]]*(#|$) ]] && continue
    name="$(entry_name "$line")"
    status="$(entry_status "$line")"
    note="$(sed -n 's/^[^#]*#[[:space:]]*//p' <<<"$line")"
    if [ -n "$ONLY" ] && [ "$name" != "$ONLY" ]; then continue; fi

    if [ ! -d "$WORK/examples/$name" ]; then
        report_problem "MISSING   $name  (listed in examples/SUITE.txt but not on disk)"
        continue
    fi
    case "$status" in
        gui|server|manual)
            skipped=$((skipped + 1))
            [ "$VERBOSE" = true ] && echo "skip      $name  ($status${note:+: $note})"
            # A GUI example cannot run here, but it must still pass `stratos check`
            # (for a .stui file: the checks on the program it is turned into)
            if [ "$status" = gui ]; then
                log="$WORK/$(tr '/ ' '__' <<<"$name").check.log"
                if ! (cd "$WORK/examples/$name" && timeout "$TIMEOUT" "$BIN" check . > "$log" 2>&1 < /dev/null); then
                    report_problem "CHECK     $name  (skipped as gui, but does not pass 'stratos check')"
                    grep -m3 -iE 'error|failed' "$log" | cut -c1-200 | sed 's/^/            /'
                fi
            fi
            continue ;;
        needsgui)
            if [ "$HAS_GUI" = false ]; then
                skipped=$((skipped + 1))
                echo "SKIP      $name  (needs a build with GUI support; this one has none)"
                continue
            fi
            status=pass ;;
        pass|fail) ;;
        *) report_problem "BADSTATUS $name  (unknown status '$status')"; continue ;;
    esac

    absent="$(missing_external "$name" | paste -sd' ')"
    if [ -n "$absent" ]; then
        skipped=$((skipped + 1))
        echo "SKIP      $name  ($absent is empty: the submodule is not checked out)"
        continue
    fi

    log="$WORK/$(tr '/ ' '__' <<<"$name").log"
    (cd "$WORK/examples/$name" && SDL_VIDEODRIVER=dummy timeout "$TIMEOUT" "$BIN" run . > "$log" 2>&1 < /dev/null)
    rc=$?
    [ "$VERBOSE" = true ] && sed 's/^/    | /' "$log"

    if [ $rc -eq 0 ]; then
        if [ "$status" = pass ]; then
            pass=$((pass + 1))
            [ "$VERBOSE" = true ] && echo "ok        $name"
        else
            report_problem "FIXED     $name  (marked fail but passes: change it to pass in examples/SUITE.txt)"
        fi
    else
        why="exit $rc"; [ $rc -eq 124 ] && why="timed out after ${TIMEOUT}s"
        if [ "$status" = fail ]; then
            known=$((known + 1))
            [ "$VERBOSE" = true ] && echo "known     $name  ($why${note:+: $note})"
        else
            report_problem "FAIL      $name  ($why)"
            grep -m3 -iE 'error|failed|terminate' "$log" | cut -c1-200 | sed 's/^/            /'
        fi
    fi
done < "$MANIFEST"

echo
echo "Examples: passed $pass   known failing $known   skipped $skipped   problems $bad"
[ $bad -gt 0 ] && exit 1
exit 0
