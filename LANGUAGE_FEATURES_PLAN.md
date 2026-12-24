# Stratos: Plan to Implement the Missing Language Features

Written 2026-12-14. Scope: the interpreter path (`stratos run` / `check` / `fmt`). The LLVM IR
path (`stratos compile`) is treated separately in Phase 11.

## 0. Where the plan stands (last updated 2026-12-24)

Sections 1 to 17 are the plan as written on 2026-12-14 and are kept as the record of what was
intended and why. This section says what is true now; the dated entries in 4.7 have the detail.

State of the working tree: `scripts/test-lang.sh --fmt` passes 424 of 424 conformance cases
with no formatter round-trip failures and `tests/lang/KNOWN_FAILING` is empty;
`scripts/test-all.sh` passes 72 examples, 0 known failing, 30 skipped (GUI, servers, manual
setup; the 25 GUI ones must still pass `stratos check`). `scripts/std-natives.py` reports no
standard-library declaration without an implementation and no native without a declaration.
`scripts/test-cli.sh` covers the command line (option order, `--features`, `stratos doc`,
project checks, std lookup). `scripts/check-doc-snippets.py` finds every documentation block
parsing; its known-bad list is empty.

Build: `src/build.sh` and CMake build without the GUI when the SDL2 development files are
missing (`STRATOS_NO_GUI`), so 4.1's build option exists as an automatic fallback. In such a
build signals, effects, computed values, stores and contexts still work (they need no
display); only what draws fails, with an error naming the function. `stratos --features`
says which kind of build it is, and the examples suite skips what the build or the checkout
cannot run (no GUI, an empty `external/` package) with the reason printed.

### Done

| Phase | What works | Not exactly as planned |
|---|---|---|
| 0 Foundations | Parse, lexer, semantic and uncaught runtime errors all exit non-zero. Conformance suite and examples suite. `fmt` rebuilt on the token stream (comments kept, refuses to write what does not re-lex to the same tokens). GUI-less build. `throw`, `go`, if-expressions, `?:`, `?.` and stepped ranges are AST nodes (`ThrowExpr`, `GoStmt`, `IfExpr`, `ElvisExpr`, `SafeNavExpr`, `SteppedRangeExpr`); there are no `__intrinsic` calls left and user code cannot call them. `scripts/check-doc-snippets.py` and `.github/workflows/ci.yml`. | `throw` is an expression node, not `ThrowStmt`, because `a ?: throw e` needs it in expression position. The doc-snippet check is a Python script, and uses `stratos check --syntax`. |
| 1 Operators, literals | `++`, `--`, `%=`, exponents, `0b`/`0o`, `_` separators, `"""`, `\|>`, `float`. Integers are 64-bit, and `u64`/`usize` hold up to 18446744073709551615. | |
| 2 `when` | Statement form, arms ending in `;`, `,` or the end of the line, `in`/`is`, `..=`, constructor patterns with bindings, nesting and guards. A `when` used as a value must cover every enum variant, `Some`/`None` or `Ok`/`Err`, or have an `else`. Alternatives of one arm must bind the same names. | Patterns reuse expression nodes; there is no separate `Pattern` struct (see Left). Exhaustiveness is judged from the patterns written, not from the subject's static type, and is an error, not a warning. |
| 3 Optional, Result, errors | `Optional<T>`, `T?`, `Some`/`None`/`Ok`/`Err`, `?.`, `?:`, `expect e else { }` and `expect e else (name) { }`, several `catch` clauses by type, built-in `Error`, `finally` on every exit, runtime errors catchable. An uncaught error prints the Stratos call stack. The `else` block of `expect` must leave (compile error otherwise). | The failure is named with `else (e)`, as recommended; there is no `it`. |
| 4 Functions | Typed arrow-lambda parameters, function types, `Function<...>`, named arguments, varargs and spread, closures returning closures. | |
| 5 Classes, enums | `super(...)` and `super.m()`, implicit call of a parent constructor that needs no arguments, `private`, `override` (checked), interface conformance including parameter and return types, enum payloads, generic enums, printing of every value. Something that is not a member in a class body is a parse error (it used to be skipped silently, which also dropped `async` and `pub override` from methods). | See Left for the missing-`super` error. |
| 6 Modules | Dotted `use`, alias (also inside string interpolation), selective import (an unknown name is an error), dotted packages, every std module loads. `private fn` at top level is private to its package, for `run` as for `check`. Every native of a std module is declared in the module's source. | |
| 7 Collections, strings | Map indexing and methods, the documented array methods, string indexing, Unicode-aware lengths and indices. | |
| 8 Concurrency, `defer` | `defer` on every exit, `select` readiness (channels, tickers, timers), `go`, async/await, `async.race`/`timeout` that do not wait for the losers. Goroutines still running when `main` returns are allowed to finish. | |
| 9 Static semantics | `val` reassignment, initialiser/assignment/return type mismatch, missing return, callee is callable, argument count, names and types for the program's own functions, operand types, `await` outside `async`, typed array and map literals, Optional discipline (below), interface conformance, `when` coverage (a `when` used as a value over ints, strings or other types that cannot be listed in full needs an `else`). Argument count, names and types are also checked for constructors, for methods when the receiver's class is known (inherited ones included) and for module functions written in Stratos. `Some(...)`, `Ok(...)` and `Err(...)` returned from a function or given to a variable declared `T?`, `Optional<T>` or `Result<T, E>` must be the right wrapper and hold a payload of the declared primitive type. | Errors from the start rather than warning-first; every check only fires on types that are known for certain. |
| 10 Std and CLI | `///` lines and `/** */` are doc comments wherever a comment may stand; `stratos doc` reads them with `@param` and `@returns`. Options work before or after the path. `AtomicInt(0)`, `Semaphore(2)` and the other native std types are constructed like `WaitGroup()`. No declared-but-missing function (checked at compile time from `std/NATIVE_IN_INTERPRETER`, and by `scripts/std-natives.py`). The `bad_any_cast` aborts the plan names (`math.abs(-3)`, `math.max(1, 2)`, `m.has`) are gone. `stratos run file.st`, `os.args()` after `--`. `stratos test [path]` runs every `*_test.st` file. `stratos build`/`compile` make an executable by bundling the interpreter with the program and std. | `stratos test` runs `*_test.st` files (a file fails on a non-zero exit or a `[FAIL]` line from `std/testing`); it no longer looks for `cases/`. |

Optional discipline, as implemented: reading a member of `T` with `.` on a value of type
`T?` is a compile error unless the value was checked first. The checker follows
`if x != None`, `if x.isSome()`, `if x == None { return; }`, `&&`, `||`, `!`, `while x != None`
and if-expressions, for variables and field paths (`this.next`), and forgets what it knew when
the path is assigned. A loop body is analysed twice: what it assigns anywhere is not known to
hold a value at its start, even if it was before the loop. At run time a variable or path that
the checker has narrowed stands for the value inside it, for every type (`x + 1` on an `int?`,
`s.length()` on a `string?`); `x.unwrap()`, `x.isSome()` and the like still see the Optional.
`None` assigned, initialised or returned where the declared type is a primitive, class, struct
or enum is a compile error. `?.` on a value that can never be None is a warning (the only
warning the checker has).

