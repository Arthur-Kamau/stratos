grammar StratosLanguage;

// ANTLR4 grammar of Stratos for the IntelliJ plugin (highlighting and structure).
//
// The source of truth is the hand-written parser, src/src/parser/Parser.cpp; the full
// description is docs/design/grammar.ebnf. This grammar follows it, with these
// deliberate differences:
//
//   - It accepts a little more than the parser where being exact would need semantic
//     predicates (each such place has a comment). An editor grammar should not report
//     errors the real parser does not.
//   - Type arguments are parsed as types. The real parser skips any balanced token run
//     between '<' and '>'.
//   - The end of a `when` arm cannot depend on a line break here (white space is not
//     seen by the parser), so the terminator of an expression arm is simply optional.
//   - '->' and '=>' are one token (ARROW), as in the real lexer.
//   - '>>' is not a token: a right shift is two '>' tokens (see shiftOp), so that
//     Array<Map<string, int>> closes its two type-argument lists.
//   - Doc comments ('///' lines and '/** ... */') are plain LINE_COMMENT and
//     BLOCK_COMMENT tokens. The real parser strips them before parsing; here they are on
//     the hidden channel like every other comment.
//
// Contextual words (private, override, loop, go, try, catch, finally, throw, expect,
// in, is, step, downTo) are identifiers to the real lexer. Here they are tokens, and
// the parser rules softKeyword / identifier let them be used as names everywhere else.
// 'Some' was a token before this revision and is kept; it is an ordinary name too.
//
// Where a declaration introduces a name, the rule spells out (ID | softKeyword) instead
// of using `identifier`, so that the ID token stays a direct child of fnDecl, varDecl
// and param for the plugin's PSI code.

script
    : (declaration | statement)* EOF
    ;

// ---------------------------------------------------------------------------
// Declarations
// ---------------------------------------------------------------------------

declaration
    : visibility? (varDecl | fnDecl | classDecl | structDecl | enumDecl)
    | PUB? (interfaceDecl | typeAliasDecl | packageDecl | useDecl)
    ;

visibility
    : PUB
    | PRIVATE
    ;

// use math;   use net.http;   use math as m;   use math.{sqrt, PI};
// The ';' may be left out.
useDecl
    : USE (identifier | ASYNC) ('.' memberName)* importList? (AS identifier)? ';'?
    ;

importList
    : '.' '{' (memberName (',' memberName)*)? '}'
    ;

// package main;   package std.fs;   package old { ... }
// Without a block the rest of the file belongs to the package; here it simply follows
// as further declarations of the script. The ';' may be left out.
packageDecl
    : PACKAGE (identifier | ASYNC) ('.' memberName)* (';' | block)?
    ;

// val x = 1;   var y: string = "hi";   val (a, b) = pair;   val {name, age} = person;
varDecl
    : (VAL | VAR) (ID | softKeyword | TYPE | SELECT) (':' type)? ('=' expr)? ';'
    | (VAL | VAR) '(' identifier (',' identifier)* ')' '=' expr ';'
    | (VAL | VAR) '{' identifier (',' identifier)* '}' '=' expr ';'
    ;

// fn add(a: int, b: int) int { ... }
// fn twice(x: int) int => x * 2;
// fn area() float;                         (signature only)
// Used for top-level functions and for methods. A method may be named by a keyword
// (memberKeyword); the real parser allows that for methods only, and `select` for
// functions.
fnDecl
    : ASYNC? FN (ID | softKeyword | memberKeyword) typeParams? '(' paramList? ')' returnType? fnBody
    ;

returnType
    : ':'? type
    ;

fnBody
    : block
    | ARROW expr ';'
    | ';'
    ;

paramList
    : param (',' param)*
    ;

// A default value and '...' (variadic) are both optional; so is the type.
param
    : '...'? (ID | softKeyword) (':' type)? ('=' expr)?
    ;

