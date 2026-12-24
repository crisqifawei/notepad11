# Qt cross-platform build

When to read: Qt/QScintilla cross-platform build, macOS packaging

The repository has an independent cross-platform Qt subproject under `platforms/qt/` (Qt6 + QScintilla), separate from the Win32 project. It builds a `Notepad11.app` and a `.dmg` on macOS and a full Windows runtime plus installer; the Linux build is still pending.

The two Windows builds are separate programs, not interchangeable artifacts: multi-tab editing (open multiple files), status-bar and window-title file path display, and the Find All search results panel live only in the Qt edition (`platforms/qt/src/MainWindow.cpp`, introduced in commit `0659c77`), whereas the Win32 native edition (`Notepad11.sln`, `src/`) is a single-document editor. Distributed Windows releases are built from the Qt edition — shipping a native Win32 artifact in its place silently drops those features. Evidence: commit `0659c77`, `platforms/qt/src/MainWindow.cpp:293,840,1082,1994,2020`, and `releases/Notepad11-windows-x64-setup-7.26.13.exe` compiled from `platforms/qt/setup.iss`.

Dependencies (Homebrew): `qt` (Qt6), `qscintilla2` (Qt6 binding), CMake, Xcode command-line tools.

## Windows MSYS2 build

Check which MSYS2 environment actually has Qt6 and QScintilla before configuring; available packages differ between installs. On the 2026-12-02 machine, `mingw64` no longer shipped Qt6 or QScintilla (`mingw-w64-x86_64-qt6-base` and `mingw-w64-x86_64-qscintilla-qt6` were gone), so the **ucrt64** environment was used (`mingw-w64-ucrt-x86_64-qt6-base`, `-qt6-svg`, `-qscintilla-qt6`). On the 2026-12-24 machine, the MSYS2 mingw64 prefix (C:/msys64/mingw64) did provide Qt6, QScintilla, CMake, and Ninja, and `platforms/qt/build-windows/CMakeCache.txt` already pointed there; configuring with `-DCMAKE_PREFIX_PATH=C:/msys64/mingw64` built Qt 7.26.12 successfully. In either environment MSYS2 installs the QScintilla Qt6 header under `include/qt6/Qsci/`, but `platforms/qt/CMakeLists.txt` `find_path(QSCINTILLA_INCLUDE_DIR ...)` only searches `include/`, so pass `-DQSCINTILLA_INCLUDE_DIR=<prefix>/include/qt6` (and `-DQSCINTILLA_LIBRARY=<prefix>/lib/libqscintilla2_qt6.dll.a`); otherwise CMake reports that QScintilla was not found. Evidence: `pacman -Ss qscintilla` and `pacman -Ss mingw-w64-x86_64-qt6-base` on 2026-12-02, plus the successful mingw64 configure/build on 2026-12-24.

QScintilla's Qt6 DLL also imports `Qt6PrintSupport.dll` (`QPrinter::newPage`) and the MinGW runtime. Link `Qt6::PrintSupport` in `platforms/qt/CMakeLists.txt` so `windeployqt` deploys it, and copy `libgcc_s_seh-1.dll`, `libstdc++-6.dll`, and `libwinpthread-1.dll` from the MSYS2 prefix; `build_windows.bat` now does the latter. Without these the executable launches with a missing-entry-point dialog for `_ZN8QPrinter7newPageEv`. Evidence: the error dialog, `objdump -p qscintilla2_qt6.dll` import table, and a successful rebuild plus Inno Setup compile after adding PrintSupport and the runtime DLLs (inspected at commit `a2ab827` with local changes).

On Windows, put both `/c/msys64/ucrt64/bin` and `/c/msys64/usr/bin` on `PATH` before configuring: without the latter CMake detects Ninja as version `()` and the generate step fails. Evidence: the generation error followed by a successful configure with both directories on `PATH` (verified at commit `a2ab827` with local changes).

## Qt startup traps

`MainWindow::refreshStatus()` can be triggered by tab changes from `setupUi()` before `createStatusBar()` has created the status labels; guard `pathLabel_` before touching it. Evidence: a gdb stack of `setupUi() -> newFile() -> refreshStatus()` SIGSEGV and the guard at `platforms/qt/src/MainWindow.cpp:1927` (verified at commit `a2ab827` with local changes).

## Lexer theme trap

In light mode, setting every QScintilla style's paper color to white is not enough: some styles keep a near-white foreground, so identifiers and string literals become invisible while keywords remain colored. `MainWindow::applyTheme()` must also clamp near-white style colors to the dark foreground after `setDefaultColor()`. Evidence: a user screenshot of a `.cpp` tab showing only keywords and punctuation, `platforms/qt/src/MainWindow.cpp` `applyTheme()`, and a successful rebuild after adding the HSL clamp (commit `a2ab827` with local changes); post-fix visual confirmation is user-side.