### Cut (decisions in section 2 as the code follows them)

Cut: `match` (D1), `??` (D5), channel arrows outside `select` (D6), manual memory
`new`/`delete`/`own`/`ref` (D7), single-quoted strings (D8), `=` expression bodies (D12), pipe
lambdas (D14), `export X from`, explicit enum values, `static` members.

Kept although the recommendation was to cut, because they were implemented before the
decision and are documented and tested now: the ternary `c ? a : b` (D2, same node as
if-expressions) and `nil`/`null` as spellings of `None` (D3).

Followed as recommended: `Optional<T>` with `T?` (D4; `Option<T>` is accepted as a synonym),
private by default with `pub` (D9, per class), `..` exclusive and `..=` inclusive (D10),
`float` as an alias of `double` (D11), `++`/`--` as statements only (D13).

### Left, and why

1. **A separate `Pattern` AST node (2.3).** Patterns are still expression nodes read as
   patterns (`CallExpr` for `Some(v)`, a `UnaryExpr` with a word operator for `in`/`is`).
   Everything 2.3 asks of behaviour is implemented and tested; replacing the representation
   changes nothing a user can see and touches the parser, checker and interpreter at once.
2. **Generic inference (3.2).** `Some`/`Ok`/`Err` are checked against a declared return or
   variable type, for the wrapper and for payloads of a primitive type that is certain.
   Elsewhere `Some(v)` is still `any` to the checker: there is no inference for generics,
   and adding it is the larger half of Phase 9 and should be designed, not grown check by
   check.
3. **Missing `super(...)` as an error when the parent constructor needs arguments (5.1).**
   Not enforced: `CLAUDE.md` and several examples assign the parent's fields by hand in such
   classes (`class Dog : Animal`), and section 5.1 says that stays legal. The parent
   constructor then simply does not run. Needs the owner's call.
4. **Limits of the argument checks (9.4).** A method call is checked when the receiver is a
   variable whose class is known; a call on `this`, on a call result or on a field is not.
   Std functions and methods that are implemented natively are not checked against their
   declarations, because some natives take more than the declaration says (`io.printf`); the
   natives registered with a signature have their own check.
5. **Limits of the Optional checks (9.6).** Members named `value` or `hasValue` are always
   those of the Optional itself. Narrowing follows variables and field paths, not elements
   (`xs[0] != None`) or call results.
6. **Editor grammars (definition of done 8 and 9).** `docs/design/grammar.ebnf` and the
   IntelliJ ANTLR grammar were rewritten from the parser on 2026-12-24. The ANTLR grammar
   has not been run through ANTLR (the plugin cannot be built here), and
   `StratosSyntaxHighlighter.java` does not list the new keyword tokens yet. The Monaco
   definition lives in `stratos-tutorial/`.
7. **CI.** `ci.yml` failed on its first run (examples needing submodules or a GUI, and a
   project whose files loaded in file-system order); the causes are fixed and the steps pass
   in a clean clone built without the GUI, but the workflow has not run on GitHub since.
   `release.yml` builds with `src/build.sh` and packages `bin/stratos` with
   `lib/stratos/std`; it has never run.
8. **Phase 11, the IR backend.** Unchanged and still a separate project. `stratos build` and
   `stratos compile` no longer depend on it (they bundle the interpreter); it is reached only
   through the WebAssembly/web targets, where unsupported constructs are emitted as
   `; unsupported: ...` comments in the IR rather than reported as errors.
9. **One name space for functions.** A function of the program now wins over a std function
   of the same name, and a std module calls its own functions whatever the program declares;
   but all loaded modules still share one table of names in the checker, so two modules that
   declare the same function name are told apart only by the module prefix.
10. **Speed.** Returns that pass only through blocks and `if`/`else` no longer unwind the C++
    stack, number literals are read once, and arrays and maps held by a variable are indexed,
    measured, appended to and assigned into in place. Still slow: every value carries its
    type as a string, every block makes a scope with a hash map, a `return` inside a loop or
    `when` is still a C++ exception, and arrays of objects are copied by `push`.
11. **`http.Client` is `http://` only** (no TLS), `net` is IPv4 only, zip archives have no
    zip64 or encryption. Enum values lose their names when stored in a map.

Working rule that has held up: add or update the conformance case first, make it pass, run
both suites, update the grammar file.

## 1. Where this plan comes from

The documentation describes a larger language than the one the interpreter accepts. Of 580
Stratos code blocks in `docs/`, 216 do not parse with the parser at HEAD. Until now this was
hidden, because `Parser::declaration()` caught every `ParseError` and dropped the statement
without printing anything.

Status in this plan was established three ways. Each item says which:

- **[ran]** a probe program was run on the binary built 2026-03-16 (`src/build/stratos`). That
  binary predates the uncommitted work described next, so it shows the state *before* it.
- **[in flight]** the uncommitted working tree already contains code for the feature (parser,
  AST, interpreter changes made on 2026-12-14). None of it has been confirmed on a fresh binary
  yet: `src/build/stratos` has not been relinked, and `SDL2/SDL_ttf.h` is missing on this
  machine, which blocked a clean build of HEAD in a scratch copy.
- **[src]** read from source only.

The 95 probe programs are in `/tmp/claude-1000/s/748891287721/scratchpad/plan/p/`. They are the
seed for the conformance suite in Phase 0 and should be moved into the repo there.

## 2. Decisions to make before building (cut list)

Every feature below costs a lexer rule, a parser branch, an AST shape, a semantic check, an
interpreter path, a formatter rule, an editor grammar entry and a doc page, forever. Several
documented features duplicate another one or appear in a single file. The recommendation for
each is given; the plan's phases assume the recommendations are accepted. The owner of these
calls is the language owner (Kamau); none are settled by this document.

