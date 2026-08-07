#!/usr/bin/env bash
# Configure and build with CMake.
#
# Usage:
#   scripts/build_cmake.sh           # Release → build/
#   scripts/build_cmake.sh Debug     # Debug   → build_debug/
#   scripts/build_cmake.sh Release -j8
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

cmake -S "${ROOT}" -B "${BUILD_DIR}" -DCMAKE_BUILD_TYPE="${BUILD_TYPE}"
cmake --build "${BUILD_DIR}" -j "$@"
