#!/usr/bin/env bash
#
# Runs clang-tidy with --experimental-custom-checks, which enables the query-based custom checks
# defined under CustomChecks in .clang-tidy.
# The clang-tidy executable can be set via CLANG_TIDY_BIN (default: clang-tidy on PATH).

exec "${CLANG_TIDY_BIN:-clang-tidy}" --experimental-custom-checks "$@"