| # | Question | Evidence | Recommendation |
|---|---|---|---|
| D1 | `match` as well as `when`? | `control-flow.md` documents both; only `when` exists. | **Cut `match`.** One construct. Rewrite the 6 doc uses as `when`. |
| D2 | Ternary `c ? a : b` as well as `if (c) a else b`? | One doc use (`null-safety.md:108`). Ternary parsing is [in flight]. | **Cut ternary.** It collides with `?.`, `?:` and `T?`, and the if-expression covers it. Remove the in-flight branch in `Parser::assignment()`. |
| D3 | Null spelling: `nil`, `null`, or `None`? | Docs: `None` 85 lines, `null` 43, `nil` 1. Lexer keyword: `None` only. `nil` and `null` are undefined variables at runtime [ran]. | **`None` only**, as the empty `Optional<T>`. Remove `nil`/`null` from docs; give a targeted error ("use None") when they are used as identifiers. |
| D4 | `Option<T>` or `Optional<T>`? | Lexer keyword and 39 doc uses say `Optional`. `CLAUDE.md` says `Option`. | **`Optional<T>`**, with `T?` as sugar. |
| D5 | Null-coalescing: `??` or `?:`? | `null-safety.md` uses `??`; `advanced-features.md` uses `?:`; the lexer has an `ELVIS` token for `?:`. | **`?:`** (token exists, Kotlin lineage like the rest of the syntax). Rewrite `??` in docs. |
| D6 | Channel arrows `ch <- v` and `<-ch`? | `concurrency.md:155-158` only. `ch.send(v)` / `ch.receive()` work [ran]. `<-` is lexed greedily, so `x<-1` is already not `x < -1`. | **Cut the arrows** outside `select`. Keep method calls. |
| D7 | Manual memory: `new`, `delete`, `ptr->x`, `own<T>`, `ref<T>`? | All of `guide/memory-management.md`. Nothing exists. The runtime is garbage collected. | **Cut from the language.** Move the page to `docs/design/` as a proposal (a plan already exists there). |
| D8 | Single-quoted strings `'hello'`? | `basics.md:78`. `'a'` is the `char` literal. | **Cut.** Quotes distinguish `char` from `string`. |
| D9 | Class members: public or private by default? | Implementation and `visibility` probe: private by default, `pub` opts in [ran]. `advanced-features.md:599` says public by default; `oop.md:275` reads a field directly. Docs also use a `private` keyword 18 times. | **Keep private-by-default with `pub`.** Accept `private` as an explicit no-op modifier so documented code parses. Fix the two doc statements. |
| D10 | Range `a..b`: inclusive or exclusive? | `for i in 0..3` prints `012` (exclusive) [ran]. Docs expect `80..89 ->` to include 89, and the in-flight `in a..b` arm is commented "inclusive of both ends" [src]. `..=` appears 5 times in docs. | **`..` exclusive everywhere, `..=` inclusive.** One meaning per operator. Change the `when` arm to match and rewrite doc ranges that rely on inclusion. |
| D11 | `float`: a distinct 32-bit type or an alias of `double`? | 47 doc uses. `42 as float` fails [ran]; there is no `float` keyword in the lexer. | **Alias of `double`** in the interpreter (one runtime representation). Distinct width matters only in the IR backend. |
| D12 | `=` expression bodies (`fn sq(x: int) int = x * x;`) as well as `=>`? | `functions.md` uses `=` about 18 times; `CLAUDE.md` uses `=>`. Lambdas use `=>`. | **`=>` only.** Rewrite the `=` uses. |
| D13 | `++` / `--` | `basics.md`, `control-flow.md`. Silently dropped today [ran]. | **Keep, statement-only** (as in Go): `i++;` is valid, `x = i++` is an error. Avoids pre/post semantics. |
| D14 | Lambda with pipes `\|x\| x * 2` | 3 doc lines. `concurrent.go(\|\| ...)` was already rewritten to `() =>`. | **Cut.** Rewrite the 3 lines. |

If a recommendation is rejected, the corresponding item moves from "delete from docs" to the
phase noted in its row and needs its own design note.

## 3. Definition of done for any feature

A feature is not done when it parses. Each one must have, in the same change:

1. **Lexer** (`src/src/lexer/Lexer.cpp`, `Token.h`): tokens, if any.
2. **Parser + AST** (`Parser.cpp`, `AST.h`): a real node. No lowering to `__intrinsic` calls
   (see 4.3).
3. **Semantic analyzer** (`SemanticAnalyzer.cpp`): scopes for any names the construct binds;
   the diagnostics listed for the feature.
4. **Interpreter** (`Interpreter.cpp`).
5. **Formatter** (`Formatter.cpp`): `stratos fmt` output must re-parse to the same AST.
6. **Other visitors**: `IRGenerator`, `Optimizer`, `DocExtractor` must at least compile and, in
   the IR generator, emit a clear "not supported by `compile`" diagnostic instead of wrong code.
7. **Conformance tests** in `tests/lang/` (Phase 0): at least one passing program and one
   expected-error program.
8. **Grammar**: `docs/design/grammar.ebnf` updated in the same commit.
9. **Editor grammars**: `tooling/vscode/syntaxes/stratos.tmLanguage.json`, the IntelliJ lexer
   under `tooling/intellij/src`, and the Monaco definition in `stratos-tutorial/src/lib`.
10. **Docs**: the guide page uses the implemented form, and the doc-snippet check (Phase 0)
    passes for that page.

## 4. Phase 0: foundations (do first, nothing else is trustworthy without it)

### 4.1 Get a reproducible build
- `src/build.sh` fails without `libsdl2-ttf-dev` and `libsdl2-image-dev`. Either install them
  (they are now listed in the prerequisites) or add a CMake option `STRATOS_GUI=OFF` that
  excludes `src/src/runtime/gui/**` and the `std/gui` natives, so the language can be built and
  tested on a headless machine and in CI. Recommended: the option, defaulting to ON.
- Fix `scripts/test-all.sh` and `rebuild-stratos.sh`: they look for `src/interpreter`,
  `src/interpreter/cpp` and `interpreter/C++`, none of which exist [src].
- `.github/workflows/` has only `release.yml`. Add `ci.yml`: build with `STRATOS_GUI=OFF`, run
  the conformance suite, run the doc-snippet check.

### 4.2 Parse errors must be errors
- [in flight] `Parser::declaration()` now calls `reportError()` and sets `errorFlag`;
  `hadError()` exists. Finish the job in `main.cpp`: `run`, `check`, `build`, `compile`, `fmt`
  and the module loader must all stop with a non-zero exit code when `hadError()` is true.
  `fmt -w` must never write a file that failed to parse (it would delete the dropped code).
- Acceptance: `fn foo( { ]] val = ;` gives a diagnostic with file, line, column and exit code 1
  from both `check` and `run`. Before: "is valid", exit 0 [ran].
- Expected fallout: examples that "passed" by printing nothing will now fail (for example
  `examples/when-statement-test`, `examples/stdlib-examples/05-07`). Record each one; they are
  the worklist for later phases, not regressions.
- Also make semantic errors and uncaught runtime errors return non-zero. The probes showed
  "Compilation failed" and "Runtime error" outputs; confirm the exit codes while doing this.

### 4.3 Replace intrinsic lowering with AST nodes
The in-flight parser lowers `throw x` to a call to `__throw`, `go f()` to `__go`, and
if-expressions and ternaries to `__if_expr(c, a, b)` [src]. Problems: `stratos fmt` will print
the intrinsic name back into the user's file; `__if_expr` as a call must not evaluate both
branches; the semantic analyzer cannot check them; a user can call `__throw` directly.
Add `ThrowStmt`, `GoStmt` and `IfExpr` nodes to `AST.h`, with visitors in all six visitor
classes. Acceptance: `fmt` round-trips each; `if (c) sideEffectA() else sideEffectB()` runs
exactly one side effect.

### 4.4 Conformance suite
- New directory `tests/lang/<area>/<name>.st`, each with `<name>.expected` (exact stdout) or
  `<name>.error` (a substring that must appear on stderr, plus non-zero exit).
- Runner `scripts/test-lang.sh`: runs every case, diffs, prints a pass/fail table, exits
  non-zero on any failure. Also runs `stratos fmt` on each passing case and checks the formatted
  file produces the same output (formatter round-trip for free).
