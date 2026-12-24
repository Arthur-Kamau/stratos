---
title: CLI Reference
description: Complete reference for all Stratos command-line tools and options
---

# Command-Line Interface Reference

The `stratos` command-line tool provides everything you need to build, run, and manage Stratos projects.

## Installation

```bash
# Install Stratos compiler
curl -sSL https://get.stratos-lang.org | sh

# Verify installation
stratos --version
```

## Quick Reference

| Command | Description |
|---------|-------------|
| `stratos <file.st>` | Compile a single file to an executable |
| `stratos run <file.st> [-- args]` | Execute a program directly |
| `stratos check <file\|dir> [--syntax]` | Parse and analyze without code generation |
| `stratos fmt <file\|dir> [-w\|--check]` | Format source code |
| `stratos build` | Build a project into one executable |
| `stratos new <name>` | Create new project |
| `stratos get` | Fetch dependencies |
| `stratos test [path]` | Run every `*_test.st` file |
| `stratos doc generate` | Generate documentation (HTML, Markdown, JSON) |
| `stratos generate-ir <file\|dir>` | Generate LLVM IR (`.ll`) |

## Commands

### stratos compile

Compile a file or project into one executable in `build/`. The executable contains the interpreter, your program and the standard library modules it uses, so it runs on a machine without Stratos installed and needs no `STRATOS_STD`.

```bash
stratos compile hello.st
# ✓ Built /path/to/build/hello (34 files bundled with the interpreter)
./build/hello
```

