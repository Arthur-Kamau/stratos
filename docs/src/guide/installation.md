# Installation

Install Stratos on your system and set up your development environment.

## System Requirements

- **Operating System**: Linux, macOS, or Windows (WSL recommended)
- **Memory**: 512 MB RAM minimum, 2 GB recommended
- **Disk Space**: 100 MB for installation

## Quick Installation

### Linux and macOS

The fastest way to install Stratos:

```bash
curl -sSL https://get.stratos-lang.org | sh
```

This script will:
1. Auto-detect your operating system and architecture
2. Download the latest Stratos release from GitHub
3. Fall back to building from source if binary not available
4. Install the binary to `~/.stratos/bin` and the standard library to `~/.stratos/lib/stratos/std` (the prefix is customizable via `STRATOS_INSTALL_DIR`)
5. Add the binary to your PATH automatically (set `STRATOS_NO_MODIFY_PATH=1` to skip this)
6. Verify the installation

### Windows (WSL)

On Windows, we recommend using Windows Subsystem for Linux (WSL):

1. Install WSL2
2. Open your WSL terminal
3. Run the Linux installation command:

```bash
curl -sSL https://get.stratos-lang.org | sh
```

### Custom Installation Directory

To install to a custom location:

```bash
curl -sSL https://get.stratos-lang.org | STRATOS_INSTALL_DIR=/opt/stratos sh
```

### Install Specific Version

To install a specific version:

```bash
curl -sSL https://get.stratos-lang.org | STRATOS_VERSION=v0.1.0 sh
```

## Manual Installation

### Download

