#!/bin/bash
# Stratos Programming Language Installer
# Usage: curl -sSL https://get.stratos-lang.org | sh
#
# Installs <prefix>/bin/stratos and the standard library in <prefix>/lib/stratos/std
# (the binary looks for std there). The prefix is $STRATOS_INSTALL_DIR, default ~/.stratos.
#
#   scripts/install.sh --local     install from this checkout (no download): the binary
#                                  $STRATOS_LOCAL_BINARY (default src/build/stratos) and std/
#   STRATOS_NO_MODIFY_PATH=1       do not add the bin directory to the shell configuration

set -e

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

# Configuration
STRATOS_VERSION="${STRATOS_VERSION:-latest}"
INSTALL_DIR="${STRATOS_INSTALL_DIR:-$HOME/.stratos}"
BIN_DIR="$INSTALL_DIR/bin"
STD_DIR="$INSTALL_DIR/lib/stratos/std"
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]:-$0}")" 2>/dev/null && pwd)"
GITHUB_REPO="Arthur-Kamau/stratos"
BINARY_NAME="stratos"

# Detect OS and architecture
detect_platform() {
    OS="$(uname -s)"
    ARCH="$(uname -m)"

    case "$OS" in
        Linux*)
            PLATFORM="linux"
            ;;
        Darwin*)
            PLATFORM="macos"
            ;;
        MINGW*|MSYS*|CYGWIN*)
            PLATFORM="windows"
            BINARY_NAME="stratos.exe"
            ;;
        *)
            echo -e "${RED}Error: Unsupported operating system: $OS${NC}"
            exit 1
            ;;
    esac

    case "$ARCH" in
        x86_64|amd64)
            ARCH="x86_64"
            ;;
        aarch64|arm64)
            ARCH="aarch64"
            ;;
        armv7l)
            ARCH="armv7"
            ;;
        *)
            echo -e "${RED}Error: Unsupported architecture: $ARCH${NC}"
            exit 1
            ;;
    esac

    echo -e "${BLUE}Detected platform: $PLATFORM-$ARCH${NC}"
}

