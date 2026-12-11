#!/usr/bin/env bash
#
# Build a single-file, self-extracting portable Menagerie bundle.
#
# The bundle contains the app, its Qt runtime libraries and the Qt platform
# plugins.  glibc, the dynamic loader, libstdc++, the GPU driver stack and the
# audio stack are left to the host, which is the same trade-off AppImage tools
# make.  As a consequence the bundle must be built on a distribution no older
# than the one you intend to run it on.
#
# Usage (normally via CMake):
#   cmake --build build --target portable
#
# Or manually:
#   MENAGERIE_BINARY=build/menagerie MENAGERIE_VERSION=1.0.0 \
#   MENAGERIE_BUILD_DIR=build packaging/make-portable.sh

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_DIR="$(cd "${SCRIPT_DIR}/.." && pwd)"

MENAGERIE_BINARY="${MENAGERIE_BINARY:-${PROJECT_DIR}/build/menagerie}"
MENAGERIE_VERSION="${MENAGERIE_VERSION:-0.0.0}"
MENAGERIE_BUILD_DIR="${MENAGERIE_BUILD_DIR:-${PROJECT_DIR}/build}"

if [[ ! -x "${MENAGERIE_BINARY}" ]]; then
    echo "error: menagerie binary not found or not executable: ${MENAGERIE_BINARY}" >&2
    exit 1
fi

WORK_DIR="${MENAGERIE_BUILD_DIR}/portable"
APP_DIR="${WORK_DIR}/app"
LIB_DIR="${APP_DIR}/lib"
PLUGIN_DIR="${APP_DIR}/plugins"
OUTPUT="${MENAGERIE_BUILD_DIR}/menagerie-${MENAGERIE_VERSION}-portable.run"

rm -rf "${WORK_DIR}"
mkdir -p "${APP_DIR}/bin" "${LIB_DIR}" "${PLUGIN_DIR}"

echo "==> copying Menagerie executable"
cp -L "${MENAGERIE_BINARY}" "${APP_DIR}/bin/menagerie"
chmod 755 "${APP_DIR}/bin/menagerie"

# ---------------------------------------------------------------------------
# Locate Qt's plugin directory.
# ---------------------------------------------------------------------------
QT_PLUGINS=""
if command -v qmake6 >/dev/null 2>&1; then
    QT_PLUGINS="$(qmake6 -query QT_INSTALL_PLUGINS 2>/dev/null || true)"
elif command -v qtpaths6 >/dev/null 2>&1; then
    QT_PLUGINS="$(qtpaths6 --query QT_INSTALL_PLUGINS 2>/dev/null || true)"
elif command -v qmake >/dev/null 2>&1; then
    QT_PLUGINS="$(qmake -query QT_INSTALL_PLUGINS 2>/dev/null || true)"
fi

if [[ -z "${QT_PLUGINS}" || ! -d "${QT_PLUGINS}" ]]; then
    echo "error: could not locate the Qt 6 plugin directory" >&2
    exit 1
fi
echo "==> Qt plugins: ${QT_PLUGINS}"

copy_plugin() {
    local relative="$1"
    local source="${QT_PLUGINS}/${relative}"
    local destination="${PLUGIN_DIR}/${relative}"
    if [[ -f "${source}" ]]; then
        mkdir -p "$(dirname "${destination}")"
        cp -L "${source}" "${destination}"
        echo "    ${relative}"
    fi
}

echo "==> copying platform plugins"
copy_plugin "platforms/libqxcb.so"
copy_plugin "platforms/libqwayland-generic.so"
copy_plugin "platforms/libqwayland-egl.so"
copy_plugin "platforms/libqoffscreen.so"
copy_plugin "wayland-shell-integration/libxdg-shell.so"
copy_plugin "wayland-decoration-client/libbradient.so"
copy_plugin "wayland-graphics-integration-client/libqt-plugin-wayland-egl.so"

# ---------------------------------------------------------------------------
# Collect shared-library dependencies from the executable and every plugin.
# ---------------------------------------------------------------------------
declare -A SEEN=()

