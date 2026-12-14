#!/bin/bash
# Quick rebuild script for the Stratos compiler/interpreter.
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

echo "Rebuilding Stratos..."
if (cd "$ROOT/src" && bash build.sh); then
    echo ""
    echo "✓ Build successful: $ROOT/src/build/stratos"
    echo ""
    echo "Run the test suites:"
    echo "  scripts/test-lang.sh                 # language conformance"
    echo "  scripts/test-all.sh --no-rebuild     # examples"
else
    echo ""
    echo "✗ Build failed - check errors above"
    exit 1
fi
