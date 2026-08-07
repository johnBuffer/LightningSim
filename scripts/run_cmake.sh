#!/usr/bin/env bash
# Run the binary from a CMake build directory.
#
# Usage:
#   scripts/run_cmake.sh
#   scripts/run_cmake.sh Debug
#   scripts/run_cmake.sh Release -- any args...
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_TYPE="${1:-Release}"
shift || true

case "${BUILD_TYPE}" in
  Debug)   BUILD_DIR="${ROOT}/build_debug" ;;
  Release) BUILD_DIR="${ROOT}/build_release" ;;
  *)
    echo "Unknown build type: ${BUILD_TYPE} (use Debug or Release)" >&2
    exit 1
    ;;
esac

BIN="${BUILD_DIR}/bin/lightning"
"${ROOT}/scripts/build_cmake.sh" "${BUILD_TYPE}"

exec "${BIN}" "$@"
