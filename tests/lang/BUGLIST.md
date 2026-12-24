# Stratos conformance suite: bug list (every entry in tests/lang/KNOWN_FAILING)

State: 286 cases, 218 pass, 68 known failing. Interpreter: /home/kamau/.cache/stratos-build/bin/stratos.
"old" = listed before this pass (19). "new" = added in this pass (49).
Fix locations are estimates. Only the `==` / `!=` one was confirmed by reading the source
(`Interpreter.cpp` around lines 585-600); the rest are inferred from the error text and behaviour.
Size: S = up to a day, M = several days, L = a week or more.

## A. Interpreter.cpp: binary operators and value formatting

One root cause covers the first seven rows: `visit(BinaryExpr&)` handles `==` only for int/int,
double/double and string/string, and `!=` only for int/int and double/double. For any other
operand types `lastValue` is never set, so the expression evaluates to its right operand.

| Case | Feature | Snippet | Actual | Intended | Size |
|---|---|---|---|---|---|
| basics/string_not_equal (new) | `!=` on strings | `println("abc" != "abd");` | prints `abd`; an `if a != b` on strings follows the right operand | `true` | S |
| basics/bool_not_equal (new) | `!=` on bools | `println(true != false);` | `false` (and `true != true` prints `true`) | `true` / `false` | S |
| basics/char_comparison (new) | `==`, `!=` on chars | `println('a' == 'b');` | prints `b`; `if c == 'a'` does not run | `false`; branch runs | S |
| collections/array_equality (new) | `==`, `!=` on arrays | `println([1, 2] == [1, 2]);` | prints `[1, 2]` | `true` (structural) | S |
| classes/instance_equality (new) | `==` on instances | `val b = a; println(a == b);` | `[unknown type]` | `true` for the same instance, `false` for another | S |
| structs/equality (new) | `==` on structs | `println(p == Point { x: 1, y: 2 });` | `[unknown type]` | `true` (structural) | S |
| enums/payload_equality (new) | `==` on payload enum values | `println(Shape.Circle(2) == Shape.Circle(2));` | `[unknown type]` | `true` (structural, plan 5.4) | S |
| basics/string_ordering (new) | `<` `>` `<=` `>=` on strings | `println("a" < "b");` | runtime error "cannot compare string with string" | lexicographic `true` | S |
| basics/division_by_zero (new) | int division by zero | `val z = 0; println(1 / z);` | process dies with SIGFPE, exit 136, no message | non-zero exit with a "division by zero" error | S |
| errors/catch_division_by_zero (new) | catching it | `try { println(1 / z); } catch (e) { println("caught"); }` | SIGFPE, exit 136 | `caught` (plan 3.7: runtime errors are thrown as `Error`) | S (same fix) |
| basics/float_to_string (new) | float to text | `val f = 2.5; println("${f}"); println("v=" + f); println(f as string); printf("{}\n", f);` | `2.500000` in all four | `2.5`, same as `println(f)` | S (one `stringify`, plan 5.5) |
| collections/array_printing_bool_float (new) | printing arrays | `println([true, false]); println([1.5, 2.5]);` | `[array<bool>]`, `[1.500000, 2.500000]` | `[true, false]`, `[1.5, 2.5]` | S (same `stringify`) |
| structs/init_and_print (old) | printing a struct | `println(Point { x: 1, y: 2 });` | `[unknown type]` | `Point { x: 1, y: 2 }` | S-M (same `stringify`) |
| classes/to_string (new) | user `toString()` | `println(p); println("${p}");` | `[unknown type]`, `[P]` | result of `toString()` both times (plan 5.5) | S-M (same `stringify`) |
| enums/payload_printing (new) | printing a payload enum | `println(Shape.Circle(3));` | `[unknown type]` | `Shape.Circle(3)` (plan 5.4) | S (same `stringify`) |
| optional/printing (new) | printing Optional / Result | `println(Some(3)); println(None); println(Ok(1)); println(Err("x"));` | `[unknown type]` four times | `Some(3)`, `None`, `Ok(1)`, `Err("x")` (plan 5.5) | S (same `stringify`) |

## B. Interpreter.cpp: classes, functions, collections, control flow

