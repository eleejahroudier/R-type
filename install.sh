#!/usr/bin/env bash
set -euo pipefail

# Simple helper to configure and build with CMake
# Usage examples:
#   ./install.sh                            # default Release, build all targets
#   ./install.sh -c Debug -t r-type_server  # build only server in Debug
#   ./install.sh -g "Unix Makefiles"        # choose generator (Ninja, Unix Makefiles, ...)
#   ./install.sh --install dist             # also run cmake --install into ./dist

SCRIPT_DIR="$(cd -- "$(dirname "${BASH_SOURCE[0]}")" >/dev/null 2>&1 && pwd)"
ROOT_DIR="${SCRIPT_DIR}"

CONFIG="Release"
BUILD_DIR="build"
GENERATOR=""
TARGET=""
INSTALL_PREFIX=""

if command -v nproc >/dev/null 2>&1; then
    JOBS_DEFAULT="$(nproc)"
elif command -v sysctl >/dev/null 2>&1; then
    JOBS_DEFAULT="$(sysctl -n hw.ncpu || echo 4)"
else
    JOBS_DEFAULT=4
fi
JOBS="${JOBS_DEFAULT}"

print_help() {
  cat <<EOF
install.sh - configure and build the project

Options:
    -c, --config <type>     Build type (Release/Debug/RelWithDebInfo). Default: ${CONFIG}
    -B, --build-dir <dir>   Build directory (created if missing). Default: ${BUILD_DIR}
    -g, --generator <name>  CMake generator (e.g., Ninja, "Unix Makefiles").
    -t, --target <name>     Specific target to build (otherwise builds all).
    -j, --jobs <n>          Parallel build jobs. Default: ${JOBS_DEFAULT}
        --install <prefix>  Also run "cmake --install" into <prefix>.
    -h, --help              Show this help.

Examples:
    ./install.sh
    ./install.sh -c Debug -t r-type_server
    ./install.sh -g Ninja -B out/build --install out/dist
EOF
}

while [[ $# -gt 0 ]]; do
    case "$1" in
        -c|--config)
        CONFIG="${2:-}"; shift 2 ;;
        -B|--build-dir)
        BUILD_DIR="${2:-}"; shift 2 ;;
        -g|--generator)
        GENERATOR="${2:-}"; shift 2 ;;
        -t|--target)
        TARGET="${2:-}"; shift 2 ;;
        -j|--jobs)
        JOBS="${2:-}"; shift 2 ;;
        --install)
        INSTALL_PREFIX="${2:-}"; shift 2 ;;
        -h|--help)
        print_help; exit 0 ;;
        *)
        echo -e "\033[1;31m[ERROR]\033[0m Unknown option: $1" >&2
        echo "Try: ./install.sh --help" >&2
        exit 1 ;;
    esac
done

# Determine a sensible default/fallback generator
if [[ -n "${GENERATOR}" ]]; then
    if [[ "${GENERATOR}" == "Ninja" ]] && ! command -v ninja >/dev/null 2>&1; then
        echo -e "\033[1;33m[WARN]\033[0m Ninja generator requested but 'ninja' not found. Falling back to 'Unix Makefiles'."
        GENERATOR="Unix Makefiles"
    fi
else
    if command -v ninja >/dev/null 2>&1; then
        GENERATOR="Ninja"
    elif command -v make >/dev/null 2>&1; then
        GENERATOR="Unix Makefiles"
    else
        GENERATOR=""
    fi
fi

# Resolve absolute build dir
if [[ "${BUILD_DIR}" = /* ]]; then
    BUILD_ABS="${BUILD_DIR}"
else
    BUILD_ABS="${ROOT_DIR}/${BUILD_DIR}"
fi

echo -e "\033[1;34m[INFO]\033[0m Configure: ${CONFIG}"
cmd=(cmake -S "${ROOT_DIR}" -B "${BUILD_ABS}" -DCMAKE_BUILD_TYPE="${CONFIG}")
if [[ -n "${GENERATOR}" ]]; then
    cmd+=( -G "${GENERATOR}" )
fi
echo "+ ${cmd[*]}"
"${cmd[@]}"

echo -e "\033[1;34m[INFO]\033[0m Build (jobs=${JOBS})"
build_cmd=(cmake --build "${BUILD_ABS}" -j "${JOBS}")
if [[ -n "${TARGET}" ]]; then
    build_cmd+=( --target "${TARGET}" )
fi
echo "+ ${build_cmd[*]}"
"${build_cmd[@]}"

if [[ -n "${INSTALL_PREFIX}" ]]; then
    echo -e "\033[1;34m[INFO]\033[0m Install to: ${INSTALL_PREFIX}"
    cmake --install "${BUILD_ABS}" --prefix "${INSTALL_PREFIX}"
fi

echo -e "\033[1;34m[INFO]\033[0m Done. Build directory: ${BUILD_ABS}"