Visit the [releases page](https://github.com/Arthur-Kamau/stratos/releases) and download the appropriate binary for your system:

- `stratos-linux-x86_64` - Linux (64-bit)
- `stratos-macos-x86_64` - macOS (Intel)
- `stratos-macos-aarch64` - macOS (Apple Silicon)

Or download the compressed archives:
- `stratos-linux-x86_64.tar.gz`
- `stratos-macos-x86_64.tar.gz`
- `stratos-macos-aarch64.tar.gz`

### Extract

```bash
tar -xzf stratos-*.tar.gz
cd stratos
```

### Install

```bash
sudo mv stratos /usr/local/bin/
sudo chmod +x /usr/local/bin/stratos
```

The binary also needs the standard library (the `std/` directory of the repository). It looks for it at `../lib/stratos/std` and `../share/stratos/std` relative to its own directory, so for `/usr/local/bin/stratos` copy it to `/usr/local/lib/stratos/std`. Alternatively set `STRATOS_STD` to wherever you keep it.

Or install to a custom location:

```bash
mkdir -p ~/bin
mv stratos ~/bin/
export PATH="$HOME/bin:$PATH"
```

Add the export line to your shell profile (`~/.bashrc`, `~/.zshrc`, etc.) to make it permanent.

## Verify Installation

Check that Stratos is installed correctly:

```bash
stratos --version
```

You should see output like:

```
Stratos Interpreter v0.3.0-dev
Tree-walking Interpreter
Built: Mar 16 2026 11:47:17
```

## Building from Source

### Prerequisites

- C++20 compiler (g++ 10+ or clang 12+)
- CMake 3.20 or later (only for the CMake build)
- System libraries: OpenSSL, PostgreSQL client, MySQL client, hiredis
- Optional: SDL2 with SDL2_ttf and SDL2_image, for the GUI. When they are missing, `build.sh` and the CMake build print a note and build without GUI support. `stratos --features` shows what a binary was built with (`gui yes` or `gui no`).
- Git

### Clone and Build

```bash
git clone https://github.com/Arthur-Kamau/stratos.git
cd stratos/src
bash build.sh
```

### Install

From the repository root, install the binary you just built together with the standard library:

```bash
scripts/install.sh --local                              # into ~/.stratos
STRATOS_INSTALL_DIR=/opt/stratos scripts/install.sh --local
```

This puts the binary in `<prefix>/bin/stratos` and the standard library in `<prefix>/lib/stratos/std`, where the binary finds it.

## IDE Support

### Visual Studio Code

Install the Stratos extension from the VSCode marketplace:

```bash
code --install-extension stratos-lang.stratos
```

Features:
- Syntax highlighting
- Code completion
- Error checking
- Formatting

### Vim/Neovim

Install the Vim plugin:

```bash
git clone https://github.com/stratos-lang/vim-stratos.git ~/.vim/pack/plugins/start/vim-stratos
```

## Environment Variables

Configure Stratos with environment variables:

| Variable | Description | Default |
|----------|-------------|---------|
| `STRATOS_INSTALL_DIR` | Installation directory (install script) | `~/.stratos` |
| `STRATOS_VERSION` | Version to install (install script) | `latest` |
| `STRATOS_CACHE` | Dependency cache | `~/.stratos/cache` |
| `STRATOS_STD` | Directory holding the standard library (`std/`) | Found relative to the binary and the working directory |

Example:

```bash
export STRATOS_INSTALL_DIR=/opt/stratos
export STRATOS_CACHE=~/.cache/stratos
export STRATOS_STD=/opt/stratos/std
```

## Updating

### Using the Installer

Re-run the installation script to get the latest version:

```bash
curl -sSL https://get.stratos-lang.org | sh
```

### Manual Update

1. Download the latest release
2. Replace the old binary:

```bash
sudo mv stratos /usr/local/bin/stratos
```

## Uninstallation

### Standard Installation

If you used the install script (installs to `~/.stratos`):

```bash
rm -rf ~/.stratos
# Remove PATH entry from your shell config (~/.bashrc, ~/.zshrc, etc.)
```

If you installed to `/usr/local`:

```bash
sudo rm /usr/local/bin/stratos
rm -rf ~/.stratos
```

### Custom Installation

Remove the Stratos binary from wherever you installed it:

```bash
rm ~/bin/stratos
rm -rf ~/.stratos
```

## Troubleshooting

### Could Not Find Module

If a program that uses a standard module (`use math;`) stops with

```
[Error] 0:0: Could not find module 'math'. Searched in std directories.
```

the interpreter cannot find the standard library. This happens when only the binary was copied somewhere. Put the repository's `std/` directory at `<binary dir>/../lib/stratos/std` (the install script does this), or name its location in `STRATOS_STD`:

```bash
export STRATOS_STD=/path/to/stratos/std
```

Add the line to your shell profile to make it permanent.

### Command Not Found

If you get "command not found" after installation:

1. Check if the binary is in your PATH:

```bash
echo $PATH
which stratos
```

2. Add the installation directory to your PATH:

```bash
export PATH="/usr/local/bin:$PATH"
```

3. Reload your shell:

```bash
source ~/.bashrc  # or ~/.zshrc
```

### Permission Denied

If you get permission errors when running Stratos:

```bash
chmod +x ~/.stratos/bin/stratos
```

Or if you manually installed to `/usr/local`:

```bash
sudo chmod +x /usr/local/bin/stratos
```

Note: The installation script installs to `~/.stratos` by default and does not require sudo.

### Build Errors

When building from source, ensure you have all dependencies:

```bash
# Ubuntu/Debian
sudo apt-get install build-essential cmake libssl-dev libpq-dev libmysqlclient-dev libhiredis-dev libsdl2-dev libsdl2-ttf-dev libsdl2-image-dev

# macOS
brew install cmake openssl libpq mysql-client hiredis sdl2 sdl2_ttf sdl2_image
```

## Next Steps

- [Getting Started](/guide/getting-started) - Create your first program
- [Language Basics](/guide/basics) - Learn the fundamentals
- [CLI Reference](/reference/cli) - Command-line tools

::: tip
After installation, try running `stratos --help` to see all available commands.
:::