| Case | Feature | Snippet | Actual | Intended | Size |
|---|---|---|---|---|---|
| classes/inherited_method (new) | calling a method defined only in the parent | `class B : A {...}  B().hi()` where only `A` defines `hi` | "Undefined method: B::hi" | `A.hi` | S-M (method lookup must walk `superclassName`) |
| classes/inherited_dynamic_dispatch (new) | inherited method calling an overridden one, 3 levels | `B().intro()` where `A.intro` calls `this.who()` | "Undefined method: B::intro" | `I am B` | same fix |
| classes/super (old) | `super(n)`, `super.hi()` | `constructor(n: string) { super(n); }` | parse error "Expect expression. Found: super" | `B A x` | M (parser + interpreter, plan 5.1) |
| classes/field_default_values (new) | field initialisers | `class A { pub var x: int = 5; }  A().x` | `0` (string field: empty) | `5` | S (run field initialisers at instantiation) |
| classes/missing_field (new) | reading an undeclared field | `println(a.nope);` | prints `[unknown type]`, exit 0 | error naming `nope`, non-zero exit | S |
| classes/private_by_default (old) | privacy of non-`pub` members | `println(A().r);` with `var r` | prints `1` | error mentioning "private" | M (privacy is per file today) |
| functions/named_function_as_value (new) | named function as a value | `fn twice(...)...  apply(twice, 4); val t = twice; [1, 2].map(twice)` | "Undefined variable: twice" (it works after `\|>`) | `8`, `16`, `[2, 4]` | S-M (identifier lookup falls back to the function table) |
| functions/too_many_arguments (new) | extra arguments | `fn f(a: int) int ...  f(1, 2)` | runs, prints `1` | error (needle: "argument") | S (call path or sema) |
| collections/empty_array (new) | methods on `[]` | `val e: array<int> = []; e.length(); e.push(1);` | "Unknown array method: length" (also `push`, `pop`) | `0`, `true`, `[1]` | S-M (empty literal has no element type) |
| collections/nested_array_length (new) | methods on an array of arrays | `val g = [[1, 2, 3], [4, 5, 6]]; g.length()` | "Unknown array method: length" | `2`, `3` | S-M (same dispatch-by-element-type problem) |
| std/math_average (new) | consequence of the row above | `math.average([1.0, 2.0, 4.5])` | "Unknown array method: length" inside std | `2.5`, median `2.5` | same fix (`Array<double>` parameter) |
| collections/array_join (new) | `join` | `[3, 1, 2].join(", ")` | "Unknown array method: join" (it works on the result of `split`) | `3, 1, 2` | S |
| collections/array_slice (new) | `slice` | `[1, 2, 3, 4].slice(1, 3)` | "Unknown array method: slice" | `[2, 3]` | S |
| collections/maps (old) | `has` on a literal map | `m.has("bob")` | "Type error calling maps.has()" | `true` / `false` | S-M (plan 7) |
| collections/map_set_remove (new) | `set`, `remove`, `has` | `m.set("c", 3); m.remove("a");` | "Type error calling maps.set()" (also with a declared `map<string, int>`) | `3 3 false true 2` | same fix |
| collections/map_missing_key (new) | missing key | `println(m["zz"]);` | prints `[unknown type]`, exit 0 | runtime error naming the key (plan 7) | S |
| collections/map_values_iteration (new) | iterating `m.values()` | `for v in m.values() { println(v); }` | "Failed to iterate over any array in for loop" | `1` | S |
| collections/strings_unicode (old) | code points | `"héllo".length()`, `substring(0, 2)` | `6`, half a character | `5`, `hé` | M (plan 7) |
| control/defer_loop_variable (new) | `defer` using a loop variable | `for i in 0..2 { defer println("deferred ${i}"); }` | "Undefined variable: i" at function exit | `deferred 1`, `deferred 0` | S-M (defer must capture its environment) |
| errors/multiple_catch (new) | several `catch` clauses | `try {...} catch (e: E1) {...} catch (e: E2) {...}` | parse error at the second `catch` | `e1`, `e2` | M (parser + `TryStmt` vector, plan 3.7) |
| optional/none_is_some (new) | `isSome()` on `None` | `val n: Optional<int> = None; n.isSome()` | `[unknown type]` | `false` | S |
| optional/unwrap_none (new) | `unwrap()` on `None` | `n.unwrap()` | prints `[unknown type]`, exit 0 | error mentioning `None`, non-zero exit | S (same: `None` is not the Optional instance the method code expects) |

## C. Parser (with interpreter work behind it)

| Case | Feature | Snippet | Actual | Intended | Size |
|---|---|---|---|---|---|
| functions/closures (old) | function-typed return value | `fn counter() fn() int {` | "Expect '{' before function body. Found: fn" | `2`, `1` | S-M (plan 4.2/4.5) |
| functions/lambda_typed_params (old) | `(x: int) => x * 2` | as shown | "Expect ')' after expression. Found: :" | `8`, `3` | M (plan 4.1) |
| functions/default_and_named_args (old) | named arguments | `greet(name: "B", greeting: "Yo")` | "Expect ')' after arguments. Found: :" | `Hi B`, `Yo B`, `Hey C` | M (plan 4.3) |
| functions/varargs (old) | varargs and spread | `sum(...xs)` | "Expect expression. Found: ..." | `0`, `6`, `9` | M (plan 4.4) |
| optional/elvis (old) | `a ?: b` | `println(a ?: "default");` | "Expect ')' after arguments. Found: ?:" | `default`, `set` | M (plan 3.5) |
| optional/safe_navigation (old) | `a?.b` | `lookup(1)?.name ?: "nobody"` | "Expect ')' after arguments. Found: ?." | `ada`, `nobody` | M (plan 3.4) |
| enums/generic (old) | `enum Maybe<T>` | as shown | "Expect '{' before enum body. Found: <" | `3` | S-M (plan 5.4) |
| structs/generic (new) | `struct Pair<T>` and `Pair<int> { a: 1, b: 2 }` | as shown | "Expect '{' before struct body. Found: <" | `3` (the grammar lists `structDecl` with type parameters) | S-M |
| modules/use_alias (old) | `use math as m;` | as shown | "Expect expression. Found: as" | `2` | S-M (plan 6) |
| modules/use_selective (old) | `use math.{sqrt};` | as shown | "Expect module name after '.'. Found: {" | `3` | S-M (plan 6) |