// The real parser skips whatever stands between '<' and '>'.
typeParams
    : '<' typeParam (',' typeParam)* '>'
    ;

typeParam
    : identifier (':' type)?
    ;

classDecl
    : CLASS identifier typeParams? heritage? '{' classMember* '}'
    ;

structDecl
    : STRUCT identifier typeParams? '{' structMember* '}'
    ;

// The real parser uses one rule for classes and interfaces, so the body is the same.
interfaceDecl
    : INTERFACE identifier typeParams? heritage? '{' classMember* '}'
    ;

// class C : Base, P, Q
heritage
    : ':' identifier (',' identifier)*
    ;

enumDecl
    : ENUM identifier typeParams? '{' enumList? '}'
    ;

enumList
    : enumVariant (',' enumVariant)* ','?
    ;

// Red   or   Custom(r: int, g: int, b: int)
enumVariant
    : identifier ('(' (enumPayloadField (',' enumPayloadField)*)? ')')?
    ;

enumPayloadField
    : memberName (':' type)?
    ;

// type Handler = fn(Request) Response;
typeAliasDecl
    : TYPE identifier '=' type ';'
    ;

// Modifiers in any order. `async` belongs to fnDecl: it stands directly before `fn`.
// A stray ';' between members is allowed.
classMember
    : memberModifier* (varDecl | fnDecl | constructorDecl)
    | ';'
    ;

memberModifier
    : PUB
    | PRIVATE
    | OVERRIDE
    ;

structMember
    : PUB? identifier ':' type (',' | ';')?
    ;

// Not referenced: a signature is a fnDecl whose fnBody is ';'. Kept because the rule
// existed before.
fnSignature
    : ASYNC? FN (ID | softKeyword | memberKeyword) typeParams? '(' paramList? ')' returnType? ';'
    ;

// (The real parser does not allow '...' on a constructor parameter.)
constructorDecl
    : CONSTRUCTOR '(' paramList? ')' block
    ;

// ---------------------------------------------------------------------------
// Types
// ---------------------------------------------------------------------------

// int, string?, json.JsonValue, Result<string, Error>, array<int>, map<string, int>,
// Optional<T>, fn(a: int, b: int) int, u8*
// string, float, char, any, array, map, Array, Map, Result ... are plain identifiers.
type
    : OPTIONAL '<' type '>'
    | FN '(' (fnTypeParam (',' fnTypeParam)*)? ')' type?
    | typeName ('.' identifier)* typeArgs? '*'* '?'?
    ;

fnTypeParam
    : (identifier ':')? type
    ;

typeName
    : identifier
    | T_INT
    | T_DOUBLE
    | T_BOOL
    | T_VOID
    | T_UNIT
    | I8
    | I16
    | I32
    | I64
    | U8
    | U16
    | U32
    | U64
    | F32
    | F64
    | USIZE
    | ISIZE
    | ASYNC
    ;

typeArgs
    : '<' type (',' type)* '>'
    ;

// The type after `as`: no '*' and no '?' suffix, no function type.
castType
    : OPTIONAL '<' castType '>'
    | typeName ('.' identifier)* typeArgs?
    ;

// ---------------------------------------------------------------------------
// Statements
// ---------------------------------------------------------------------------

block
    : '{' (declaration | statement)* '}'
    ;

// Order matters: where an input fits two alternatives ANTLR takes the first, so the
// forms that start with a contextual word come before exprStmt, and block comes before
// everything (a '{' at the start of a statement is a block, not a map literal).
statement
    : block
    | ifStmt
    | whileStmt
    | forStmt
    | loopStmt
    | returnStmt
    | breakStmt
    | continueStmt
    | deferStmt
    | selectStmt
    | tryStmt
    | throwStmt
    | goStmt
    | whenStmt
    | exprStmt
    ;

// if x > 0 { ... } else if x < 0 { ... } else { ... }
// The condition needs no parentheses. (The real parser never reads a struct literal in
// the head of if/while/for/when; here that follows from `primary` preferring a plain
// name.)
ifStmt
    : IF expr statement (ELSE statement)?
    ;