is_host_library() {
    case "$1" in
        # glibc, the loader and the C++ runtime come from the host.
        libc.so.*|libm.so.*|libdl.so.*|libpthread.so.*|librt.so.*|libresolv.so.*|\
        libutil.so.*|libanl.so.*|libBrokenLocale.so.*|libnss_*.so.*|ld-linux*.so.*|\
        libstdc++.so.*|libgcc_s.so.*)
            return 0 ;;
        # GPU and display driver boundary: always use the host's stack.
        libGL.so.*|libGLX.so.*|libEGL.so.*|libOpenGL.so.*|libGLdispatch.so.*|\
        libglapi.so.*|libgbm.so.*|libdrm.so.*|libvulkan.so.*|libcuda.so.*|\
        libnvidia-*.so.*|libva.so.*|libvdpau.so.*)
            return 0 ;;
        # Audio/video stacks are not used by Menagerie.
        libasound.so.*|libpulse.so.*|libpipewire-*.so.*|libjack.so.*)
            return 0 ;;
    esac
    return 1
}

collect_from() {
    local file="$1"
    [[ -f "${file}" ]] || return 0

    local line path name
    while IFS= read -r line; do
        path=""
        case "${line}" in
            *"=> not found"*)
                echo "warning: missing library while packaging: ${line}" >&2
                continue
                ;;
            *"=> /"*)
                path="${line#*=> }"
                path="${path%% (*}"
                ;;
            $'\t/'*)
                path="${line%% (*}"
                ;;
            *)
                continue
                ;;
        esac

        [[ -n "${path}" && -f "${path}" ]] || continue
        name="$(basename "${path}")"

        if is_host_library "${name}"; then
            continue
        fi
        if [[ -n "${SEEN[${name}]:-}" ]]; then
            continue
        fi
        SEEN["${name}"]=1
        cp -L "${path}" "${LIB_DIR}/${name}"
    done < <(ldd "${file}" 2>/dev/null || true)
}

echo "==> collecting shared libraries"
collect_from "${APP_DIR}/bin/menagerie"
while IFS= read -r -d '' plugin; do
    collect_from "${plugin}"
done < <(find "${PLUGIN_DIR}" -type f -name '*.so' -print0)

cat > "${APP_DIR}/bin/qt.conf" <<'EOF'
[Paths]
Prefix=..
Plugins=plugins
Libraries=lib
EOF

cat > "${APP_DIR}/AppRun" <<'EOF'
#!/bin/sh
set -e
HERE=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
export LD_LIBRARY_PATH="$HERE/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
export QT_PLUGIN_PATH="$HERE/plugins"
export QT_QPA_PLATFORM_PLUGIN_PATH="$HERE/plugins/platforms"
exec "$HERE/bin/menagerie" "$@"
EOF
chmod 755 "${APP_DIR}/AppRun"

# ---------------------------------------------------------------------------
# Create the self-extracting launcher.
# ---------------------------------------------------------------------------
ARCHIVE="${WORK_DIR}/payload.tar.gz"
echo "==> compressing payload"
tar -C "${APP_DIR}" -czf "${ARCHIVE}" .

cat > "${OUTPUT}" <<EOF
#!/bin/bash
# Menagerie ${MENAGERIE_VERSION} portable bundle
# Run:  chmod +x $(basename "${OUTPUT}"); ./$(basename "${OUTPUT}")
set -e
SELF=\$(readlink -f "\$0" 2>/dev/null || printf '%s' "\$0")
CACHE_ROOT="\${XDG_CACHE_HOME:-\${HOME:-/tmp}/.cache}"
DEST="\${CACHE_ROOT}/menagerie-portable/${MENAGERIE_VERSION}"
MARKER="\${DEST}/.extracted"
if [ ! -f "\${MARKER}" ]; then
    rm -rf "\${DEST}"
    mkdir -p "\${DEST}"
    PAYLOAD_LINE=\$(awk '/^__MENAGERIE_PAYLOAD_BELOW__\$/ { print NR + 1; exit }' "\${SELF}")
    tail -n +\${PAYLOAD_LINE} "\${SELF}" | tar -xzf - -C "\${DEST}"
    touch "\${MARKER}"
fi
exec "\${DEST}/AppRun" "\$@"
exit 1
__MENAGERIE_PAYLOAD_BELOW__
EOF
cat "${ARCHIVE}" >> "${OUTPUT}"
chmod 755 "${OUTPUT}"

rm -f "${ARCHIVE}"

SIZE="$(du -h "${OUTPUT}" | cut -f1)"
echo "==> created ${OUTPUT} (${SIZE})"
echo "    copy it anywhere, chmod +x, and run it"
