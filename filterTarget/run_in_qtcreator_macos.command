#!/usr/bin/env bash
# Starts Qt Creator with the TargetFilter plugin on macOS and a separate settings
# folder (your normal Qt Creator profile stays untouched).
#
# Edit the settings below, or set the variables before running (they win):
#   QTC_EXE=/path/to/qtcreator PLUGIN_DIR=/path/to/lib/qtcreator/plugins ./run_in_qtcreator_macos.command

HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

# 1. Path to the Qt Creator executable
QTC_EXE="${QTC_EXE:-$HOME/Qt/Qt Creator.app/Contents/MacOS/Qt Creator}"
if [ ! -x "$QTC_EXE" ] && [ -x "/Applications/Qt Creator.app/Contents/MacOS/Qt Creator" ]; then
    QTC_EXE="/Applications/Qt Creator.app/Contents/MacOS/Qt Creator"
fi

# 2. Folder that contains libTargetFilter.dylib (lib/qtcreator/plugins of the build folder).
#    Leave empty to search "build" next to this script (Debug builds are skipped,
#    a Debug plugin cannot be loaded by a release Qt Creator).
PLUGIN_DIR="${PLUGIN_DIR:-}"

# 3. Settings folder of this test profile
SETTINGS_DIR="${SETTINGS_DIR:-${TMPDIR:-/tmp}/qtc-dev-targetfilter}"

if [ -z "$PLUGIN_DIR" ]; then
    found="$(find "$HERE/build" -name 'libTargetFilter.dylib' ! -ipath '*debug*' 2>/dev/null | head -n 1)"
    [ -n "$found" ] && PLUGIN_DIR="$(dirname "$found")"
fi

if [ ! -x "$QTC_EXE" ]; then
    echo "Qt Creator not found: $QTC_EXE" >&2
    echo "Edit QTC_EXE in this file or set the QTC_EXE environment variable." >&2
    exit 1
fi
if [ -z "$PLUGIN_DIR" ] || [ ! -f "$PLUGIN_DIR/libTargetFilter.dylib" ]; then
    echo "libTargetFilter.dylib not found (PLUGIN_DIR='$PLUGIN_DIR')." >&2
    echo "Build the plugin in RelWithDebInfo or Release, or set PLUGIN_DIR in this file." >&2
    exit 1
fi

echo "Qt Creator : $QTC_EXE"
echo "Plugin dir : $PLUGIN_DIR"
echo "Settings   : $SETTINGS_DIR"
exec "$QTC_EXE" -pluginpath "$PLUGIN_DIR" -settingspath "$SETTINGS_DIR" "$@"