## Packaging traps

`platforms/qt/package.sh` wraps the full build + package flow. It handles two Homebrew/macdeployqt traps, in this order:

- `macdeployqt` omits `QtDBus.framework`, which Homebrew's `QtGui` links. Copy it into `Contents/Frameworks/` or launch fails with `Library not loaded: @rpath/QtDBus.framework`.
- `macdeployqt`'s `install_name_tool` edits invalidate the linker-signed adhoc signature, so the app is killed at launch with `Code Signature Invalid` (SIGKILL). Re-sign the whole bundle with `codesign --force --deep --sign - <app>`.

Evidence: a launch crash report (`Termination Reason: Namespace CODESIGNING, Code 2`) followed by the missing-`QtDBus` dyld error; both disappeared after applying the two fixes and the app launched cleanly.

## Toolbar icons and layout

The Qt app uses Notepad3's native toolbar artwork, credited upstream to Fugue Icons. The 24 px strips (`res/Toolbar2*.bmp`) and the 48 px `themes/std_scaled/48/` strips are converted to alpha-preserving PNGs under `platforms/qt/assets/` and registered in `platforms/qt/resources.qrc`. `MainWindow::loadToolbarIcons()` adds 24 px pixmaps for 1x and native 48 px pixmaps with `QPixmap::setDevicePixelRatio(2)` for 2x, while `toolbar_->setIconSize()` stays at 24×24. The 48 px strip has only 29 cells, so indices 29–31 fall back to 24 px cells scaled to 48 px. Keep icon indices aligned with the native `s_tbbMainWnd` front 39 entries (`src/Notepad11.c:243-292`); the Qt mirror is `buttons[]` in `MainWindow::createToolBar()`.

Do not feed the 32-bit BMP strips directly to `QImage`: Qt loads them as `Format_RGB32` with alpha 255, so color-keying pure black leaves gray halos on anti-aliased edges. Convert the BMPs to PNG with real alpha (`magick input.bmp png32:output.png`) and let `QIcon` scale only when a native resolution is unavailable. Evidence: a minimal Qt diagnostic showed BMP `Format_RGB32` with corner alpha 255 versus PNG `Format_ARGB32` with corner alpha 0; GitHub API hashes matched all six upstream BMPs to the vendored copies; the 7.26.10 rebuild and `/tmp/notepad11_toolbar_closeup.png` showed clean edges.

## Releasing and versioning

Every release must bump the version: edit `platforms/qt/CMakeLists.txt` `project(Notepad11 VERSION ...)` to the next patch (e.g. `7.26.9` → `7.26.10`), rebuild via `package.sh`, upload the dmg to `/var/www/protected-downloads/`, and update live `notepad.html` (version / filename / SHA256 / changelog). `download.php` validates any basename in that directory, so no `$allowed` whitelist edit is needed. By default also update `/var/www/html/notepad-latest.json` so existing users are prompted. If the user explicitly asks for manual download only (“不要主动推送”), leave `notepad-latest.json` unchanged; the version bump and `notepad.html` update still apply. Never re-package a release without bumping the version. Evidence: `/etc/nginx/products-locations.conf`, `download.php`, and the 7.26.10 manual release that left `notepad-latest.json` at 7.26.6.

For a Qt Windows installer release, bump `platforms/qt/CMakeLists.txt:2` and `platforms/qt/setup.iss:5` together: the CMake project version and the installer `#define MyAppVersion` are the two hardcoded values, while `AppVersion` and `OutputBaseFilename` (setup.iss lines 12 and 23) both reference that define. Rebuild, deploy the Qt runtime, and compile the installer only after both values identify the same release. Evidence: the version declarations in those files and the current release procedure; the checked-in files were still `7.26.3` when the icon changes were packaged locally.

An overwrite-style Windows upgrade depends on the fixed `AppId` and `UsePreviousAppDir=yes` in `platforms/qt/setup.iss:10,17` to identify and reuse the existing installation, while `CloseApplications=force` at line 18 closes a running Notepad11 before files are replaced. Keep these settings when changing the installer version; otherwise an upgrade can install beside the previous copy or fail to replace the executable. Evidence: `platforms/qt/setup.iss:10-18` and a successful local Inno Setup compile.

Windows shell integration lives only in the installer, not the portable zip. `platforms/qt/setup.iss` `[Registry]` adds an `Edit with Notepad11` item for all files under `HKCR\*\shell\Notepad11` (label at line 51, `Icon` at 52, `command` at 53), with `uninsdeletekey` on the top key so uninstall removes the whole tree, and `ChangesAssociations=yes` (line 29) refreshes the shell. The Qt app already opens files passed as command-line args and via `QFileOpenEvent` (`platforms/qt/src/main.cpp`), so no handler change is needed — this is the Windows counterpart of the macOS Finder Open With association. Evidence: `platforms/qt/setup.iss:49-53` and a successful install/uninstall cycle on 2026-12-03.