- Seed it with the 95 probes. Cases for unimplemented features are committed with their
  intended output and listed in `tests/lang/KNOWN_FAILING`; the runner fails if a listed case
  starts passing (so the list is kept honest) or an unlisted case fails.
- Doc-snippet check `scripts/check-doc-snippets.sh`: extract every ```` ```stratos ```` block
  from `docs/src`, `docs/user`, `README.md`, `CLAUDE.md`; run the parser only (snippets are
  fragments); fail on parse errors. Start with an allowlist of the 216 known-bad blocks and
  shrink it phase by phase. A block that is intentionally invalid is fenced as
  ```` ```stratos-invalid ````.

### 4.5 Land and verify the in-flight work
The working tree already has code for the following. Each needs a fresh build, a conformance
case, the formatter rule, and the editor grammar entry before it counts as done:

| Feature | Before [ran] | In-flight state [src] |
|---|---|---|
| `loop { }` | parse error, `break` "outside of a loop" | contextual keyword, `WhileStmt.isLoop` |
| `try` / `catch` / `finally`, `throw` | whole construct dropped | `TryStmt`, `ThrowException`; `throw` lowered (see 4.3) |
| `expect e else { }` | parse error | `ExpectExpr` |
| `go fn() {...};`, `go f(x);` | parse error | lowered (see 4.3) |
| `fn f() T => expr;` | function undefined | `FunctionDecl.isExpressionBody` |
| Enum payloads `Custom(r: int)` | whole enum dropped | `EnumDecl.payloads` |
| `val {name, age} = obj;` | undefined variables | `DestructuringDecl.isObject` |
| `use net.http;` | not found | `UseStmt.moduleName` as path |
| `when` arms `in a..b`, `is T`, subjectless `when { }` | no output | parsed as `UnaryExpr`; see D10 for the range bound |
| `if ok { }` parsed as struct init | no output | `noStructInit` flag, `headExpression()` |
| `*=`, `/=`, `not` | dropped | tokens matched in `assignment()` / `unary()` |
| `42 as float` | "Unsupported target type" | handled in cast |

### 4.6 `stratos fmt` deletes the body of every file that has a package line

Found while building the suite's formatter check (2026-12-14), confirmed on both the 2026-03-16
binary and the in-progress build: `stratos fmt` on

```stratos
package main;

fn main() {
    println("hi");
}
```

prints only `package main;`. Cause [src]: `Parser::packageDeclaration()` puts the rest of the
file into `PackageDecl.declarations`, and `Formatter::visit(PackageDecl&)` writes the package
line and never visits them. `stratos fmt -w` therefore truncates the file. 51 of the 56
currently passing conformance cases fail the round-trip for this reason.

- Fix: visit `stmt.declarations` in `Formatter::visit(PackageDecl&)` with the blank-line logic
  from `Formatter::format()`, skipping null entries.
- Guard: `fmt -w` must refuse to write when the formatted text does not re-parse, or when it
  re-parses to fewer top-level declarations than the input.
- Until fixed, do not run `stratos fmt -w` on anything not under version control.
- Then run `scripts/test-lang.sh --fmt` and work through what remains; comments are the next
  thing to check (whether the formatter preserves them at all).

### 4.7 Progress log

**2026-12-14, end of day.** Results below are from a build of the working tree made out of
tree (see "Build" below), not from `src/build/stratos`, which is still the 2026-03-16 binary.

| Binary | Conformance cases passing |
|---|---|
| `src/build/stratos` (2026-03-16) | 28 of the first 89 |
| Working tree after the TODO / quick-reference pass | 56 of 89 |
| Working tree after Phase 1 | 71 of 95, 24 listed in `tests/lang/KNOWN_FAILING` |

The examples suite is unchanged by Phase 1: 60 exit 0, 10 exit 1, 15 time out, 15 have no
entry point; the only output differences are thread ids, GC timings and random UUIDs.

Phase 0:
- Done: 4.2 (parse errors print and exit non-zero for run, check, build, fmt), 4.4 conformance
  suite and runner, 4.5 landed for `loop`, `try`/`catch`/`finally`/`throw`, `expect`, `go`,
  `=>` bodies, enum payload declarations and constructors, `val {a, b} = obj`, dotted `use`,
  `when` arms `in`/`is` and statement form, `if x { }`, `*=` `/=`, `not`, `as float`.
- Done, partly: 4.6. `fmt` now emits the declarations under a package line, and refuses (exit
  1, file untouched) whenever its output would not lex to the same tokens as the input or
  would lose comments. That makes it safe, not good: it still refuses any file with `pub`,
  class fields, generics, `async`, comments, or the lowered `throw` / `go` / if-expression
  (32 of the 64 passing cases that have an expected output). The AST does not keep comments, so an AST printer cannot fix
  this; the formatter needs to be rebuilt on the token stream with comments kept as tokens.
- Not started: 4.1 (GUI build option, CI, `scripts/test-all.sh` and `rebuild-stratos.sh`
  paths), the doc-snippet check, 4.3 (real nodes for `throw`, `go`, if-expression).

Phase 1: done, except the editor grammars (definition-of-done item 9) for the new tokens. `docs/design/grammar.ebnf` is updated. Also fixed on the way, because the
compound operators needed it: assignment to array and map elements (`a[0] = 1`, `m["k"] = v`,
`obj.items[2] = 30`) did not work at all, and string indexing `s[0]`.

Build: the in-tree `src/build.sh` cannot complete on this machine (no `SDL2/SDL_ttf.h`). The
out-of-tree script used so far extracts the two SDL dev packages' headers into a scratch
directory without installing them; 4.1 replaces that with a proper build option.

**2026-12-14, later.** Working tree: 78 of 97 conformance cases pass, 19 in `KNOWN_FAILING`.

- Examples suite rebuilt: `scripts/test-all.sh` now runs every project under `examples/` as a
  project (`stratos run .` in a temporary copy) and checks it against `examples/SUITE.txt`:
  62 pass, 13 are known failures with the reason recorded, 27 are skipped (GUI, server, or
  manual setup). Unlisted examples fail the run. `examples/run-all-examples.sh` and
  `rebuild-stratos.sh` no longer point at paths that do not exist.
  Running whole projects exposed failures the old single-file runs hid (`imports`, `maps`,
  `oop-class-visibility`, `threads/*`). Examples fixed: `expect`, `primes-no-gc` (iteration
  over nested arrays), `threads/*` and `websocket/*` headers, parenthesised `for` in two demos.
- Phase 2.3 and 3.2/3.3, interim form: `Some(v)`, `Ok(v)`, `Err(e)` are built-in constructors;
  `when` arms destructure `Some(v)`, `None`, `Ok(v)`, `Err(e)` and `Enum.Variant(a, b)`,
  nested (`Some(Ok(v))`), with `_`, literals in payload position, and guards
  (`pattern if cond ->`, and `n if n > 3 ->` naming the subject). Bindings are scoped to the
  guard and the arm body. `Result.ok` / `Result.err` produce the same values as `Ok` / `Err`.
  This reuses expression nodes for patterns (a `CallExpr` whose callee is a known constructor)
  instead of the separate `Pattern` AST described in 2.3; that node, exhaustiveness checking
  and typing of `Some`/`Ok`/`Err` are still to do.
