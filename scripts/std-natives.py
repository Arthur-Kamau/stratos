#!/usr/bin/env python3
"""Lists the std functions and methods that are declared without a body and have no
native implementation.

A bodiless top-level `fn name(...) T;` in std/**/*.st is a promise that C++ provides the
function. It is kept when NativeRegistry.cpp registers ("module", "name"), or when the
interpreter handles the call itself (std/NATIVE_IN_INTERPRETER lists those as
`module.name`). The same holds for a bodiless method of a std class (not of an
interface): the interpreter has to provide it, and NATIVE_IN_INTERPRETER lists it as
`module.Class.method`. Anything else is printed, one per line with its file and line,
and the exit status is 1.

A std function with a body that calls a missing function of its own module without
the module name (`fn wrapper() { return missing(); }`) is printed as well.

The other direction is checked too: a native registered for a std module that the
module's source does not declare is printed (it works as `module.name()`, but
`use module.{name}` rejects it and `stratos doc` does not show it).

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


VALUE = re.compile(r"^(?:pub\s+)?(?:val|var|const)\s+([A-Za-z_][A-Za-z0-9_]*)", re.M)

# Natives kept under an old name for programs that still call it; the declared name is the
# one to use, and declaring both would put two functions of one name in scope.
OLD_NAMES = {
    ("io", "join"),      # io.pathJoin (`join` is strings.join)
}

CLASS = re.compile(r"^\s*(?:pub\s+)?(class|interface|struct)\s+([A-Za-z_][A-Za-z0-9_]*)")
CALL = re.compile(r"(?<![.A-Za-z0-9_])([A-Za-z_][A-Za-z0-9_]*)\s*(?:<[^>()]*>)?\s*\(")


def declarations(path):
    """(package, functions, methods, bodies) of one std file.

    functions: [(name, line)] bodiless functions outside any class
    methods:   [(class, name, line)] bodiless methods of classes (interfaces left out)
    bodies:    [(name, line, text)] functions outside any class that have a body
    """
    text = strip_comments(open(path, encoding="utf-8").read())
    package = None
    found = []
    methods = []
    bodies = []
    depth = 0
    owner = None        # (kind, name) of the class the lines are in
    body = None         # [name, line, [text]] of the top-level function being read
    lines = text.split("\n")
    i = 0
    while i < len(lines):
        line = lines[i]
        if package is None:
            m = PACKAGE.match(line)
            if m:
                package = m.group(1).split(".")[-1]
        if depth == 0:
            owner = None
            c = CLASS.match(line)
            if c:
                owner = (c.group(1), c.group(2))
        m = DECL.match(line) if depth == 0 or (depth == 1 and owner and body is None) else None
        if m:
            # Join lines until the declaration ends with `;` (no body) or `{` / `=>` (body)
            joined = line
            j = i
            while not re.search(r"[;{]|=>", joined) and j + 1 < len(lines):
                j += 1
                joined += " " + lines[j]
            head = re.sub(r'"(\\.|[^"\\])*"', '""', joined)
            first = re.search(r"[;{]|=>", head)
            bodiless = first and first.group(0) == ";"
            if depth == 0:
                if bodiless:
                    found.append((m.group(1), i + 1))
                else:
                    body = [m.group(1), i + 1, []]
            elif bodiless and owner[0] != "interface":
                methods.append((owner[1], m.group(1), i + 1))
        code = re.sub(r'"(\\.|[^"\\])*"', '""', line)
        if body is not None:
            body[2].append(code)
        depth += code.count("{") - code.count("}")
        if body is not None and depth == 0 and (re.search(r"[;}]\s*$", code) or not code.strip()):
            bodies.append((body[0], body[1], "\n".join(body[2])))
            body = None
        i += 1
    return package, found, methods, bodies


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
                module, _, function = line.partition(".")   # function, or Class.method
                in_interpreter.add((module, function))

    def implemented(package, name):
        return (package, name) in registered or (package, name) in in_interpreter

    missing = []
    total = 0
    per_package = {}     # package -> {"bodiless": {name}, "bodied": {name}, "bodies": [...]}
    for folder, _, files in sorted(os.walk(STD)):
        for name in sorted(files):
            if not name.endswith(".st"):
                continue
            path = os.path.join(folder, name)
            package, found, methods, bodies = declarations(path)
            if package is None:
                continue
            rel = os.path.relpath(path, ROOT)
            info = per_package.setdefault(package, {"bodiless": set(), "bodied": set(), "bodies": [], "values": set()})
            # A top-level `val PI = ...` declares the name a native of the same name stands behind
            info["values"].update(VALUE.findall(strip_comments(open(path, encoding="utf-8").read())))
            info["bodiless"].update(function for function, _ in found)
            info["bodied"].update(function for function, _, _ in bodies)
            info["bodies"].extend((function, "%s:%d" % (rel, line), text) for function, line, text in bodies)
            for function, line in found:
                total += 1
                where = "%s:%d" % (rel, line)
                if not implemented(package, function):
                    missing.append("%s.%s  %s" % (package, function, where))
                elif show_all:
                    print("ok       %s.%s  %s" % (package, function, where))
            for owner, method, line in methods:
                total += 1
                where = "%s:%d" % (rel, line)
                if not implemented(package, owner + "." + method):
                    missing.append("%s.%s.%s  %s" % (package, owner, method, where))
                elif show_all:
                    print("ok       %s.%s.%s  %s" % (package, owner, method, where))
    # A function with a body that calls a missing function of its module by its bare name
    for package, info in sorted(per_package.items()):
        gone = {name for name in info["bodiless"] - info["bodied"] if not implemented(package, name)}
        for function, where, text in info["bodies"]:
            inner = text[text.find(")"):]
            for called in sorted(set(CALL.findall(inner)) & gone):
                missing.append("%s.%s calls %s, which is missing  %s" % (package, function, called, where))
    # A native registered for a std module that the module does not declare: it can be called
    # as module.name(), but a selective import rejects it and the generated docs leave it out
    undeclared = []
    for module, function in sorted(registered):
        info = per_package.get(module)
        if (module, function) in OLD_NAMES:
            continue
        if info is not None and function not in info["bodiless"] and function not in info["bodied"] \
                and function not in info["values"]:
            undeclared.append("%s.%s is registered natively but not declared in std/%s" % (module, function, module))
    for entry in missing:
        print(("MISSING  " if show_all else "") + entry)
    for entry in undeclared:
        print(("UNDECLARED  " if show_all else "") + entry)
    print("%d declared without a body, %d without an implementation, %d natives without a declaration"
          % (total, len(missing), len(undeclared)), file=sys.stderr)
    return 1 if missing or undeclared else 0


if __name__ == "__main__":
    sys.exit(main())