whileStmt
    : WHILE expr statement
    ;

// for i in 0..10 { }   for item in items { }   for var i: int in 10 downTo 0 step 2 { }
forStmt
    : FOR (VAL | VAR)? identifier (':' type)? IN expr statement
    ;

loopStmt
    : LOOP block
    ;

returnStmt
    : RETURN expr? ';'
    ;

breakStmt
    : BREAK ';'
    ;

continueStmt
    : CONTINUE ';'
    ;

deferStmt
    : DEFER statement
    ;

// select { case v <- ch: ...   case ch <- v: ...   else: ... }
// The body of a case is one statement (which may be a block).
selectStmt
    : SELECT '{' selectCase* '}'
    ;

selectCase
    : CASE expr (LARROW expr)? ':' statement
    | ELSE ':' statement
    ;

// try { } catch (e: Error) { } finally { }
// Also: catch (e) { }, catch e { }, catch { }.
tryStmt
    : TRY block (catchClause+ finallyClause? | finallyClause)
    ;

catchClause
    : CATCH ('(' (identifier (':' type)?)? ')' | identifier)? block
    ;

finallyClause
    : FINALLY block
    ;

throwStmt
    : THROW expr ';'
    ;

// go worker(ch);   go fn() { ... };
goStmt
    : GO expr ';'
    ;

// A statement that is exactly a `when` ends at its closing brace; the ';' is optional.
whenStmt
    : whenExpr ';'?
    ;

// `i++;` and `i--;` are statements only.
exprStmt
    : expr (INC | DEC)? ';'
    ;

// ---------------------------------------------------------------------------
// Expressions
// ---------------------------------------------------------------------------

// Highest precedence first, as ANTLR4 wants for a left-recursive rule. From the bottom
// up this is the order of the real parser:
//   assignment, conditional, range (with step), pipe, or, and, | ^ &, equality,
//   comparison, elvis, shift, + -, * / %, cast, unary, call/index/member.
//
// Differences from the real parser, all on the accepting side:
//   - `step` is its own binary operator here; really it may only follow a range
//     (`a..b step n`, `a downTo b step n`).
//   - a range is not associative in the real parser; here `a..b..c` parses.
//   - the real parser allows one cast per operand; here `x as A as B` parses.
expr
    : expr '(' argList? ')'                         # CallExpr
    | expr typeArgs '(' argList? ')'                # GenericCallExpr
    | expr '[' expr ']'                             # IndexExpr
    | expr '.' memberName                           # AccessExpr
    | expr safeDot memberName                       # SafeAccessExpr
    | unaryOp expr                                  # UnaryExpr
    | AWAIT expr                                    # AwaitExpr
    | expr AS QUESTION? castType                    # CastExpr
    | expr multOp expr                              # MulExpr
    | expr addOp expr                               # AddExpr
    | expr shiftOp expr                             # ShiftExpr
    | <assoc=right> expr elvis expr                 # ElvisExpr
    | expr elvis elvisJump                          # ElvisJumpExpr
    | expr compOp expr                              # CompExpr
    | expr eqOp expr                                # EqExpr
    | expr '&' expr                                 # BitAndExpr
    | expr '^' expr                                 # BitXorExpr
    | expr '|' expr                                 # BitOrExpr
    | expr andOp expr                               # AndExpr
    | expr orOp expr                                # OrExpr
    | expr pipeOp expr                              # PipeExpr
    | expr rangeOp expr                             # RangeExpr
    | expr STEP expr                                # StepExpr
    | <assoc=right> expr QUESTION expr ':' expr     # TernaryExpr
    | <assoc=right> expr assignOp expr              # AssignExpr
    | primary                                       # AtomExpr
    ;

// a ?: return x     a ?: break     a ?: continue     a ?: throw e
elvisJump
    : RETURN expr?
    | BREAK
    | CONTINUE
    | THROW expr
    ;