Release traps:

- `cmake --build` alone re-links the binary against Homebrew's Qt absolute paths (`/opt/homebrew/opt/qt/lib/...`), undoing `macdeployqt`'s `@rpath` rewrite; the app then loads two Qt copies and crashes (`exit 134`, cocoa plugin init failure). Always re-run `package.sh` (`macdeployqt` + `codesign`) for a distributable app.
- `hdiutil attach` can mount a new DMG beside an older same-named volume; inspecting the familiar Notepad11 mount point can report a stale version and architecture. Verify with `hdiutil attach -nobrowse -noautoopen -mountpoint <mount-dir>` and detach that exact mount point. Evidence: the 7.26.10 DMG first appeared as 7.26.2/arm64 through a stale volume; an isolated mount showed 7.26.10 with `x86_64 arm64`.
- The live `download.php` used to increment the counter before `X-Accel-Redirect`, so HEAD/Range/full-GET verification inflated the displayed download count. It now counts only normal full GET requests (`REQUEST_METHOD === 'GET'` and no `HTTP_RANGE`). Verify a published link with HEAD or a Range request, or check the file server-side with `sha256sum`; do not use a full GET unless you intend to count a download. Evidence: the nginx access log showed a `curl/8.4.0` Range request incrementing 7.26.10; after the patch HEAD/Range left the count at 0 while a full GET incremented it, then the counter was reset to 0.

The Windows portable ("green"/绿色版) package is `releases/Notepad11-windows-x64.zip`, a fixed unversioned name, unlike the versioned installer. It packs the deployed `platforms/qt/build/` tree at archive root — the executable, its manifest, every root DLL, and the seven plugin directories (platforms, imageformats, iconengines, styles, tls, networkinformation, generic) — the same file set `platforms/qt/setup.iss` `[Files]` ships (lines 76-86), leaving out the CMake build artifacts. A version bump rewrites this fixed-name zip and replaces the old versioned setup.exe in the same commit. Evidence: `platforms/qt/setup.iss:76-86`, the archive listing of the rebuilt zip, and commits `df72ec7`, `a725df0`, `b984924`.

## Universal macOS build (Intel + Apple Silicon)

To ship one `.dmg` that runs on both Intel and Apple Silicon, build against Qt's official universal binaries, not Homebrew. Homebrew on this arm64 Mac ships only arm64 Qt, and its x86_64 Qt has no bottle (Tier 3 on macOS 14) and needs a full Xcode install to source-build `qtwebengine`. The sibling `qtSerial` repo keeps the universal Qt 6.8.2 SDK under `.qt-tools/Qt/6.8.2/macos` (its `qmake` and frameworks are `x86_64 arm64` fat binaries), fetched with `aqtinstall` (`aqt install-qt mac desktop 6.8.2 clang_64`; Qt's `clang_64` macOS archive is already `X86_64-ARM64`).

Steps: build universal QScintilla from source (`qmake qscintilla.pro CONFIG+=release QMAKE_APPLE_DEVICE_ARCHS="x86_64 arm64"` using the universal Qt's `qmake`, then `make`), then configure Notepad11 with `-DCMAKE_OSX_ARCHITECTURES="x86_64;arm64"` and explicit `-DQSCINTILLA_INCLUDE_DIR=<QScintilla_src>/src` / `-DQSCINTILLA_LIBRARY=<QScintilla_src>/src/libqscintilla2_qt6.dylib` (the source tree has `Qsci/` at the top and the dylib at `src/`, not the `include/`/`lib/` suffixes that `CMakeLists.txt`'s `find_path`/`find_library` search). Package with the universal Qt's `macdeployqt`, then `codesign --force --deep --sign -` and `hdiutil`. Evidence: `/tmp/Notepad11-7.26.5-macOS-universal.dmg` (app, QtCore, and `libqscintilla2_qt6.15.dylib` are all `x86_64 arm64`), launched successfully on arm64.

## Ubuntu/Linux build (pending)

The Linux build needs a Linux environment; macOS has none natively. `qtSerial` produced its `UartDebugAssistant-1.0.2-ubuntu-x86_64.tar.gz` (an ELF x86-64 binary) on this Mac via a container, but that tooling is no longer installed (no Docker, no Colima). Reinstalling Colima via Homebrew stalls because its `go` dependency's formula downloads from `raw.githubusercontent.com`, which is unreachable from this network; the tsinghua `homebrew-bottles` mirror serves colima's bottle but not the `go.rb` formula source. Deferred until a Docker/Colima install or a Linux machine is available.