- Still failing, by phase: 3.4/3.5 `?.` and `?:`; 4.1 typed arrow-lambda parameters, 4.3 named
  arguments, 4.4 varargs/spread, 4.5 function-typed return values; 5.1 `super`, 5.3 interface
  conformance, 5.4 generic enums, 5.5 struct printing; 6 `use` alias and selective import;
  7 map methods on literal maps and Unicode string lengths; 9 static checks.
- Newly visible, not yet planned: STUI event handlers print `<stui-event>` parse errors now
  that parse errors are reported; `std/terminal` prints "Invalid escape sequence" warnings
  from the lexer on load; lexer errors (unterminated string) still do not fail the run.

**2026-12-24.** 395 of 395 conformance cases, `KNOWN_FAILING` empty, formatter round-trip
clean; examples 72 pass, 0 known failing, 30 skipped. What changed since the entries above is
summarised in section 0. Landed on this date, each with conformance cases:

- 4.3: real AST nodes for `throw`, `go`, if-expressions and ternaries, `?:`, `?.` and stepped
  ranges; the `__throw`, `__go`, `__if_expr`, `__elvis`, `__safe_nav` and `__range` intrinsics
  are gone (`sema/intrinsic_names_are_not_callable`).
- 2.2 and 2.3: `when` arms without `;`, coverage of a `when` used as a value, alternatives
  binding the same names.
- 3.6 and 3.7: `expect e else (name) { }`, the block must leave; call stack on an uncaught error.
- 5.1, 5.2, 5.3: implicit parent constructor, `override`, interface signatures; unknown
  things in a class body are errors.
- 6: selective import of an unknown name is an error.
- 9.4 and 9.6: argument count and names; Optional discipline with narrowing.
- 10.4: `stratos test`, `stratos check --syntax`; `build`/`compile` find std the way `run` does.
- 4.1 and 4.4: `ci.yml`, `scripts/check-doc-snippets.py`.
- Outside the plan: `u64` over its full range, the std functions that were declared without
  an implementation (net, http, crypto, json, csv, collections, concurrent, fs, io, log,
  terminal, zip), `STRATOS_NO_NET=1`, HTTP middleware order, STUI event handlers.

Status of the open design points below: privacy is per class now; `crypto.bcrypt` is real
(libcrypt, or PBKDF2 when it is absent); goroutines run under one interpreter lock; `when value {` without parentheses, the wide meaning of failure in `expect`,
the ternary and `nil`/`null` are as described and documented. Still open: `///` is an ordinary
comment, only `/** */` is a doc comment that `stratos doc` reads, although `CLAUDE.md` shows `///`.

Open design points raised by the landed work, for the language owner:
- `when value {` is accepted without parentheses as well as `when (value) {`.
- Privacy is currently per file, not per class: non-`pub` members are reachable from anywhere
  in the declaring file. `tests/lang/classes/private_by_default` therefore fails.
- `expect` treats a thrown error, `void`, a failed `Result` and an empty `Optional` all as
  failure.
- Ternary `c ? a : b` was implemented before D2 was decided; it is still in the parser.
- `nil` and `null` were added as builtins before D3 was decided.
- `crypto.bcrypt` / `bcryptVerify` returned a constant hash and `true` for every password;
  they now raise "not implemented". Needs a real implementation or removal.
- Doc comments: only `/** */` is lexed as one; `CLAUDE.md` documents `///`.
- Goroutines run on real threads over shared interpreter state (a data race when a goroutine
  spawns another while `main` waits in `receive()`).

**2026-12-24, later (round 4).** 424 conformance cases. The first CI run failed in the
examples step; causes and fixes: two examples need packages that are submodules and are not
checked out there (the suite now skips them and says so); signals and stores were compiled
out with the GUI although they need no display (now always built; `stratos --features`
reports the build, `needsgui` marks the one example that still needs it); a project's files
were loaded in the order the file system listed them, so `test-prelude-functions` ran the
`main` of whichever file came last (now name order, entry point last). Also: argument checks
for constructors, methods and module functions; `///` doc comments; payload types of
`Some`/`Ok`/`Err`; narrowing across loops and at run time for every type; a `when` value over
an open type needs `else`; native std types constructed by name; options before or after the
path; `run` applies the private-function check; `build`/`compile` find std like `run`; every
native declared. Timings before and after on this machine (best of 3, ms): fib(27) 3602 to
1538; loops 5765 to 4248; array push/index/iterate 38802 to 1202; strings 870 to 825; map
writes and reads 64151 to 210; method calls 3540 to 1473.

## 5. Phase 1: operators and literals (small, independent)

**1.1 `++`, `--`, `%=`** (D13). [ran] dropped today.
- Lexer: add `PLUS_PLUS`, `MINUS_MINUS`, `PERCENT_EQUAL`; lex greedily after `+`, `-`, `%`.
- Parser: in `expressionStatement()`, after parsing the expression, if the next token is
  `PLUS_PLUS`/`MINUS_MINUS`, build the same `BinaryExpr` that `x += 1` builds. Add
  `PERCENT_EQUAL` to the list in `assignment()`.
- Validate the assignment target in the parser (variable, member access, or index); today
  `assignment()` accepts anything on the left ("In a full compiler, we'd check" [src]).
- Sema: error if the target is a `val`.
- Tests: counter loops; `a[i]++`; `this.n--`; `1++` and `x = i++` are errors.

**1.2 Numeric literals.** [ran] `1.5e3`, `0b1010`, `1_000` each drop the statement; `0xFF` works.
- Lexer `number()`: exponent `[eE][+-]?digits` (only when followed by a digit, so `1.e` method
  access is unaffected); prefixes `0b`, `0o`; `_` separators between digits. Store the cleaned
  text in the token.
- Interpreter literal evaluation: parse by base; values that overflow `int` are a compile error.

**1.3 Triple-quoted strings `"""..."""`.** [ran] parse error. Lexer only: same escapes and
interpolation as a normal string, but it may span lines and contain unescaped `"`. No
indentation stripping.

**1.4 Pipe operator.** [ran] `5 |> sq() |> inc()` gives "Missing argument for parameter: x".
- The parser already builds a `BinaryExpr` with `PIPE`. Define semantics in the interpreter:
  `a |> f` calls `f(a)`; `a |> f(b)` calls `f(a, b)` (left value becomes the first argument).
  Implement by evaluating the right side as a call target: if it is a `CallExpr`, prepend the
  value to its arguments instead of evaluating it first.
- Sema: right side must be a callable or a call.

**1.5 `float`** (D11): add `float` to `parseType()`/`parseCastType()` and the type table as an
alias of `double`; `x is float` true for doubles.

## 6. Phase 2: `when` completed

`when` is the language's only pattern-matching construct, and four later features depend on it
(Optional, Result, enum payloads, error handling).

**2.1 Statement form without `;`.** [ran] `when (c) { ... }` followed by another statement
prints nothing; it only works written as `when (c) { ... };`.
- In `Parser::statement()`, restore a `WHEN` branch: parse `whenExpression()`, wrap in
  `ExpressionStmt`, and make the trailing `;` optional when the expression is a `when` (same
  rule for `if` used as a statement).
