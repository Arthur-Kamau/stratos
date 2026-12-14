# Contributing to Stratos

Thank you for your interest in contributing to Stratos! This guide will help you get started with development.

## Table of Contents

- [Development Setup](#development-setup)
- [Building from Source](#building-from-source)
- [Making the Binary Globally Available](#making-the-binary-globally-available)
- [Running Tests](#running-tests)
- [Git Hooks](#git-hooks)
- [Making Changes](#making-changes)
- [Submitting Changes](#submitting-changes)
- [Code Style](#code-style)
- [Project Structure](#project-structure)

## Development Setup

### Prerequisites

Make sure you have the following installed:

- **C++20 compiler** (g++ 10+ or clang 12+)
- **CMake** 3.20 or later (only for the CMake build; `build.sh` calls `g++` directly)
- **System libraries**: OpenSSL, PostgreSQL client, MySQL client, hiredis, SDL2 (with SDL2_ttf and SDL2_image)
- **Git**

#### Ubuntu/Debian

```bash
sudo apt-get update
sudo apt-get install build-essential cmake g++ git \
    libssl-dev libpq-dev libmysqlclient-dev libhiredis-dev \
    libsdl2-dev libsdl2-ttf-dev libsdl2-image-dev
```

#### macOS

```bash
brew install cmake openssl libpq mysql-client hiredis sdl2 sdl2_ttf sdl2_image
# Xcode command line tools
xcode-select --install
```

### Clone the Repository

```bash
git clone https://github.com/Arthur-Kamau/stratos.git
cd stratos
```

## Building from Source

### Build the Interpreter/Compiler

```bash
cd src
bash build.sh
```

This creates the `stratos` binary at `src/build/stratos`.

### Verify the Build

```bash
./src/build/stratos --version
```

You should see output like:
```
Stratos Interpreter v0.3.0-dev
Tree-walking Interpreter
Built: Dec 28 2025 17:57:24
```

## Making the Binary Globally Available

During development, you'll want to use the `stratos` command from anywhere without typing the full path `./src/build/stratos` every time.

### Recommended: Create a Symlink

This approach ensures you always use the latest build automatically:

```bash
# Create ~/bin directory if it doesn't exist
mkdir -p ~/bin

# Create a symlink to the build directory
ln -sf "$(pwd)/src/build/stratos" ~/bin/stratos
```

### Add ~/bin to PATH

Add this to your shell configuration file (`~/.bashrc`, `~/.zshrc`, or `~/.profile`):

```bash
export PATH="$HOME/bin:$PATH"
```

Then reload your shell:

```bash
source ~/.bashrc  # or ~/.zshrc
```

### Verify Global Access

```bash
# Should show: /home/yourusername/bin/stratos
which stratos

# Should work from any directory
stratos --version
```

### Benefits of This Approach

- **Automatic updates**: Every time you rebuild, the global `stratos` command uses the new binary
- **No reinstall needed**: Just run `bash build.sh` and the changes are live
- **Easy cleanup**: Just `rm ~/bin/stratos` to remove
- **Non-invasive**: Doesn't interfere with system-wide installations

### After Rebuilding

Whenever you make changes and rebuild:

```bash
cd src
bash build.sh

# The new binary is immediately available globally:
stratos --version  # Shows the newly built version
```

## Running Tests

### Automated Test Suite

We have an automated test suite that runs all sample projects:

```bash
# From project root
bash scripts/test-all.sh
```

### Test Options

```bash
# Verbose output
scripts/test-all.sh -v

# Skip rebuild (faster when binary hasn't changed)
scripts/test-all.sh --no-rebuild

# Run specific example
scripts/test-all.sh --test hello-world

# Stop on first failure
scripts/test-all.sh --stop-on-fail

# Language conformance suite (tests/lang/), optionally with the formatter round-trip check
scripts/test-lang.sh
scripts/test-lang.sh --fmt
```

### Running Individual Tests

```bash
# Run a specific project
stratos run examples/hello-world/src/main.st

# Run with verbose output
stratos run examples/dependency-test/src/main.st -v
```

### Quick Validation with Check Command

For faster feedback during development, use the `check` command which validates syntax and semantics without code generation:

```bash
# Check single file (5x faster than compile)
stratos check src/main.st

# Check with verbose output
stratos check src/main.st -v

# Check all files in a directory
stratos check src/

# Check entire project
stratos check .
```

This is useful for:
- Quick syntax validation during editing
- Pre-commit hooks
- IDE integration
- CI/CD pipelines (faster than full compilation)

### Formatting Code with Fmt Command

Format your code according to Stratos style guidelines using the `fmt` command:

```bash
# Check if file is formatted
stratos fmt src/main.st --check

# Format file in-place
stratos fmt src/main.st -w

# Format all files in directory
stratos fmt src/ -w

# Print formatted code to stdout
stratos fmt src/main.st
```

**Style Guidelines:**
- 4 spaces for indentation (no tabs)
- Opening braces on same line
- Space after keywords (if, while, for, fn, class)
- Space around operators (=, +, -, *, /, ==, !=, etc.)
- Blank line between top-level declarations

**Pre-commit Hook:**
Add this to `.git/hooks/pre-commit` to auto-format before committing:
```bash
#!/bin/bash
stratos fmt . --check || {
    echo "Code is not formatted. Run: stratos fmt . -w"
    exit 1
}
```

### Creating New Tests

To add a new test:

1. Create a project in `examples/`:
   ```bash
   mkdir -p examples/my-test/src
   ```

2. Create `examples/my-test/stratos.conf`:
   ```hocon
   project {
     name = my-test
     version = "1.0.0"
     type = executable
   }

   build {
     entry = src/main.st
   }
   ```

3. Add your test code in `examples/my-test/src/main.st`

4. Add a line for it to `examples/SUITE.txt` (the suite fails on unlisted examples):
   ```
   my-test    pass
   ```

For a language feature or bug fix, add a conformance case instead: a small program
`tests/lang/<area>/<name>.st` with its exact output in `<name>.expected` (or, for a program
that must be rejected, text from the error in `<name>.error`). Run it with
`scripts/test-lang.sh <name>`.

## Git Hooks

### Pre-commit Hook

We have a pre-commit hook that automatically runs tests before allowing commits. This helps maintain code quality.

#### Automatic Setup

The pre-commit hook is already set up at `.git/hooks/pre-commit`. It runs automatically when you commit.

#### How it Works

```bash
git add .
git commit -m "Your message"

# Tests run automatically:
# - If tests pass: commit proceeds
# - If tests fail: commit is aborted
```

#### Bypassing the Hook (Not Recommended)

Only in emergencies:

```bash
git commit --no-verify -m "Emergency fix"
```

#### Hook Features

- Runs all tests before commit
- Uses `--no-rebuild` for speed (only builds if needed)
- Color-coded output
- Clear error messages if tests fail

## Making Changes

### Development Workflow

1. **Create a feature branch**:
   ```bash
   git checkout -b feature/your-feature-name
   ```

2. **Make your changes**:
   - Edit code in `src/src/` or `src/include/`
   - Add tests if needed

3. **Build and test**:
   ```bash
   cd src
   bash build.sh
   cd ../..
   bash scripts/test-all.sh
   ```

4. **Commit your changes**:
   ```bash
   git add .
   git commit -m "Brief description of changes"
   # Tests run automatically via pre-commit hook
   ```

5. **Push to your fork**:
   ```bash
   git push origin feature/your-feature-name
   ```

### Common Development Tasks

#### Adding a New Feature

1. Plan the feature (update documentation if needed)
2. Implement in appropriate source files
3. Add test cases in `examples/`
4. Run tests to verify
5. Commit changes

#### Fixing a Bug

1. Create a test that reproduces the bug
2. Fix the bug in source code
3. Verify the test now passes
4. Run full test suite
5. Commit both the fix and the test

#### Updating the Lexer/Parser

Files to modify:
- Lexer: `src/src/lexer/Lexer.cpp`
- Parser: `src/src/parser/Parser.cpp`
- AST: `src/include/stratos/AST.h`

#### Updating the Interpreter

Files to modify:
- Interpreter: `src/src/runtime/Interpreter.cpp`
- Native functions: `src/src/runtime/NativeRegistry.cpp`

## Submitting Changes

### Pull Request Guidelines

1. **Ensure all tests pass**: Run `bash scripts/test-all.sh` before submitting
2. **Write clear commit messages**:
   - First line: Brief summary (50 chars or less)
   - Blank line
   - Detailed explanation if needed

   Example:
   ```
   Add support for string escape sequences

   - Modified Lexer to process \n, \t, \r, \\, \", \0
   - Added test_escape_sequences sample project
   - All existing tests still pass
   ```

3. **Update documentation**: If you add features, update relevant docs
4. **Keep PRs focused**: One feature/fix per PR when possible
5. **Reference issues**: Mention related issues with `Fixes #123`

### PR Checklist

- [ ] Code builds successfully
- [ ] All tests pass (`bash scripts/test-all.sh`)
- [ ] New features have tests
- [ ] Documentation updated if needed
- [ ] Commit messages are clear
- [ ] No unrelated changes included

## Code Style

### C++ Code Style

- **Indentation**: 4 spaces (no tabs)
- **Naming**:
  - Classes/Structs: `PascalCase`
  - Functions/Methods: `camelCase`
  - Variables: `camelCase`
  - Constants: `UPPER_SNAKE_CASE`
  - Private members: prefix with `m_` (optional)

- **Braces**: Opening brace on same line
  ```cpp
  if (condition) {
      // code
  }
  ```

- **Pointers/References**: Attach to type
  ```cpp
  int* ptr;
  const std::string& str;
  ```

### Stratos Language Style

For sample code and tests:

- **Indentation**: 4 spaces
- **Naming**: Follow language conventions
- **Comments**: Use `//` for single line, avoid excessive comments

## Project Structure

```
stratos/
├── src/                      # C++ interpreter/compiler
│   ├── include/stratos/      # Header files
│   │   ├── AST.h             # Abstract Syntax Tree definitions
│   │   ├── Lexer.h           # Lexer interface
│   │   ├── Parser.h          # Parser interface
│   │   ├── Interpreter.h     # Interpreter interface
│   │   └── ...
│   ├── src/                  # Source files
│   │   ├── lexer/            # Lexer implementation
│   │   ├── parser/           # Parser implementation
│   │   ├── runtime/          # Interpreter runtime
│   │   └── main.cpp          # Entry point
│   ├── build/                # Build output (gitignored)
│   └── build.sh              # Build script
├── examples/                 # Example projects and tests
│   ├── hello-world/
│   ├── dependency-test/
│   ├── oop-demo/
│   └── ...
├── docs/                     # Documentation
├── tooling/vscode/           # VS Code extension
├── scripts/test-all.sh       # Automated test runner
├── scripts/install.sh        # Installation script
└── .git/hooks/pre-commit     # Git hooks

Key Files:
├── README.md                 # Project overview
├── CONTRIBUTING.md           # This file
├── docs/user/installation.md # Installation system docs
├── docs/developer/testing.md # Testing strategy
└── docs/developer/git-hooks.md # Git hooks documentation
```

### Important Directories

- **src/src/**: All C++ source code
- **src/include/stratos/**: All header files
- **examples/**: Example programs and test cases
- **docs/**: User-facing documentation

## Getting Help

If you need help or have questions:

- **Documentation**: Check `docs/` directory
- **Issues**: Search existing issues on GitHub
- **Discussions**: Start a discussion on GitHub
- **Discord**: Join our Discord server (if available)

## Common Issues

### Build Fails

```bash
# Clean build and try again
cd src
rm -rf build/
bash build.sh
```

### Tests Fail After Changes

1. Check if your changes broke existing functionality
2. Run specific test to isolate: `bash scripts/test-all.sh --test <name>`
3. Run with verbose: `bash scripts/test-all.sh -v`
4. Check test output for error messages

### Symlink Not Working

```bash
# Verify symlink exists
ls -lh ~/bin/stratos

# Recreate if needed
rm ~/bin/stratos
ln -sf "$(pwd)/src/build/stratos" ~/bin/stratos

# Ensure ~/bin is in PATH
echo $PATH | grep "$HOME/bin"
```

### Pre-commit Hook Doesn't Run

```bash
# Ensure hook is executable
chmod +x .git/hooks/pre-commit

# Verify hook exists
ls -lh .git/hooks/pre-commit
```

## License

By contributing to Stratos, you agree that your contributions will be licensed under the same license as the project (Apache License 2.0 / MIT, depending on the submodule).

## Code of Conduct

- Be respectful and constructive
- Welcome newcomers
- Focus on what's best for the project
- Show empathy towards other contributors

## Questions?

Feel free to open an issue on GitHub if you have questions about contributing!

---

Thank you for contributing to Stratos!
