#!/usr/bin/env bash
# Runs the examples suite. The runner and its options live in scripts/test-all.sh;
# the expected status of each example is recorded in examples/SUITE.txt.
# Usage: ./run-all-examples.sh [options]   (see scripts/test-all.sh --help)
exec "$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)/scripts/test-all.sh" "$@"