- In expression position (`val r = when ... ;`) the `;` belongs to the `val` and stays required.

**2.2 Arm separators.** Docs write expression arms without `;` (`"a" -> "A"`). Accept `;`, `,`
or a newline-terminated arm: after an expression arm body, consume an optional `;` or `,`; the
next arm starts at the next token. Requires the arm body to be parsed with `expression()` when
it is not a block and not a statement keyword.

**2.3 A real pattern AST.** Today a case condition is an `Expr`, and `in`/`is` are encoded as
`UnaryExpr` with a fake operator [src]. Replace with:

```cpp
struct Pattern {
    enum Kind { Value, Range, Type, Constructor, Wildcard } kind;
    std::unique_ptr<Expr> value;            // Value: equality; Range: the a..b / a..=b expr
    std::string typeName;                   // Type: `is T`
    Token ctor;                             // Constructor: Some / Ok / Err / Enum.Variant
    std::vector<Pattern> subpatterns;       // Constructor arguments
    Token binding;                          // a bare identifier binds the matched value
};
struct WhenCase { std::vector<Pattern> patterns; std::unique_ptr<Expr> guard; ... };
```

- Parsing a pattern: `_` is `Wildcard`; `in e` is `Range`; `is T` is `Type`;
  `Name(p, ...)` or `Enum.Variant(p, ...)` is `Constructor`; anything else is `Value`.
  Inside a constructor pattern, a bare lower-case identifier is a binding, a literal is a value.
- Guards: `pattern if cond ->`. `if` is unambiguous here because an arm's pattern never starts
  an if-expression after a complete pattern.
- Interpreter (`whenConditionMatches`): match recursively; on success define bindings in a new
  environment that encloses the guard and the arm body.
- Sema: declare bindings in the arm's scope (today `Some(v) -> println(v)` reports "Undefined
  variable 'v'" [ran]); all alternatives of one arm (`A(x), B(x) ->`) must bind the same names.
- Exhaustiveness: when the subject's static type is an enum, `Optional` or `Result` and the
  `when` is used as an expression, require every variant or an `else`. Warning first, error
  once the examples are clean.

**2.4 Range bound** per D10: `in 4..10` excludes 10, `in 4..=10` includes it. Add `DOT_DOT_EQUAL`
to the lexer and to `Parser::range()`; `for i in 0..=3` follows from the same change
([ran] currently drops the loop).

## 7. Phase 3: absence and failure (`Optional`, `Result`, safe navigation)

Depends on Phase 2.3. This is the largest gap: `null-safety.md` and `error-handling.md` are
almost entirely non-working.

**3.1 `Optional<T>` as a type.** [ran] `fn find(id: int) Optional<int> {` fails: "Expect '{'
before function body. Found: Optional".
- `parseType()`: accept `Optional<T>` (the `OPTIONAL` token is a keyword, so the identifier
  path misses it) and the postfix sugar `T?` (D4). `T?` must be parsed in `parseType()` only,
  so it cannot collide with expression-level `?` tokens.
- Runtime representation: the interpreter already special-cases instances whose class name is
  `Optional` (`isSome` etc.) and `Result` (`isOk`) [src]. Keep that representation, and make it
  the only one: `None` evaluates to the shared empty Optional.

**3.2 Constructors `Some(v)`, `None`, `Ok(v)`, `Err(e)`.** [ran] "Undefined variable 'Ok'".
- Register `Some`, `Ok`, `Err` as built-in functions in the interpreter's global environment
  and in the semantic analyzer's global scope, producing the existing `Optional`/`Result`
  instances. `Result.ok(...)`/`Optional.some(...)` already exist [src]; keep them as synonyms.
- Typing: `Some(v)` has type `Optional<typeof v>`; `None` is assignable to any `Optional<T>`;
  `Ok`/`Err` infer the missing type argument from the function's declared return type.

**3.3 Patterns** `Some(v)`, `None`, `Ok(v)`, `Err(e)` in `when`: constructor patterns from 2.3
with these four names built in.

**3.4 Safe navigation `a?.b`, `a?.f()`.** [ran] parse error; the `QUESTION_DOT` token exists and
the parser never uses it.
- Parser `call()`: handle `QUESTION_DOT` beside `DOT`. Mark the access node `isSafe`.
- Interpreter: if the receiver is `None`, the whole postfix chain to the right short-circuits
  to `None`; otherwise unwrap, evaluate, and wrap the result in `Some` unless it is already an
  Optional (no `Optional<Optional<T>>`).
- Sema: `?.` on a non-optional receiver is a warning; `.` on an `Optional<T>` receiver for a
  member of `T` is an error ("use ?. or unwrap").

**3.5 Elvis `a ?: b`** (D5). [ran] parse error.
- Parser: new level between `assignment()` and `range()`, right-associative.
- Interpreter: evaluate `a`; if `None`, evaluate and return `b`; otherwise the unwrapped value.
  `b` is evaluated lazily. `a ?: return` / `a ?: throw e` must work, so the right side accepts
  the diverging statements as expressions (see 3.7).

**3.6 `expect e else { }`** [in flight]: define it on top of this model. Unwraps `Some`/`Ok`;
on `None`/`Err` runs the block, which must diverge (sema error if it can fall through). Inside
the block, the failure value is available as `it` for `Err` (decide: `it`, or
`else (e) { ... }`; recommended `else (e) { }` to avoid a magic name).

**3.7 Error handling coherence.** There are now three mechanisms: `Result`, `try`/`catch`,
`expect`. Fix the rules and document them in `error-handling.md`:
- `throw` accepts any value; `catch (e: T)` matches by runtime type, `catch (e)` matches all.
  Multiple `catch` clauses are tried in order (extend `TryStmt` from one clause to a vector).
- A built-in `Error` class with `message: string` so that `catch (e: Error) { e.message }`
  from `CLAUDE.md` works; runtime errors raised by the interpreter (division by zero, bad
  index, failed cast) are thrown as `Error` so user code can catch them.
- `finally` runs on normal exit, on `throw`, and on `return`/`break`/`continue` passing
  through. The interpreter implements control flow with C++ exceptions (`ReturnException`,
  `BreakException`, `ContinueException`, `ThrowException` [src]); `finally` and `defer` must
  catch all four, run, and rethrow.
- An uncaught `throw` prints the value and a stack of Stratos frames and exits non-zero
  ([ran] today `throw "boom"` in `main` prints nothing).

## 8. Phase 4: functions

**4.1 Typed lambda parameters `(x: int) => x * 2`.** [ran] parse error; `(x) => ...` works.
- `LambdaExpr` stores `std::vector<Token>` for arrow lambdas [src]. Change it to
  `std::vector<Parameter>` (name, optional type, optional default), shared with the `fn(...)`
  lambda form.
- `primary()`: on `(`, scan ahead to the matching `)` and check for `=>`. If found, parse a
  parameter list; otherwise parse a grouping expression.
- Optional return type: `(x: int) int => x * 2` is not supported; use `fn(x: int) int => ...`.

