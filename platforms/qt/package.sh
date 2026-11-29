#!/bin/bash
# Build and package the Notepad11 macOS app into a .dmg.
set -euo pipefail

REPO_ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
BUILD_DIR="${BUILD_DIR:-/tmp/notepad11-qt-build}"
QT_PREFIX="${QT_PREFIX:-/opt/homebrew/opt/qt}"
DMG_OUT="${DMG_OUT:-/tmp/Notepad11-macos-arm64.dmg}"

cmake -S "$REPO_ROOT/platforms/qt" -B "$BUILD_DIR" \
    -DCMAKE_PREFIX_PATH="$QT_PREFIX;/opt/homebrew" \
    -DCMAKE_BUILD_TYPE=Release

cmake --build "$BUILD_DIR" -j

APP="$BUILD_DIR/Notepad11.app"

macdeployqt "$APP"

# Homebrew's QtGui links QtDBus, but macdeployqt omits it; copy it manually.
if [ ! -d "$APP/Contents/Frameworks/QtDBus.framework" ]; then
    cp -R "$QT_PREFIX/lib/QtDBus.framework" "$APP/Contents/Frameworks/"
fi

# Re-sign ad-hoc: install_name_tool edits inside macdeployqt invalidate
# the linker-signed adhoc signature, causing "Code Signature Invalid" SIGKILL.
codesign --force --deep --sign - "$APP"

# 把 app 与一键安装脚本一起打包进 dmg
STAGING="$(mktemp -d)"
cp -R "$APP" "$STAGING/"
cp "$REPO_ROOT/platforms/qt/install.command" "$STAGING/安装Notepad11.command"
chmod +x "$STAGING/安装Notepad11.command"
hdiutil create -volname "Notepad11" -srcfolder "$STAGING" -ov -format UDZO "$DMG_OUT"
rm -rf "$STAGING"

echo "Built: $APP"
echo "DMG:   $DMG_OUT"