The standard library is looked up the same way as for `stratos run` (see [Locating the standard library](#locating-the-standard-library)).

**Usage:**
```bash
stratos compile <file.st>
stratos compile <directory>
stratos <file.st>              # Shorthand
```

**Options:**
- `-o, --output <file>` - Specify output file path
- `-v, --verbose` - Enable verbose output
- `-r, --run` - Execute after compiling
- `-t, --target <target>` - `native` (default), `wasm` or `wasm-emscripten`
- `-O0`, `-O1`, `-O2` (default), `-O3`, `-Os`, `-Oz`, or `--opt <level>` - Optimization level

**Examples:**
```bash
# Compile single file
stratos compile hello.st

# Compile with custom output
stratos compile hello.st -o bin/hello

# Compile and run
stratos compile hello.st --run

# Compile all files in directory
stratos compile src/
```

### stratos run

Execute a Stratos program directly without explicit compilation step.

**Usage:**
```bash
stratos run <file.st> [options]
stratos run <directory> [options]  # Uses stratos.conf
stratos run [options]              # Uses stratos.conf in current dir
stratos run <file.st> -- <args>    # Pass arguments to the program
```

Everything after `--` is given to the program, which reads it with `os.args()`:

```bash
stratos run app.st -- one two      # os.args() is ["one", "two"]
```

An executable made by `stratos build` or `stratos compile` takes its arguments directly: `./build/app one two`.

**Examples:**
```bash
# Run a simple program
stratos run hello.st

# Run with verbose output
stratos run -v server.st

# Run with the DevTools server (http://localhost:9222, UI on http://localhost:8080)
stratos run --devtools server.st
```

**Options:**
- `-v, --verbose` - Enable verbose output
- `--devtools` - Start the DevTools server for debugging

Before a program runs it is parsed and analysed. Errors found at that stage (a type mismatch, assigning to a `val`, a call to a module function that does not exist, a missing `return`, access to a private field) are printed as `[Error] file:line:column: message`, the program does not start, and the exit status is 1. See [Type Checking](/guide/basics#type-checking).

### stratos check

Parse and analyse source files without running them. It reports the same compile errors as `stratos run`, so it is a fast way to validate a file or a whole directory.

**Usage:**
```bash
stratos check <file.st>
stratos check <file.stui>          # STUI declarative UI files are checked too
stratos check <directory>          # every .st and .stui file under it
stratos check <path> --syntax      # lexer and parser only, no semantic analysis
```

`--syntax` (before or after the path) is useful for fragments that do not form a whole program: it reports syntax errors but not undefined names or type errors.

**Examples:**
```bash
stratos check src/main.st
# ✓ src/main.st is valid

stratos check src/
```

The exit status is 0 when every file is valid and 1 otherwise, for a single file as well as for a directory.

### stratos fmt

Format source files. Without options the formatted code is printed; nothing is changed on disk. The formatter fixes indentation and spacing; it keeps every comment and keeps your line breaks (a list you split over several lines stays split), collapsing only runs of blank lines.

**Usage:**
```bash
stratos fmt <file.st>            # Print the formatted file
stratos fmt <file|directory> -w  # Rewrite files in place
stratos fmt <file|directory> --check
```

**Options:**
- `-w, --write` - Write the result back to the file
- `--check` - Change nothing; exit with status 1 if any file is not formatted
- `-v, --verbose` - Enable verbose output

### stratos generate-ir

Write the LLVM IR (`.ll`) for a file or project into `build/`.

**Usage:**
```bash
stratos generate-ir <file.st>
stratos generate-ir <project_dir>
```

### stratos doc generate

Generate API documentation from doc comments.

**Usage:**
```bash
stratos doc generate [options]
```

**Options:**
- `-s, --source <dir>` - Source directory (default `src`)
- `-o, --output <dir>` - Output directory (default `docs`)
- `-f, --format <format>` - `html` (default), `md` or `json`
- `-t, --title <title>` - Title of the generated documentation
- `-v, --verbose` - Enable verbose output

### stratos build

Build a project using configuration from `stratos.conf`. The result is one executable named after the project in `build/` (interpreter, project sources and standard library bundled), not an LLVM IR file. Use `stratos generate-ir` if you want the `.ll`.

**Usage:**
```bash
stratos build [project_dir]
```

**Options:**
- `-v, --verbose` - Show detailed build information
- Project directory (optional, defaults to current directory)

**Examples:**
```bash
# Build current project
stratos build

# Build specific project
stratos build ../my-project

# Build with verbose output
stratos build -v
```

**Project Structure:**
```
my-project/
├── stratos.conf        # Project configuration
├── src/
│   └── main.st        # Source files
├── deps/               # Dependencies
└── build/              # Build output
```

### stratos new

Create a new Stratos project with standard structure.

**Usage:**
```bash
stratos new <project-name>
```

**Examples:**
```bash
# Create new project
stratos new my-app

# Creates:
my-app/
├── stratos.conf
├── src/
│   └── main.st
├── build/
├── libs/
├── tests/
├── README.md
└── .gitignore
```

**Generated stratos.conf:**
```hocon
project {
  name = my-app
  version = "1.0.0"
  description = "A new Stratos project"
  authors = ["Your Name"]
  license = "MIT"
}

build {
  entry = src/main.st
  output = build/my-app
}

dependencies = [
  # {
  #   name = "example"
  #   url = "https://github.com/example/lib"
  #   tag = "v1.0.0"
  # }
]
```

### stratos get

Fetch and manage project dependencies (similar to Go modules).

**Usage:**
```bash
stratos get                    # Fetch all dependencies
stratos get <url>              # Fetch specific dependency
stratos get --update           # Update all dependencies
stratos get --verify           # Verify lock file
```

**Options:**
- `-v, --verbose` - Show detailed fetch information
- `--update` - Update dependencies and regenerate lock file
- `--verify` - Verify lock file matches installed dependencies

**Dependency URL Formats:**
```bash
# GitHub with tag
stratos get github.com/user/repo@v1.0.0

# GitHub with branch
stratos get github.com/user/repo@main

# GitHub with commit hash
stratos get github.com/user/repo@abc123

# Full URL
stratos get https://github.com/user/repo

# Local path
stratos get path:../local-lib
```

**Examples:**
```bash
# Fetch all dependencies from stratos.conf
stratos get

# Fetch specific library
stratos get github.com/stratos-lang/http@v2.1.0

# Fetch with verbose output
stratos get -v

# Update all dependencies
stratos get --update

# Verify dependencies match lock file
stratos get --verify
```

**Dependencies in stratos.conf:**
```hocon
dependencies = [
  {
    name = http
    url = "https://github.com/stratos-lang/http"
    tag = "v2.1.0"
  }
  {
    name = json
    url = "https://github.com/stratos-lang/json"
    branch = main
  }
  {
    name = utils
    url = "../local-utils"
  }
]
```

See [Dependency Management](/guide/dependency-management) for full details.

### stratos test

Run the test files of a project. Every file whose name ends in `_test.st` under the given path (the current directory by default) is run as its own program. A file passes when it exits with status 0 and no assertion of the `testing` module failed.

**Usage:**
```bash
stratos test [path] [options]
```

**Options:**
- `-v, --verbose` - Also show the output of passing files

**Examples:**
```bash
# Run every *_test.st file under the current directory
stratos test

# Run the tests under one directory, showing all output
stratos test tests/ --verbose
```

**Output:**
```
PASS  ./math_test.st
FAIL  ./parser_test.st  (an assertion failed)
      [FAIL] parser > reads numbers
        Expected: 6
        Actual: 5

Test files: 2   passed: 1   failed: 1
```

The exit status is 0 when every file passes and 1 otherwise. See [Testing](/guide/testing) for how to write a test file.

### stratos --help

Display help information.

**Usage:**
```bash
stratos --help
stratos -h
```

### stratos --features

Report what this build supports, one item per line:

```bash
stratos --features
# gui yes
# net yes
```

`gui no` means the binary was built without SDL2: windows and widgets are unavailable, while signals and stores still work. `net no` is shown when `STRATOS_NO_NET=1` is set.

### stratos --version

Display version information.

**Usage:**
```bash
stratos --version
```

## Global Options

These options work with most commands:

| Option | Description |
|--------|-------------|
| `-v, --verbose` | Enable verbose output |
| `-o, --output <file>` | Specify output file |
| `-h, --help` | Show help |

## Environment Variables

| Variable | Description | Default |
|----------|-------------|---------|
| `STRATOS_STD` | Directory that holds the standard library modules (`math/`, `strings/`, ...) | Found relative to the binary and the working directory |
| `STRATOS_CACHE` | Dependency cache directory | `~/.stratos/cache` |
| `STRATOS_NO_NET` | Set to `1` to forbid network access: sockets and name lookups (`net`, `http`), database connections, WebSocket clients and servers, and the DevTools server. A refused call fails with `net.dial is disabled: network access is turned off (STRATOS_NO_NET=1)` | unset |
| `STRATOS_NO_EXEC` | Set to `1` to forbid a program from starting other programs (`os.exec`, `os.execWithOutput`, `os.spawn`, `os.system`, `os.signal`) | unset |
| `STRATOS_INSTALL_DIR` | Installation directory (used by `scripts/install.sh`) | `~/.stratos` |

### Locating the standard library

`use math;` loads `math/init.st` from the standard library directory. The interpreter looks for it in this order: a `std/` directory in the project, `STRATOS_STD`, `<binary dir>/../lib/stratos/std` and `<binary dir>/../share/stratos/std` (where `scripts/install.sh` puts it), the source tree the binary was built in, and `std/` in the working directory and its parents. When only the binary has been copied somewhere, that search fails:

```
[Error] 0:0: Could not find module 'math'. Searched in std directories.
```

Point `STRATOS_STD` at the `std` directory to fix it:

```bash
export STRATOS_STD=/path/to/stratos/std
stratos run hello.st
```

A project's own `src/<module>` and `deps/<module>` directories are searched before `STRATOS_STD`.

## Exit Codes

| Code | Meaning |
|------|---------|
| 0 | Success |
| 1 | Error (compilation, runtime, validation failure, or invalid arguments) |

## Configuration File

The `stratos.conf` file uses HOCON format for project configuration.

**Full Example:**
```hocon
project {
  name = my-project
  version = "1.0.0"
  author = "Your Name"
  type = executable              # or library
  description = "Project description"
}

build {
  entry = src/main.st
  source_dir = src
  output = build/my-project
}

dependencies = [
  {
    name = http
    url = "https://github.com/stratos-lang/http"
    tag = "v2.1.0"
  }
]

exports {
  main = src/init.st           # For libraries
}
```

## Workflow Examples

### Creating and Running a New Project

```bash
# 1. Create project
stratos new hello-world
cd hello-world

# 2. Edit src/main.st
# 3. Run it
stratos run src/main.st

# 4. Build for distribution
stratos build
```

### Adding Dependencies

```bash
# 1. Add to stratos.conf
dependencies = [
  {
    name = http
    url = "https://github.com/stratos-lang/http"
    tag = "v2.1.0"
  }
]

# 2. Fetch dependencies
stratos get

# 3. Use in your code
use http;
```

### Testing and Building

```bash
# Run tests
stratos test

# Build for production
stratos build

# Verify everything
stratos get --verify
```

## Tips and Best Practices

::: tip
**Use lock files**: Always commit `stratos.lock` to version control for reproducible builds across environments.
:::

::: tip
**Verbose output**: Use `-v` flag when debugging build or dependency issues to see detailed information.
:::

::: warning
**Breaking changes**: During development (pre-1.0), some CLI options may change. Check release notes for updates.
:::

## See Also

- [Getting Started Guide](/guide/getting-started)
- [Dependency Management](/guide/dependency-management)