**4.2 Function types.** [ran] `fn ap(f: fn(int) int, x: int)` and a return type `fn() int` both
fail to parse.
- `parseType()`: `fn` `(` type-list `)` return-type?. Canonical string form `fn(int,int)->int`
  so existing string-based type comparison keeps working.
- `Function<A, B, R>` (2 doc uses) is accepted as a synonym and normalised to the same string.

**4.3 Named arguments.** [ran] `greet(name: "B", greeting: "Yo")` drops the statement; default
parameter values already work ("Hi B").
- `CallExpr`: add `std::vector<std::string> argNames` (empty string for positional).
- `finishCall()`: an argument that starts with `IDENTIFIER COLON` is named.
- Interpreter: bind positionals first, then named, then defaults. Applies to functions, methods
  and constructors; natives reject named arguments.
- Sema: unknown name, duplicate, positional after named, missing required parameter.

**4.4 Varargs.** 7 doc lines in `functions.md`; `grammar.ebnf` already says
`param ::= "..."? IDENTIFIER`. Use that form: `fn sum(...nums: int) int`.
- `Parameter.isVariadic`; only the last parameter. The callee sees `array<int>`.
- Spread at the call site, `sum(...xs)` (2 doc uses in `async.md`), in the same change.

**4.5 Closures returning closures.** [ran] `fn mk() fn() int { var c = 0; return fn() int { c += 1;
return c; }; }` fails only because of 4.2. Add a conformance case proving captured variables are
shared by reference and survive the defining call.

## 9. Phase 5: classes, enums, types

**5.1 `super`.** [ran] `super(n)` in a constructor and `super.hi()` are parse errors; the `SUPER`
token exists and no stage uses it.
- AST: `SuperExpr { Token keyword; Token method; }` (method empty for the constructor call).
- Parser `primary()`: `super` followed by `(` or by `.` name.
- Interpreter: needs the *lexically enclosing* class, not the runtime class of `this`. Push the
  class name on a stack when entering a method; resolve `super.m` starting from
  `classes[enclosing].superclassName` [src]. `super(args)` runs the parent constructor on the
  same instance.
- Constructor chaining rule: if a subclass constructor does not call `super(...)` and the parent
  has a constructor with no required parameters, it is called implicitly first; if the parent
  constructor has required parameters, missing `super(...)` is a sema error. Check existing
  examples first: several subclasses currently assign parent fields by hand, which stays legal.
- Sema: `super` outside a class with a superclass is an error.

**5.2 Modifiers.** `private` (18 doc lines) is accepted as an explicit no-op (D9). `override`
(2 doc lines): accept; sema error if no parent method of that name exists. Both are contextual
keywords at member-declaration position only. [ran] `pub static fn` is rejected; it is not
documented, so it is out of scope.

**5.3 Interface conformance.** [ran] a class declaring `: D` without implementing `area()`
compiles and runs. In sema, after collecting all classes: for each interface in a class's
parent list, every signature must be implemented with the same parameter and return types.

**5.4 Enums.**
- Payload variants [in flight]: constructing `Shape.Circle(3)`, matching `Shape.Circle(r) ->`
  (Phase 2.3), printing (`Shape.Circle(3)`), equality (structural).
- Generic enums `enum Opt<T> { Some(v: T), Nothing }`: [ran] whole enum dropped. Parse the type
  parameter list in `enumDeclaration()` the way `classDeclaration()` does.
- Explicit values `enum C { Red = 1 }`: [ran] dropped; not documented. Out of scope.

**5.5 Printing values.** [ran] `println` of a struct, an instance, or the result of `map`/`split`
prints `[unknown type]`; an array prints `[array<int>]`.
- One `stringify(RuntimeValue)` in the interpreter used by `print`, `println`, `printf`,
  interpolation, and string concatenation: arrays `[1, 2, 3]`, maps `{"a": 1}`, structs
  `Point { x: 1, y: 2 }`, instances `ClassName { ... }` or the result of a user `toString()` if
  defined, Optional `Some(3)`/`None`, Result `Ok(3)`/`Err("x")`. Cycle-safe (depth cap).

## 10. Phase 6: modules

- **Dotted `use`** [in flight]: confirm `use db.mysql;`, `use net.http;`, `use encoding.xml;`
  resolve to `std/<a>/<b>/init.st`, and decide what name is bound (`mysql`, the last segment).
  [ran] bare `use mysql|psql|redis` are "not found", so those modules are unreachable today.
- **Alias** `use math as m;`: [ran] "Undefined variable 'm'". `UseStmt` gets `alias`; the module
  loader registers the namespace under the alias; sema declares the alias.
- **Selective** `use math.{sin, cos};`: [ran] this happened to run, but confirm it is real and
  not error recovery. `UseStmt.symbols`; import only those names, unqualified; error on a name
  the module does not export.
- **`export X from`**: one doc page (`packages.md`). Recommend cutting; `pub` already controls
  export.
- **Dotted packages** `package com.example.utils;`: [ran] parsed as `package com`. Accept a
  dotted path; the existing rule that root files are `package main` stays.
- **Modules that fail to load** [ran, old binary]: `os` and `zip` report "Module 'strings'/'io'
  is not imported" from inside their own `init.st`; `xml` uses `null`; `terminal` has an
  invalid escape sequence; `net`, `template` also fail. Each is a small std fix once Phase 0
  makes the errors visible. Add one conformance case per std module that only does `use x;`
  and calls one function.

## 11. Phase 7: collections and strings

- **Map indexing**: [ran] `m["alice"]` gives "Cannot index type: map<string,any>"; a `m.set` /
  `m.has` sequence aborts with `std::bad_any_cast`. Implement index read and index assignment for maps
  in `visit(IndexExpr&)` and the assignment path; a missing key is a runtime `Error`, with
  `m.get(k)` returning `Optional`. Audit every map method for the `bad_any_cast` (see 13.2).
- **Array methods**: [ran] `filter` is "Unknown array method"; `map`, `push`, `length` work.
  Implement the documented set in one place: `filter`, `reduce`, `forEach`, `find`, `contains`,
  `indexOf`, `slice`, `join`, `reverse`, `sort`, `first`, `last`, `isEmpty`. Take the list from
  `CLAUDE.md` and `docs/src/stdlib/collections*.md`; do not add undocumented ones.
- **String indexing**: [ran] `s[0]` gives "Cannot index type: string". Return `char`.
- **Unicode**: [ran] `"héllo".length()` is 6 and `substring(0, 2)` cuts a code point in half.
  Decide: lengths and indices count code points (recommended) or bytes; implement a UTF-8
  aware index helper and use it in `length`, `substring`, indexing, `reverse`, iteration.
- **Missing natives**: [ran] `"42".toInt()` gives "Native function not found: strings::toInt".
  Run the audit in 13.1 and fix the whole class of bug at once.

## 12. Phase 8: concurrency and `defer`

- **`defer`**: [ran] runs only when the function exits through an explicit `return;`. Implement
  a per-call defer stack in the function-call path: run in LIFO order when the body completes
  normally, on `return`, and when a `ThrowException` propagates (then rethrow). A throw inside
  a deferred call replaces the in-flight one.