// The plain name (ID, softKeyword) must stay before structInit: where both fit, as in
// `if done { }`, ANTLR then reads the name and leaves the '{' to the statement.
primary
    : INT
    | FLOAT
    | STRING
    | CHAR
    | TRUE
    | FALSE
    | NONE
    | ID
    | softKeyword
    | THIS
    | SUPER                     // super(...) or super.name
    | OPTIONAL                  // Optional.some(v), Optional.none()
    | SELECT                    // a function named select: select(cases)
    | ASYNC                     // the module: async.delay(10)
    | structInit
    | lambda
    | ifExpr
    | whenExpr
    | expectExpr
    | '(' expr ')'
    | arrayLiteral
    | mapLiteral
    ;

argList
    : arg (',' arg)*
    ;

// greet(name: "B")   sum(...xs)   f(x)
arg
    : identifier ':' expr
    | '...' expr
    | expr
    ;

// Point { x: 1.0, y: 2.0 }   Pair<int, string> { ... }   io.Result<string, Error> { ... }
structInit
    : identifier typeArgs? '{' (fieldInit (',' fieldInit)* ','?)? '}'
    | identifier '.' identifier typeArgs '{' (fieldInit (',' fieldInit)* ','?)? '}'
    ;

fieldInit
    : memberName ':' expr
    ;

arrayLiteral
    : '[' (expr (',' expr)*)? ']'
    ;

// {"a": 1, "b": 2}   {name: "x"}   {1: "one"}
mapLiteral
    : '{' (mapEntry (',' mapEntry)*)? '}'
    ;

mapEntry
    : (identifier | STRING | INT) ':' expr
    ;

// fn(x: int) int => x * 2      fn(x) { return x * 2; }
// (x) => x * 2      (a: int, b: int) int => a + b      () => 42      async (a, b) => a + b
// (The real parser takes a result type on the parenthesised form only when the first
// parameter has a type, and no types at all after `async`.)
lambda
    : FN '(' lambdaParams? ')' type? (ARROW lambdaBody | block)
    | ASYNC? '(' lambdaParams? ')' type? ARROW lambdaBody
    ;

lambdaParams
    : lambdaParam (',' lambdaParam)*
    ;

lambdaParam
    : identifier (':' type)?
    ;

// block first: after the arrow a '{' opens a block, not a map literal
lambdaBody
    : block
    | expr
    ;

// val sign = if (x < 0) -1 else 1;
ifExpr
    : IF '(' expr ')' expr ELSE expr
    ;

// when x { ... }   when (x) { ... }   when { cond -> ... }   when () { ... }
whenExpr
    : WHEN ('(' ')' | expr)? '{' whenEntry* '}'
    ;

// 1 -> ...     2, 3 -> ...     in 4..10 -> ...     is string -> ...
// n if n > 100 -> ...          else -> ...
whenEntry
    : (ELSE | whenPattern (',' whenPattern)* (IF expr)?) ARROW whenBody
    ;

// Some(x), Ok(v), Color.Custom(r, g, b) and the like are ordinary expressions here.
whenPattern
    : IN expr
    | IS type
    | expr
    ;

// A block (an optional ',' or ';' after it is tolerated); an expression ended by ';',
// by ',' or, in the real parser, by the end of the line or the closing brace; or any
// other statement with its own ending (`else -> return 0;`).
whenBody
    : block (',' | ';')?
    | expr (INC | DEC)? (',' | ';')?
    | statement
    ;

// val v = expect parse(s) else { return; };
// val v = expect parse(s) else (e) { println(e); return; };
expectExpr
    : EXPECT expr ELSE ('(' identifier ')')? block
    ;

// ---------------------------------------------------------------------------
// Names
// ---------------------------------------------------------------------------

identifier
    : ID
    | softKeyword
    ;