# Get latest version from GitHub
get_latest_version() {
    if [ "$STRATOS_VERSION" = "latest" ]; then
        echo -e "${BLUE}Fetching latest version...${NC}"
        STRATOS_VERSION=$(curl -sSL https://api.github.com/repos/$GITHUB_REPO/releases/latest | grep '"tag_name":' | sed -E 's/.*"([^"]+)".*/\1/')

        if [ -z "$STRATOS_VERSION" ]; then
            echo -e "${YELLOW}Warning: Could not fetch latest version, using fallback${NC}"
            STRATOS_VERSION="v0.1.0"
        fi
    fi

    echo -e "${GREEN}Installing Stratos $STRATOS_VERSION${NC}"
}

# Download binary
download_binary() {
    local download_url="https://github.com/$GITHUB_REPO/releases/download/$STRATOS_VERSION/stratos-$PLATFORM-$ARCH"
    local temp_file="/tmp/stratos-download-$$"

    echo -e "${BLUE}Downloading from: $download_url${NC}"

    if command -v curl >/dev/null 2>&1; then
        curl -sSL -f "$download_url" -o "$temp_file" || {
            echo -e "${RED}Error: Failed to download binary${NC}"
            echo -e "${YELLOW}Building from source instead...${NC}"
            build_from_source
            return
        }
    elif command -v wget >/dev/null 2>&1; then
        wget -q "$download_url" -O "$temp_file" || {
            echo -e "${RED}Error: Failed to download binary${NC}"
            echo -e "${YELLOW}Building from source instead...${NC}"
            build_from_source
            return
        }
    else
        echo -e "${RED}Error: Neither curl nor wget found${NC}"
        exit 1
    fi

    # Create installation directory
    mkdir -p "$BIN_DIR"

    # Move binary to installation directory
    mv "$temp_file" "$BIN_DIR/$BINARY_NAME"
    chmod +x "$BIN_DIR/$BINARY_NAME"

    echo -e "${GREEN}✓ Binary installed to $BIN_DIR/$BINARY_NAME${NC}"

    download_std
}

# Copy the standard library from a source tree ($1 holds std/) to $STD_DIR
install_std() {
    local source_root="$1"
    if [ ! -d "$source_root/std" ]; then
        echo -e "${RED}Error: no std directory in $source_root${NC}"
        exit 1
    fi
    rm -rf "$STD_DIR"
    mkdir -p "$STD_DIR"
    cp -R "$source_root/std/." "$STD_DIR/"
    echo -e "${GREEN}✓ Standard library installed to $STD_DIR${NC}"
}

# Fetch the standard library that belongs to the downloaded binary
download_std() {
    local archive_url="https://github.com/$GITHUB_REPO/archive/refs/tags/$STRATOS_VERSION.tar.gz"
    local work_dir
    work_dir="$(mktemp -d)"
    echo -e "${BLUE}Downloading the standard library from: $archive_url${NC}"
    if command -v curl >/dev/null 2>&1; then
        curl -sSL -f "$archive_url" -o "$work_dir/source.tar.gz"
    else
        wget -q "$archive_url" -O "$work_dir/source.tar.gz"
    fi || {
        rm -rf "$work_dir"
        echo -e "${RED}Error: Failed to download the standard library${NC}"
        echo -e "${YELLOW}Without it 'use math;' and the other std modules cannot be found.${NC}"
        echo -e "${YELLOW}Copy std/ from the repository to $STD_DIR, or set STRATOS_STD.${NC}"
        exit 1
    }
    tar -xzf "$work_dir/source.tar.gz" -C "$work_dir"
    local source_root
    source_root="$(find "$work_dir" -mindepth 1 -maxdepth 1 -type d | head -n 1)"
    install_std "$source_root"
    rm -rf "$work_dir"
}

# Install the binary and std of the checkout this script is in
install_local() {
    local repo_root
    repo_root="$(cd "$SCRIPT_DIR/.." && pwd)"
    local binary="${STRATOS_LOCAL_BINARY:-$repo_root/src/build/$BINARY_NAME}"
    if [ ! -x "$binary" ]; then
        echo -e "${RED}Error: no binary at $binary${NC}"
        echo -e "${YELLOW}Build it first (cd src && bash build.sh) or set STRATOS_LOCAL_BINARY.${NC}"
        exit 1
    fi
    mkdir -p "$BIN_DIR"
    cp "$binary" "$BIN_DIR/$BINARY_NAME"
    chmod +x "$BIN_DIR/$BINARY_NAME"
    echo -e "${GREEN}✓ Binary installed to $BIN_DIR/$BINARY_NAME${NC}"
    install_std "$repo_root"
}

# Build from source (fallback)
build_from_source() {
    echo -e "${BLUE}Building Stratos from source...${NC}"

    # Check for required tools
    if ! command -v git >/dev/null 2>&1; then
        echo -e "${RED}Error: git is required to build from source${NC}"
        exit 1
    fi

    if ! command -v g++ >/dev/null 2>&1; then
        echo -e "${RED}Error: g++ is required to build from source${NC}"
        echo -e "${YELLOW}Install build tools:${NC}"
        echo -e "  Ubuntu/Debian: sudo apt-get install build-essential"
        echo -e "  macOS: xcode-select --install"
        exit 1
    fi

    # Clone repository
    local repo_dir="/tmp/stratos-build-$$"
    echo -e "${BLUE}Cloning repository...${NC}"
    git clone --depth 1 https://github.com/$GITHUB_REPO.git "$repo_dir" || {
        echo -e "${RED}Error: Failed to clone repository${NC}"
        exit 1
    }

    # Build
    cd "$repo_dir/src"
    echo -e "${BLUE}Building...${NC}"
    bash build.sh || {
        echo -e "${RED}Error: Build failed${NC}"
        exit 1
    }

    # Install
    mkdir -p "$BIN_DIR"
    cp build/stratos "$BIN_DIR/$BINARY_NAME"
    chmod +x "$BIN_DIR/$BINARY_NAME"
    install_std "$repo_dir"

    # Cleanup
    cd /
    rm -rf "$repo_dir"

    echo -e "${GREEN}✓ Built and installed from source${NC}"
}

