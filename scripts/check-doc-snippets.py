#!/usr/bin/env python3
"""Check that the Stratos code in the documentation parses.

Every ```stratos block in docs/src, docs/user, README.md and CLAUDE.md is given to
`stratos check --syntax` (lexer and parser only: the blocks are fragments, not whole
programs). A block that is meant to be invalid is fenced as ```stratos-invalid, a listing
of signatures as ```stratos-api and syntax that is only proposed as ```stratos-proposed:
those are not Stratos programs and are skipped.

Blocks known not to parse are listed in scripts/doc-snippets-known-bad.txt by a hash of their
text. The check fails when a block that is not listed does not parse, and when a listed
block parses or is gone (so the list only ever shrinks).

    scripts/check-doc-snippets.py            check
    scripts/check-doc-snippets.py -v         ...and print the parser's messages
    scripts/check-doc-snippets.py --update   rewrite the list from the current state

Environment: STRATOS_BIN  binary to use (default: src/build/stratos)
"""
import hashlib
import os
import re
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
KNOWN_BAD = os.path.join(ROOT, "scripts", "doc-snippets-known-bad.txt")
SOURCES = ["docs/src", "docs/user", "README.md", "CLAUDE.md"]
FENCE = re.compile(r"^(\s*)(`{3,})\s*stratos\s*$")


def markdown_files():
    for source in SOURCES:
        path = os.path.join(ROOT, source)
        if os.path.isfile(path):
            yield path
        for directory, names, files in os.walk(path):
            names[:] = sorted(n for n in names if n not in ("node_modules", ".vuepress"))
            for name in sorted(files):
                if name.endswith(".md"):
                    yield os.path.join(directory, name)


def blocks_of(path):
    """(first line number, text) of every ```stratos block"""
    with open(path, encoding="utf-8", errors="replace") as handle:
        lines = handle.read().split("\n")
    i = 0
    while i < len(lines):
        opening = FENCE.match(lines[i])
        if not opening:
            i += 1
            continue
        indent, ticks = opening.group(1), opening.group(2)
        start = i + 1
        i = start
        while i < len(lines) and lines[i].strip() != ticks:
            i += 1
        body = [line[len(indent):] if line.startswith(indent) else line for line in lines[start:i]]
        yield start + 1, "\n".join(body) + "\n"
        i += 1


def main():
    update = "--update" in sys.argv
    verbose = "-v" in sys.argv or "--verbose" in sys.argv
    binary = os.environ.get("STRATOS_BIN", os.path.join(ROOT, "src", "build", "stratos"))
    if not os.access(binary, os.X_OK):
        sys.exit(f"stratos binary not found at {binary} (set STRATOS_BIN)")

    snippets = []  # (hash, file, line, text)
    for path in markdown_files():
        for line, text in blocks_of(path):
            digest = hashlib.sha1(text.encode("utf-8")).hexdigest()[:12]
            snippets.append((digest, os.path.relpath(path, ROOT), line, text))

    failing = {}  # index -> messages
    with tempfile.TemporaryDirectory() as work:
        for index, (_, _, _, text) in enumerate(snippets):
            with open(os.path.join(work, f"{index:05d}.st"), "w", encoding="utf-8") as handle:
                handle.write(text)
        if snippets:
            result = subprocess.run([binary, "check", work, "--syntax"], capture_output=True, text=True)
            passed = set()
            for line in result.stdout.splitlines():
                found = re.match(r"✓ .*?(\d{5})\.st\s*$", line)
                if found:
                    passed.add(int(found.group(1)))
            messages = {}
            for line in result.stderr.splitlines():
                found = re.search(r"(\d{5})\.st:(\d+:\d+: .*)$", line)
                if found:
                    messages.setdefault(int(found.group(1)), []).append(found.group(2))
            for index in range(len(snippets)):
                if index not in passed:
                    failing[index] = messages.get(index, [])

    bad_now = {snippets[index][0]: index for index in failing}
    if update:
        with open(KNOWN_BAD, "w", encoding="utf-8") as handle:
            handle.write("# Documentation blocks known not to parse: <hash of the block> <file>:<line>\n")
            handle.write("# Written by scripts/check-doc-snippets.py --update. Entries are only ever removed.\n")
            for digest, index in sorted(bad_now.items(), key=lambda item: (snippets[item[1]][1], snippets[item[1]][2])):
                handle.write(f"{digest} {snippets[index][1]}:{snippets[index][2]}\n")
        print(f"Snippets: {len(snippets)}   not parsing: {len(bad_now)}   (list rewritten)")
        return 0

    known = {}
    if os.path.exists(KNOWN_BAD):
        with open(KNOWN_BAD, encoding="utf-8") as handle:
            for line in handle:
                line = line.strip()
                if line and not line.startswith("#"):
                    digest, _, where = line.partition(" ")
                    known[digest] = where

    unexpected = [index for digest, index in bad_now.items() if digest not in known]
    stale = [(digest, where) for digest, where in known.items() if digest not in bad_now]
    for index in sorted(unexpected):
        _, path, line, _ = snippets[index]
        print(f"FAIL   {path}:{line}  does not parse")
        for message in failing[index][: None if verbose else 2]:
            print(f"         {message}")
    for digest, where in stale:
        print(f"FIXED  {where}  ({digest}) parses now or is gone: remove it from scripts/doc-snippets-known-bad.txt")
    print(f"Snippets: {len(snippets)}   parsing: {len(snippets) - len(bad_now)}   known not parsing: "
          f"{len(bad_now) - len(unexpected)}   unexpected failures: {len(unexpected)}   fixed but still listed: {len(stale)}")
    return 1 if unexpected or stale else 0


if __name__ == "__main__":
    sys.exit(main())