// Contextual words: keywords only in the rules that name them, identifiers elsewhere.
softKeyword
    : LOOP
    | GO
    | TRY
    | CATCH
    | FINALLY
    | THROW
    | EXPECT
    | IN
    | IS
    | STEP
    | DOWNTO
    | PRIVATE
    | OVERRIDE
    | SOME
    ;

// After '.' and '?.', as a method name, an enum payload field, a struct-literal field,
// in an import list and in a module path, these keywords are accepted as names too.
memberName
    : identifier
    | memberKeyword
    ;

memberKeyword
    : USE
    | FOR
    | IF
    | WHILE
    | RETURN
    | VAR
    | VAL
    | TRUE
    | FALSE
    | SELECT
    | TYPE
    | WHEN
    | CASE
    | DEFER
    | AS
    | ASYNC
    | AWAIT
    | PACKAGE
    | ENUM
    | STRUCT
    | CLASS
    | INTERFACE
    | BREAK
    | CONTINUE
    | NOT
    | AND
    | OR
    | T_INT
    | T_DOUBLE
    | T_BOOL
    | T_VOID
    | T_UNIT
    ;

// ---------------------------------------------------------------------------
// Operators
// ---------------------------------------------------------------------------

pipeOp : '|>' ;
orOp : '||' | OR ;
andOp : '&&' | AND ;
eqOp : '==' | '!=' ;
compOp : '<' | '<=' | '>' | '>=' ;
addOp : '+' | '-' ;
multOp : '*' | '/' | '%' ;
unaryOp : '!' | '-' | NOT | '~' ;
safeDot : '?.' ;
elvis : '?:' ;
shiftOp : '<<' | '>' '>' ;
rangeOp : '..' | '..=' | DOWNTO ;
assignOp : '=' | '+=' | '-=' | '*=' | '/=' | '%=' ;

// ---------------------------------------------------------------------------
// Lexer rules
// ---------------------------------------------------------------------------

// Reserved words
VAL : 'val' ;
VAR : 'var' ;
FN : 'fn' ;
CLASS : 'class' ;
STRUCT : 'struct' ;
INTERFACE : 'interface' ;
ENUM : 'enum' ;
PACKAGE : 'package' ;
USE : 'use' ;
CONSTRUCTOR : 'constructor' ;
IF : 'if' ;
ELSE : 'else' ;
WHILE : 'while' ;
RETURN : 'return' ;
WHEN : 'when' ;
TRUE : 'true' ;
FALSE : 'false' ;
NONE : 'None' ;
SOME : 'Some' ;
FOR : 'for' ;
BREAK : 'break' ;
CONTINUE : 'continue' ;
DEFER : 'defer' ;
CASE : 'case' ;
SELECT : 'select' ;
AS : 'as' ;
ASYNC : 'async' ;
AWAIT : 'await' ;
SUPER : 'super' ;
THIS : 'this' ;
PUB : 'pub' ;
TYPE : 'type' ;
AND : 'and' ;
OR : 'or' ;
NOT : 'not' ;
OPTIONAL : 'Optional' ;

// Type keywords. (INT and FLOAT below are the number literals.)
T_INT : 'int' ;
T_DOUBLE : 'double' ;
T_BOOL : 'bool' ;
T_VOID : 'void' ;
T_UNIT : 'unit' ;
I8 : 'i8' ;
I16 : 'i16' ;
I32 : 'i32' ;
I64 : 'i64' ;
U8 : 'u8' ;
U16 : 'u16' ;
U32 : 'u32' ;
U64 : 'u64' ;
F32 : 'f32' ;
F64 : 'f64' ;
USIZE : 'usize' ;
ISIZE : 'isize' ;

// Contextual words (see softKeyword)
LOOP : 'loop' ;
GO : 'go' ;
TRY : 'try' ;
CATCH : 'catch' ;
FINALLY : 'finally' ;
THROW : 'throw' ;
EXPECT : 'expect' ;
IN : 'in' ;
IS : 'is' ;
STEP : 'step' ;
DOWNTO : 'downTo' ;
PRIVATE : 'private' ;
OVERRIDE : 'override' ;

