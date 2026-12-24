#!/bin/bash
# Build script for Stratos interpreter with static runtime library
# This script creates a standalone static runtime library, then builds the compiler

echo "Building Stratos interpreter with static runtime..."

# Where the artifacts go: build/ (beside this script) unless STRATOS_BUILD_DIR names
# another directory. Object files go to $BUILD_DIR/obj, which ignores itself for git.
cd "$(dirname "$0")" || exit 1
BUILD_DIR="${STRATOS_BUILD_DIR:-build}"
OBJ_DIR="$BUILD_DIR/obj"

# The GUI needs the SDL2, SDL2_ttf and SDL2_image development files. Without them the
# interpreter is built without the GUI: gui functions then fail when called.
if pkg-config --exists sdl2 SDL2_ttf SDL2_image 2>/dev/null; then
    GUI_CFLAGS="$(pkg-config --cflags sdl2 SDL2_ttf SDL2_image)"
    GUI_LIBS="$(pkg-config --libs sdl2 SDL2_ttf SDL2_image)"
else
    GUI_CFLAGS="-DSTRATOS_NO_GUI"
    GUI_LIBS=""
    echo "Note: SDL2, SDL2_ttf or SDL2_image development files not found (pkg-config): building without GUI support."
fi

# === PHASE 1: Build Static Runtime Library ===
echo ""
echo "Step 1: Building Stratos runtime static library..."
echo "=============================================="

# Create the object directory
mkdir -p "$OBJ_DIR" || exit 1
echo '*' > "$OBJ_DIR/.gitignore"

# Runtime sources to compile
# Note: AsyncRuntime.cpp temporarily excluded due to template compilation issues
RUNTIME_SOURCES=(
    "src/runtime/NativeRegistry.cpp"
    "src/runtime/GarbageCollector.cpp"
    "src/runtime/TypeSystem.cpp"
    "src/runtime/FFI.cpp"
    "src/runtime/WebSocket.cpp"
    "src/runtime/Interpreter.cpp"
    "src/runtime/HttpServer.cpp"
    "src/runtime/gui/SDL2Renderer.cpp"
    "src/runtime/gui/Widget.cpp"
    "src/runtime/gui/App.cpp"
    "src/runtime/gui/GuiNatives.cpp"
    "src/runtime/gui/Animation.cpp"
    "src/runtime/gui/Signals.cpp"
    "src/runtime/gui/Router.cpp"
    "src/runtime/gui/Store.cpp"
)

# Compile each runtime source to object file with -fPIC
RUNTIME_OBJS=""
for src in "${RUNTIME_SOURCES[@]}"; do
    obj_name="$OBJ_DIR/$(basename $src .cpp).o"
    echo "  Compiling $src..."
    g++ -std=c++20 -O2 -fPIC -I include -I libs/sqlite -I/usr/include/postgresql $GUI_CFLAGS -c $src -o $obj_name

    if [ $? -ne 0 ]; then
        echo "[FAILED] Runtime compilation failed: $src"
        exit 1
    fi

    RUNTIME_OBJS="$RUNTIME_OBJS $obj_name"
done

# Compile SQLite separately with -fPIC
echo "  Compiling SQLite..."
gcc -O2 -fPIC -c libs/sqlite/sqlite3.c -o "$OBJ_DIR/sqlite3.o"

if [ $? -ne 0 ]; then
    echo "[FAILED] SQLite compilation failed"
    exit 1
fi

# Create static library archive
echo "  Creating libstratos_runtime.a..."
rm -f "$BUILD_DIR/libstratos_runtime.a"
ar rcs "$BUILD_DIR/libstratos_runtime.a" $RUNTIME_OBJS "$OBJ_DIR/sqlite3.o"

if [ $? -ne 0 ]; then
    echo "[FAILED] Failed to create static library"
    exit 1
fi

# Index the archive for faster linking
ranlib "$BUILD_DIR/libstratos_runtime.a"

echo "[SUCCESS] Runtime library created: $BUILD_DIR/libstratos_runtime.a"
ls -lh "$BUILD_DIR/libstratos_runtime.a"

# === PHASE 2: Build Stratos Compiler Binary ===
echo ""
echo "Step 2: Compiling Stratos compiler..."
echo "=============================================="

# Compile the main Stratos compiler, linking against the runtime library
# Note: AsyncRuntime.cpp excluded due to template compilation issues
g++ -std=c++20 -I include -I libs/sqlite -I/usr/include/postgresql $GUI_CFLAGS \
  src/main.cpp \
  src/lexer/Lexer.cpp \
  src/parser/Parser.cpp \
  src/sema/SemanticAnalyzer.cpp \
  src/codegen/IRGenerator.cpp \
  src/optimizer/Optimizer.cpp \
  src/config/ProjectConfig.cpp \
  src/config/RuntimeLinkConfig.cpp \
  src/config/DependencyManager.cpp \
  src/config/LockFile.cpp \
  src/config/CacheManager.cpp \
  src/formatter/Formatter.cpp \
  src/devtools/Logger.cpp \
  src/devtools/DevToolsServer.cpp \
  src/devtools/MemoryProfiler.cpp \
  src/devtools/DebugEngine.cpp \
  src/devtools/NetworkMonitor.cpp \
  src/devtools/Profiler.cpp \
  src/doc/DocExtractor.cpp \
  src/stui/STUILexer.cpp \
  src/stui/STUIParser.cpp \
  src/stui/STUITranspiler.cpp \
  src/stui/STUIFormatter.cpp \
  src/codegen/WasmCompiler.cpp \
  src/codegen/HTMLGenerator.cpp \
  src/doc/HTMLDocGenerator.cpp \
  src/doc/MarkdownDocGenerator.cpp \
  src/doc/JSONDocGenerator.cpp \
  "$BUILD_DIR/libstratos_runtime.a" \
  -o "$BUILD_DIR/stratos" -lpthread -ldl -lssl -lcrypto -lpq -lmysqlclient -lhiredis \
  $GUI_LIBS

if [ $? -eq 0 ]; then
    echo ""
    echo "=============================================="
    echo "[SUCCESS] Build successful!"
    echo "=============================================="
    echo ""
    echo "Build artifacts:"
    echo "  Compiler:        $BUILD_DIR/stratos"
    echo "  Runtime library: $BUILD_DIR/libstratos_runtime.a"
    echo ""
    ls -lh "$BUILD_DIR/stratos"
    ls -lh "$BUILD_DIR/libstratos_runtime.a"
else
    echo "[FAILED] Build failed"
    exit 1
fi
