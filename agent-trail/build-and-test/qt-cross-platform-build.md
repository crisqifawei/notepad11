# Qt cross-platform build

When to read: Qt/QScintilla cross-platform build, macOS packaging

The repository has an independent cross-platform Qt subproject under `platforms/qt/` (Qt6 + QScintilla), separate from the Win32 project. It builds a `Notepad11.app` and a `.dmg` on macOS; Windows/Linux builds share the same CMake project but are not yet exercised.

Dependencies (Homebrew): `qt` (Qt6), `qscintilla2` (Qt6 binding), CMake, Xcode command-line tools.

## Packaging traps

`platforms/qt/package.sh` wraps the full build + package flow. It handles two Homebrew/macdeployqt traps, in this order:

- `macdeployqt` omits `QtDBus.framework`, which Homebrew's `QtGui` links. Copy it into `Contents/Frameworks/` or launch fails with `Library not loaded: @rpath/QtDBus.framework`.
- `macdeployqt`'s `install_name_tool` edits invalidate the linker-signed adhoc signature, so the app is killed at launch with `Code Signature Invalid` (SIGKILL). Re-sign the whole bundle with `codesign --force --deep --sign - <app>`.

Evidence: a launch crash report (`Termination Reason: Namespace CODESIGNING, Code 2`) followed by the missing-`QtDBus` dyld error; both disappeared after applying the two fixes and the app launched cleanly.

## Toolbar icons and SVG rendering

The Qt app's toolbar icons are vector SVGs under `platforms/qt/assets/icons/*.svg`, loaded in `MainWindow::loadToolbarIcons()` (`platforms/qt/src/MainWindow.cpp`) via `QSvgRenderer` and rasterized at both 1x and 2x pixel density so they stay sharp on Retina. There is no high-resolution raster or vector master elsewhere in the repository: the original `res/Toolbar2.bmp` (and its Qt copy `platforms/qt/assets/Toolbar2.bmp`) is a 24 px strip, and the `themes/*/48/Toolbar2_48.bmp` files are upscaled (still blurry) with a different glowing design — they are not a true 48 px source.

When judging SVG icons, do not use ImageMagick: without librsvg its default renderer is the internal `MSVG`, which silently drops `stroke` on paths (the `new.svg` teal outline disappeared from the output). Render with `QSvgRenderer` (the same renderer the app uses) or a librsvg-based tool instead.
