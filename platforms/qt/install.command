#!/bin/bash
# Notepad11 一键安装脚本（macOS）
# 双击运行后：复制到 /Applications、移除下载隔离标记、重新签名、打开应用。

set -e

SRC_DIR="$(cd "$(dirname "$0")" && pwd)"
APP="$SRC_DIR/Notepad11.app"
DST="/Applications/Notepad11.app"

if [ ! -d "$APP" ]; then
    echo "错误：未找到 Notepad11.app，请确保本脚本与 Notepad11.app 位于同一目录。"
    exit 1
fi

echo "正在安装 Notepad11 到 /Applications ..."
rm -rf "$DST"
cp -R "$APP" "$DST"

# 移除下载隔离标记，避免 Gatekeeper 拦截
xattr -dr com.apple.quarantine "$DST" 2>/dev/null || true

# 重新签名（ad-hoc），确保签名完整可用
codesign --force --deep --sign - "$DST" 2>/dev/null || true

# 刷新 Launch Services 注册，让「打开方式」里能立即看到
LSREG="/System/Library/Frameworks/CoreServices.framework/Frameworks/LaunchServices.framework/Support/lsregister"
if [ -x "$LSREG" ]; then
    "$LSREG" -f "$DST" 2>/dev/null || true
fi

echo "安装完成，正在打开 Notepad11 ..."
open "$DST"