- **`select`**: [ran] with a value already buffered, `select { case v <- ch: ... else: ... }`
  takes `else`. Fix readiness: poll each case's channel with a non-blocking try-receive under
  the channel's lock; pick a ready case (random among several, as in Go); with no `else`, block
  on a shared condition variable until one is ready. Add the send case `case ch <- v:` only if
  D6 is reversed.
- **`go`** [in flight]: confirm the closure captures by reference and that `main` exiting does
  not kill running goroutines silently without documentation saying so.
- **`async` / `await`**: [ran] the basic case works. Add conformance cases for awaiting several
  futures, errors thrown inside an async function surfacing at `await`, and `await` outside
  `async` being a sema error.

## 13. Phase 9: static semantics

The checker currently accepts almost everything [ran]: `val x = 1; x = 2;` prints 2;
`val x: int = "str"` and `fn f(a: int) int { return "s"; }` run; a function that can fall off
the end without returning is accepted. This phase overlaps the four `TODO`s in
`SemanticAnalyzer.cpp` (binary operand types, callable callee, `when` arm type, return type).

Order matters, because stricter checks break existing code. For each check: implement as a
warning, run all `examples/` and `std/`, fix what it finds, then promote to an error.

1. `val` reassignment (error). Lowest risk, highest value.
2. Assignment and initialiser type mismatch where both sides have a known static type.
   `any` and unknown types are always compatible.
3. Return type: every `return` matches the declared type; non-`void` functions return on all
   paths (simple structural check: last statement is `return`, `throw`, an exhaustive
   `if`/`else` or `when` whose branches all return, or `loop` without `break`).
4. Call checks: callee is callable; argument count and types against the signature, including
   defaults, named arguments and varargs.
5. Binary operator operand types, with the implicit `int` to `double` widening spelled out.
   Decide and document whether `string + int` concatenates or is an error.
6. Optional discipline from Phase 3 (no `.` on `Optional<T>`, no `None` into non-optional).
7. Interface conformance (5.3), `when` exhaustiveness (2.3).

## 14. Phase 10: standard library and CLI gaps

**10.1 Declared-but-missing audit.** Write `scripts/audit-natives.sh`: list every function
declared `native` (or bodiless) in `std/**/init.st`, list every name registered in
`NativeRegistry.cpp`, print both differences. [ran] known members of the first set:
`json.stringify`, `json.encode`, `strings.toInt`, `crypto.md5`, `crypto.sha256`
("declared but not implemented"). Fix or delete each declaration. Run the audit in CI.

**10.2 `std::bad_any_cast`.** [ran] `math.abs(-3)`, `math.max(1, 2)` (ints where doubles are
expected) and `m.has("b")` abort the process. Natives take arguments as `std::any`. Add typed
accessors (`argInt`, `argDouble` with int widening, `argString`, ...) that throw a Stratos
`Error` naming the function and parameter, convert natives to use them, and wrap native
dispatch in a catch so a bad cast can never terminate the interpreter.

**10.3 Wrong results.** [ran] `base64.encodeString("hi")` returns `hi`. Tie to the `TODO`s in
`std/encoding/base64/init.st` and `std/crypto/init.st` ("Fix Result type instantiation"), which
Phase 3 unblocks.

**10.4 CLI.** [ran] `stratos run hello.st` with a bare filename fails ("cannot make absolute
path"; `./hello.st` works): normalise with `std::filesystem::absolute` before taking the parent
path. Program arguments after the file are ignored: pass them through and expose as `os.args()`.
`stratos test` looks for a `cases/` directory that does not exist: point it at `tests/lang` or
at `*_test.st` files using `std/testing`, and document which.

## 15. Phase 11: the `compile` backend

`IRGenerator.cpp` has 16 `TODO`s covering `for`, unary operators, casts, lambdas, structs,
`when`, string interpolation, `defer`, destructuring, `select` and async. It is behind the
interpreter on features that already work, so it is a separate project, not part of closing
the docs gap. Before planning it: establish whether `stratos compile` produces a working
binary for `examples/hello-world` today. For this plan the only requirement is item 6 of the
definition of done: every construct the backend cannot compile yields a diagnostic naming the
construct, never silent wrong output.

## 16. Order, size and dependencies

| Order | Phase | Size | Depends on | Unblocks |
|---|---|---|---|---|
| 1 | 0 Foundations | M | SDL decision | everything |
| 2 | Decisions D1-D14 | owner's time | | doc rewrites, phases 2, 3 |
| 3 | 1 Operators, literals | S | 0 | about 30 doc blocks |
| 4 | 2 `when` | M | 0, D10 | 3, 5.4 |
| 5 | 3 Optional / Result / errors | L | 2 | `null-safety.md`, `error-handling.md`, std `TODO`s |
| 6 | 4 Functions | M | 0 | `functions.md` |
| 7 | 5 Classes, enums, printing | M | 2 | `oop.md` |
| 8 | 7 Collections, strings | M | 3 (for `Optional` returns) | stdlib pages |
| 9 | 6 Modules | S-M | 0 | db, xml, template guides |
| 10 | 8 Concurrency, `defer` | M | 3.7 | `concurrency.md` |
| 11 | 9 Static semantics | L | all syntax phases | |
| 12 | 10 Std and CLI | M | 3 | |
| - | 11 Backend | separate | | |

S: up to a day. M: several days. L: a week or more. These are rough and assume one person who
knows the interpreter.

Progress measure: the number of doc blocks on the doc-snippet allowlist (216 at the start) and
the number of entries in `tests/lang/KNOWN_FAILING`. Both should reach zero; the cut list in
section 2 removes roughly a third of the 216 by rewriting docs, without any implementation.

## 17. Risks

- **Stricter parsing and checking break existing examples.** Mitigated by the warning-first
  rule in Phase 9 and by recording Phase 0 fallout explicitly.
- **Contextual keywords.** `loop`, `try`, `catch`, `finally`, `throw`, `go`, `in`, `is`,
  `private`, `override` are identifiers to the lexer [src]. Code using them as names keeps
  working only if every contextual check looks at the following token. Add a conformance case
  per word that uses it as a variable name and as a method name.
- **Struct-literal ambiguity.** `Name {` is a struct initialiser in expressions and a block
  after `if`/`while`/`for`/`when`. The in-flight `noStructInit` flag must be reset inside
  parentheses, brackets and call arguments, so `if (check(P { x: 1 })) { }` still works.
- **`?` family.** With ternary cut (D2), `?` appears only as `?.`, `?:` and the type suffix
  `T?`. If ternary is kept, `a ? .5 : b` and `a ?: b` need lexer rules and tests.
- **Exceptions as control flow.** `defer`, `finally`, loops and function calls all intercept
  C++ exceptions. One missed rethrow swallows a `return`. Cover with conformance cases that
  nest `defer` inside `try` inside a loop with `break`, `continue` and `return`.
- **String-typed types.** Types are compared as strings (`"map<string,any>"`) [src]. New type
  forms (`fn(int)->int`, `T?`) need one canonical spelling produced in one place, or equal
  types will compare unequal.