// Punctuation and operators. There is deliberately no '>>' token (see shiftOp).
ARROW : '->' | '=>' ;
LARROW : '<-' ;
PIPE : '|>' ;
ELLIPSIS : '...' ;
DOTDOTEQ : '..=' ;
DOTDOT : '..' ;
SAFE_DOT : '?.' ;
ELVIS : '?:' ;
QUESTION : '?' ;
INC : '++' ;
DEC : '--' ;
PLUS_ASSIGN : '+=' ;
MINUS_ASSIGN : '-=' ;
STAR_ASSIGN : '*=' ;
SLASH_ASSIGN : '/=' ;
PERCENT_ASSIGN : '%=' ;
EQ : '==' ;
NEQ : '!=' ;
LE : '<=' ;
GE : '>=' ;
SHL : '<<' ;
OROR : '||' ;
ANDAND : '&&' ;
LT : '<' ;
GT : '>' ;
ASSIGN : '=' ;
BANG : '!' ;
PLUS : '+' ;
MINUS : '-' ;
STAR : '*' ;
SLASH : '/' ;
PERCENT : '%' ;
AMP : '&' ;
BAR : '|' ;
CARET : '^' ;
TILDE : '~' ;
LPAREN : '(' ;
RPAREN : ')' ;
LBRACE : '{' ;
RBRACE : '}' ;
LBRACK : '[' ;
RBRACK : ']' ;
COMMA : ',' ;
DOT : '.' ;
SEMI : ';' ;
COLON : ':' ;

ID : [a-zA-Z_] [a-zA-Z0-9_]* ;

// 42, 1_000, 0xFF, 0b1010, 0o17. A leading zero is not octal. No suffixes.
INT
    : DEC_DIGITS
    | '0' [xX] HEX_DIGITS
    | '0' [bB] BIN_DIGITS
    | '0' [oO] OCT_DIGITS
    ;

// 3.14, 1e3, 1.5E-3. A digit stands on both sides of the point, so `0..3` is a range
// and `2.abs()` a method call.
FLOAT
    : DEC_DIGITS '.' DEC_DIGITS EXPONENT?
    | DEC_DIGITS EXPONENT
    ;

// "text", "Hello, $name!", "Sum: ${a + b}", and """...""" (may contain '"').
// An interpolation ${...} may itself contain string literals and braces, so it is
// matched as a unit; the string is still a single token.
STRING
    : '"""' .*? '"""'
    | '"' (STRING_ESC | STRING_INTERP | ~["\\])* '"'
    ;

// 'a', '\n', '\''
CHAR : '\'' ('\\' . | ~['\\\r\n]) '\'' ;

fragment DEC_DIGITS : [0-9] ('_'? [0-9])* ;
fragment HEX_DIGITS : [0-9a-fA-F] ('_'? [0-9a-fA-F])* ;
fragment BIN_DIGITS : [01] ('_'? [01])* ;
fragment OCT_DIGITS : [0-7] ('_'? [0-7])* ;
fragment EXPONENT : [eE] [+\-]? DEC_DIGITS ;
fragment STRING_ESC : '\\' . ;
fragment STRING_INTERP : '${' INTERP_PART* '}' ;
fragment INTERP_PART
    : '{' INTERP_PART* '}'
    | '"' ('\\' . | ~["\\])* '"'
    | ~["{}]
    ;

// White space and comments go to the hidden channel rather than being skipped: the
// IntelliJ lexer adaptor has to see every character of the file. Doc comments
// ('///' lines, '/** ... */') are LINE_COMMENT and BLOCK_COMMENT too.
WS : [ \t\r\n]+ -> channel(HIDDEN) ;
LINE_COMMENT : '//' ~[\r\n]* -> channel(HIDDEN) ;
BLOCK_COMMENT : '/*' .*? '*/' -> channel(HIDDEN) ;
