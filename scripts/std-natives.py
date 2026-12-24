#!/usr/bin/env python3
"""Lists the std functions that are declared without a body and have no native
implementation.

A bodiless top-level `fn name(...) T;` in std/**/*.st is a promise that C++ provides the
function. It is kept when NativeRegistry.cpp registers ("module", "name"), or when the
interpreter handles the call itself (std/NATIVE_IN_INTERPRETER lists those). Anything
else is printed, one `module.name` per line with its file and line, and the exit status
is 1.

Usage: scripts/std-natives.py [--all]     (--all also lists the ones that are fine)
"""
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
STD = os.path.join(ROOT, "std")
REGISTRY = os.path.join(ROOT, "src", "src", "runtime")

DECL = re.compile(r"^\s*(?:pub\s+)?(?:async\s+)?fn\s+([A-Za-z_][A-Za-z0-9_]*)\s*(?:<[^>(]*>)?\s*\(")
PACKAGE = re.compile(r"^\s*package\s+([A-Za-z_][A-Za-z0-9_.]*)\s*;")
REGISTER = re.compile(r'registerFunction\(\s*"([^"]+)"\s*,\s*"([^"]+)"')


def strip_comments(text):
    text = re.sub(r"/\*.*?\*/", lambda m: "\n" * m.group(0).count("\n"), text, flags=re.S)
    return re.sub(r"//[^\n]*", "", text)


def declarations(path):
    """(package, [(name, line)]) for the bodiless functions outside any class."""
    text = strip_comments(open(path, encoding="utf-8").read())
    package = None
    found = []
    depth = 0
    lines = text.split("\n")
    i = 0
    while i < len(lines):
        line = lines[i]
        if package is None:
            m = PACKAGE.match(line)
            if m:
                package = m.group(1).split(".")[-1]
        m = DECL.match(line) if depth == 0 else None
        if m:
            # Join lines until the declaration ends with `;` (no body) or `{` / `=>` (body)
            joined = line
            j = i
            while not re.search(r"[;{]|=>", joined) and j + 1 < len(lines):
                j += 1
                joined += " " + lines[j]
            head = re.sub(r'"(\\.|[^"\\])*"', '""', joined)
            first = re.search(r"[;{]|=>", head)
            if first and first.group(0) == ";":
                found.append((m.group(1), i + 1))
        code = re.sub(r'"(\\.|[^"\\])*"', '""', line)
        depth += code.count("{") - code.count("}")
        i += 1
    return package, found


def main():
    show_all = "--all" in sys.argv[1:]
    registered = set()
    for folder, _, files in sorted(os.walk(REGISTRY)):
        for name in sorted(files):
            if name.endswith(".cpp"):
                text = open(os.path.join(folder, name), encoding="utf-8").read()
                registered.update(REGISTER.findall(text))
                # Registered in a loop over names: for (... : {"md5", "sha1"}) registerFunction("crypto", name, ...
                for names, module in re.findall(
                        r'for \([^)]*:\s*\{([^}]*)\}\)\s*\{\s*(?://[^\n]*\n\s*)*registerFunction\(\s*"([^"]+)"', text):
                    for function in re.findall(r'"([^"]+)"', names):
                        registered.add((module, function))
    in_interpreter = set()
    listed = os.path.join(STD, "NATIVE_IN_INTERPRETER")
    if os.path.exists(listed):
        for line in open(listed, encoding="utf-8"):
            line = line.split("#")[0].strip()
            if line:
                module, _, function = line.partition(".")
                in_interpreter.add((module, function))

    missing = []
    total = 0
    for folder, _, files in sorted(os.walk(STD)):
        for name in sorted(files):
            if not name.endswith(".st"):
                continue
            path = os.path.join(folder, name)
            package, found = declarations(path)
            if package is None:
                continue
            for function, line in found:
                total += 1
                ok = (package, function) in registered or (package, function) in in_interpreter
                where = "%s:%d" % (os.path.relpath(path, ROOT), line)
                if not ok:
                    missing.append("%s.%s  %s" % (package, function, where))
                elif show_all:
                    print("ok       %s.%s  %s" % (package, function, where))
    for entry in missing:
        print(("MISSING  " if show_all else "") + entry)
    print("%d declared without a body, %d without an implementation" % (total, len(missing)), file=sys.stderr)
    return 1 if missing else 0


if __name__ == "__main__":
    sys.exit(main())
