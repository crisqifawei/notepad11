# Qt cross-platform build

When to read: Qt/QScintilla cross-platform build, macOS packaging

The repository has an independent cross-platform Qt subproject under `platforms/qt/` (Qt6 + QScintilla), separate from the Win32 project. It builds a `Notepad11.app` and a `.dmg` on macOS; Windows/Linux builds share the same CMake project but are not yet exercised.

Dependencies (Homebrew): `qt` (Qt6), `qscintilla2` (Qt6 binding), CMake, Xcode command-line tools.

## Windows MSYS2 build

MSYS2 installs the QScintilla Qt6 header under `include/qt6/Qsci/`, but `platforms/qt/CMakeLists.txt` `find_path(QSCINTILLA_INCLUDE_DIR ...)` only searches `include/`. Configure an MSYS2 build with `-DQSCINTILLA_INCLUDE_DIR=<prefix>/include/qt6` (and the `mingw-w64-x86_64-qscintilla-qt6` package); otherwise CMake reports that QScintilla was not found. Verified at commit `a2ab827` by a successful configure/build with that override.

QScintilla's Qt6 DLL also imports `Qt6PrintSupport.dll` (`QPrinter::newPage`) and the MinGW runtime. Link `Qt6::PrintSupport` in `platforms/qt/CMakeLists.txt` so `windeployqt` deploys it, and copy `libgcc_s_seh-1.dll`, `libstdc++-6.dll`, and `libwinpthread-1.dll` from the MSYS2 prefix; `build_windows.bat` now does the latter. Without these the executable launches with a missing-entry-point dialog for `_ZN8QPrinter7newPageEv`. Evidence: the error dialog, `objdump -p qscintilla2_qt6.dll` import table, and a successful rebuild plus Inno Setup compile after adding PrintSupport and the runtime DLLs (inspected at commit `a2ab827` with local changes).

On Windows, put both `/c/msys64/mingw64/bin` and `/c/msys64/usr/bin` on `PATH` before configuring: without the latter CMake detects Ninja as version `()` and the generate step fails. Evidence: the generation error followed by a successful configure with both directories on `PATH` (verified at commit `a2ab827` with local changes).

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

The Qt app uses the native raster strips `assets/Toolbar2.bmp`, `Toolbar2Hot.bmp`, and `Toolbar2Disabled.bmp` (embedded via `platforms/qt/resources.qrc`), not the SVGs in `assets/icons/`; the SVG files remain unused. `MainWindow::loadToolbarIcons()` parses each 24 px strip manually (`loadToolbarStrip()`, `platforms/qt/src/MainWindow.cpp:187`) because the 32-bit DIB carries real alpha, and registers normal/active/disabled variants in `toolbarIcons_`. Keep the toolbar order aligned with the native `s_tbbMainWnd` front 39 entries (`src/Notepad11.c:243-292`); the Qt mirror is `buttons[]` at `platforms/qt/src/MainWindow.cpp:778`. Evidence: `platforms/qt/resources.qrc:14-16`, the manual BGRA parser, and a successful rebuild plus packaged startup smoke test (verified at commit `a2ab827` with local changes).

When judging SVG icons, do not use ImageMagick: without librsvg its default renderer is the internal `MSVG`, which silently drops `stroke` on paths (the `new.svg` teal outline disappeared from the output). Render with `QSvgRenderer` (the same renderer the app previously used) or a librsvg-based tool instead.

## Releasing and versioning

Every release must bump the version: edit `platforms/qt/CMakeLists.txt` `project(Notepad11 VERSION ...)` to the next patch (e.g. `7.26.2` → `7.26.3`), rebuild via `package.sh`, then update the live `notepad-latest.json`, `notepad.html` (version / filename / SHA256 / changelog) and the `download.php` `$allowed` whitelist. Never re-package a release without bumping the version, or existing users won't be prompted to update.

Release traps:

- `cmake --build` alone re-links the binary against Homebrew's Qt absolute paths (`/opt/homebrew/opt/qt/lib/...`), undoing `macdeployqt`'s `@rpath` rewrite; the app then loads two Qt copies and crashes (`exit 134`, cocoa plugin init failure). Always re-run `package.sh` (`macdeployqt` + `codesign`) for a distributable app.
- `download.php` has a hardcoded `$allowed` filename whitelist; add each new dmg filename there or the download link 404s.
