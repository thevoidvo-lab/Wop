#!/usr/bin/env bash
set -euo pipefail

# Build script for SkyLyrics mod (Linux/macOS)
# Usage: ./scripts/package.sh [arm64-v8a|armeabi-v7a|all] [build_dir] [android_platform] [generator]

ABI="${1:-arm64-v8a}"
BUILD_ROOT="${2:-build}"
ANDROID_PLATFORM="${3:-android-28}"
GENERATOR="${4:-Ninja}"

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "${SCRIPT_DIR}/.." && pwd)"

# Colors
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

log_info() { echo -e "${GREEN}[INFO]${NC} $*"; }
log_warn() { echo -e "${YELLOW}[WARN]${NC} $*"; }
log_error() { echo -e "${RED}[ERROR]${NC} $*"; }

resolve_ndk_home() {
    if [[ -n "${NDK_HOME:-}" && -d "${NDK_HOME}" ]]; then
        echo "${NDK_HOME}"
        return 0
    fi

    if [[ -n "${ANDROID_HOME:-}" ]]; then
        local preferred_ndk="${ANDROID_HOME}/ndk/28.2.13676358"
        if [[ -d "${preferred_ndk}" ]]; then
            echo "${preferred_ndk}"
            return 0
        fi

        local ndk_root="${ANDROID_HOME}/ndk"
        if [[ -d "${ndk_root}" ]]; then
            local latest_ndk=$(ls -1d "${ndk_root}"/*/ 2>/dev/null | sort -V | tail -1)
            if [[ -n "${latest_ndk}" && -d "${latest_ndk}" ]]; then
                echo "${latest_ndk%/}"
                return 0
            fi
        fi
    fi

    if [[ -n "${ANDROID_NDK_HOME:-}" && -d "${ANDROID_NDK_HOME}" ]]; then
        echo "${ANDROID_NDK_HOME}"
        return 0
    fi

    log_error "Android NDK not found. Set ANDROID_NDK_HOME or ANDROID_HOME."
    exit 1
}

generate_config() {
    local config_build_dir="${REPO_ROOT}/${BUILD_ROOT}-config"

    log_info "Generating config files..."
    cmake -S "${REPO_ROOT}" -B "${config_build_dir}" -G "${GENERATOR}" > /dev/null
    cmake --build "${config_build_dir}" --target levi_generate_config > /dev/null

    echo "$(realpath "${config_build_dir}/generated-config")"
}

build_mod() {
    local target_abi="$1"
    local ndk_home=$(resolve_ndk_home)
    local toolchain="${ndk_home}/build/cmake/android.toolchain.cmake"
    local build_dir="${REPO_ROOT}/${BUILD_ROOT}-${target_abi}"
    local generated_config_dir=$(generate_config)

    log_info "Building for ${target_abi}..."
    log_info "NDK: ${ndk_home}"
    log_info "Toolchain: ${toolchain}"
    log_info "Config dir: ${generated_config_dir}"

    cmake -S "${REPO_ROOT}" -B "${build_dir}" -G "${GENERATOR}" \
        -DCMAKE_TOOLCHAIN_FILE="${toolchain}" \
        -DANDROID_ABI="${target_abi}" \
        -DANDROID_PLATFORM="${ANDROID_PLATFORM}" \
        -DANDROID_STL=c++_shared \
        -DLEVI_PACKAGE_CONFIG_DIR="${generated_config_dir}"

    cmake --build "${build_dir}" --target levi_package

    local output_file="${build_dir}/sky_lyrics-0.1.0-${target_abi}.levipack"
    if [[ -f "${output_file}" ]]; then
        log_info "Build successful: ${output_file}"
    else
        log_error "Build failed: output not found at ${output_file}"
        exit 1
    fi
}

main() {
    cd "${REPO_ROOT}"

    case "${ABI}" in
        "arm64-v8a"|"armeabi-v7a")
            build_mod "${ABI}"
            ;;
        "all")
            build_mod "arm64-v8a"
            build_mod "armeabi-v7a"
            ;;
        *)
            log_error "Invalid ABI: ${ABI}. Use arm64-v8a, armeabi-v7a, or all."
            exit 1
            ;;
    esac

    log_info "All done!"
}

main "$@"