## D. Lexer / literal evaluation

| Case | Feature | Snippet | Actual | Intended | Size |
|---|---|---|---|---|---|
| basics/i64_literal (new) | 64-bit literal | `val big: i64 = 5000000000;` | "Number literal out of range: 5000000000" | `5000000000`, then `5000000001` | M (needs a 64-bit integer runtime value; `int` is 32-bit) |
| literals/int_min (new) | smallest `int` | `println(-2147483648);` | "Number literal out of range: 2147483648" | `-2147483648` | S (fold the unary minus into the literal) |

## E. Semantic analyzer

| Case | Feature | Snippet | Actual | Intended | Size |
|---|---|---|---|---|---|
| basics/val_reassign (old) | `val` reassignment | `val x = 1; x = 2;` | prints `2` | compile error | S (plan 9.1) |
| sema/initializer_type_mismatch (old) | initialiser type | `val x: int = "str";` | prints `str` | compile error | M (plan 9.2) |
| sema/argument_type_mismatch (old) | argument type | `f("no")` for `f(a: int)` | prints `no` | compile error | M (plan 9.4) |
| sema/missing_return (old) | missing return | non-void function falling off the end | prints `[unknown type]` | compile error | M (plan 9.3) |
| sema/unknown_type (new) | undeclared type name | `val x: Nope = 1;` | prints `1` | error naming `Nope` | S |
| functions/duplicate_definition (new) | two functions with one name | `fn f() int { return 1; } fn f() int { return 2; }` | prints `2` | error (needle "already defined", the wording used for variables) | S |
| classes/interface_not_implemented (old) | interface conformance | `class Square : Shape` without `area()` | runs | error naming `area` | M (plan 5.3) |
| structs/missing_field (new) | struct literal lacking a field | `P { x: 1 }` for `struct P { x; y }` | runs | error naming `'y'` | S |
| structs/unknown_field (new) | struct literal with an extra field | `P { x: 1, zz: 2 }` | runs | error naming `zz` | S |

## F. NativeRegistry (declared in std, no native behind it)

| Case | Feature | Snippet | Actual | Intended | Size |
|---|---|---|---|---|---|
| collections/string_to_int (new) | `"42".toInt()` | as shown | "Native function not found: strings::toInt" | `43` after `+ 1` (plan 7, 10.1) | S |
| std/crypto_hashes (new) | `crypto.sha256`, `crypto.md5` | `crypto.sha256("abc")` | "declared but not implemented" | `ba7816bf...15ad`, `90015098...7f72` | S-M (OpenSSL is already linked) |
| std/io_path_join (new) | `io.pathJoin` | `io.pathJoin(["a", "b", "c.txt"])` | "declared but not implemented" | `a/b/c.txt` | S |
| std/os_env (new) | `os.setenv`, `os.getenv` | `os.setenv("K", "v1"); os.getenv("K")` | "declared but not implemented" | `v1`, `true`, `fallback` | S |
| std/regex_matches (new) | `regex.matches` result | `println(regex.matches("[0-9]+", "123"));` | `[unknown type]`; `if regex.matches(...)` is never true | `true`, `false`, branch runs | S (native returns a value the interpreter does not treat as bool) |

## G. std .st files

| Case | Feature | Snippet | Actual | Intended | Size |
|---|---|---|---|---|---|
| std/regex_validators (new) | `regex.isEmail` etc. | `regex.isEmail("a@b.co")` | "Undefined property: regex.EMAIL_PATTERN" | `true false true true` | S (std/regex/init.st qualifies its own constants as `regex.X`; or fix module self-reference in the interpreter) |
| std/json_validate (new) | `json.validate` | `json.validate("{\"a\": 1}")` | "Undefined method: JsonValue::ok" | `true`, `false` | S (std/encoding/json/init.st calls `.ok()` on a parse result) |
| std/strings_word_count_spacing (new) | `strings.wordCount` | `strings.wordCount("one two  three")` | `4` | `3` | S (std/strings/init.st splits on single spaces) |
| std/crypto_secure_compare (new) | `crypto.secureCompare` | `crypto.secureCompare("secret", "secret")` | `false` | `true` | S (likely falls out of the `!=` fix in A; check std/crypto/init.st afterwards) |

## Not in KNOWN_FAILING but observed while probing (no case written; see open questions)

- `strings.toSnakeCase("helloWorld")` gives `helloworld` (only splits on spaces).
- `"abc".substring(1)` with one argument: type error.
- `json.jsonStringify({"a": 1})` prints `null`.
- A `when` expression with no matching arm and no `else` yields `[unknown type]`.
- `if 1 { }` is accepted (non-bool condition).
- Lexer errors such as an unterminated string print a message but the failure exit comes from the parser.