# Setup PATH
setup_path() {
    if [ "${STRATOS_NO_MODIFY_PATH:-0}" = "1" ]; then
        echo -e "${YELLOW}PATH not changed (STRATOS_NO_MODIFY_PATH=1). Add $BIN_DIR to it yourself.${NC}"
        return
    fi
    local shell_rc=""
    local shell_name="$(basename "$SHELL")"

    case "$shell_name" in
        bash)
            shell_rc="$HOME/.bashrc"
            ;;
        zsh)
            shell_rc="$HOME/.zshrc"
            ;;
        fish)
            shell_rc="$HOME/.config/fish/config.fish"
            ;;
        *)
            shell_rc="$HOME/.profile"
            ;;
    esac

    # Check if already in PATH
    if echo "$PATH" | grep -q "$BIN_DIR"; then
        echo -e "${GREEN}✓ $BIN_DIR already in PATH${NC}"
        return
    fi

    # Add to shell rc file
    if [ -f "$shell_rc" ]; then
        echo "" >> "$shell_rc"
        echo "# Stratos" >> "$shell_rc"
        echo "export PATH=\"$BIN_DIR:\$PATH\"" >> "$shell_rc"
        echo -e "${GREEN}✓ Added $BIN_DIR to PATH in $shell_rc${NC}"
        echo -e "${YELLOW}Run: source $shell_rc (or restart your terminal)${NC}"
    else
        echo -e "${YELLOW}Warning: Could not find shell config file${NC}"
        echo -e "${YELLOW}Add this to your shell config:${NC}"
        echo -e "  export PATH=\"$BIN_DIR:\$PATH\""
    fi
}

# Verify installation
verify_installation() {
    if [ -x "$BIN_DIR/$BINARY_NAME" ] && [ -d "$STD_DIR" ]; then
        echo ""
        echo -e "${GREEN}✓ Stratos installed successfully!${NC}"
        echo ""
        echo -e "${BLUE}Installation location:${NC} $BIN_DIR/$BINARY_NAME"
        echo -e "${BLUE}Standard library:${NC} $STD_DIR"

        # Try to run and show version
        if echo "$PATH" | grep -q "$BIN_DIR"; then
            echo ""
            "$BIN_DIR/$BINARY_NAME" --version 2>/dev/null || echo -e "${BLUE}Version:${NC} $STRATOS_VERSION"
        fi

        echo ""
        echo -e "${BLUE}Next steps:${NC}"
        echo "  1. Restart your terminal or run: source ~/.bashrc (or your shell config)"
        echo "  2. Verify: stratos --version"
        echo "  3. Get started: stratos new my-project"
        echo ""
        echo -e "${BLUE}Documentation:${NC} https://stratos-lang.org/docs"
        echo -e "${BLUE}Examples:${NC} https://github.com/$GITHUB_REPO/tree/master/examples"
        echo ""
    else
        echo -e "${RED}Error: Installation verification failed${NC}"
        exit 1
    fi
}

# Cleanup on error
cleanup() {
    if [ $? -ne 0 ]; then
        echo -e "${RED}Installation failed!${NC}"
        echo -e "${YELLOW}Please report issues at: https://github.com/$GITHUB_REPO/issues${NC}"
    fi
}

trap cleanup EXIT

# Main installation flow
main() {
    echo ""
    echo -e "${BLUE}========================================${NC}"
    echo -e "${BLUE}  Stratos Language Installer${NC}"
    echo -e "${BLUE}========================================${NC}"
    echo ""

    detect_platform
    if [ "${1:-}" = "--local" ]; then
        install_local
    else
        get_latest_version
        download_binary
    fi
    setup_path
    verify_installation
}

# Run main function
main "$@"
