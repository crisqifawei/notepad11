<p align="center">
  <img src="platforms/qt/assets/logo.png" alt="Notepad11 Logo" width="128">
</p>

# Notepad11

**A fast, lightweight, Scintilla-based text editor for Windows**

[![License](https://img.shields.io/badge/License-BSD%203--Clause-blue.svg?style=flat-square)](https://opensource.org/licenses/BSD-3-Clause)
[![CI](https://img.shields.io/github/actions/workflow/status/crisqifawei/notepad11/build.yml?style=flat-square&label=CI)](https://github.com/crisqifawei/notepad11/actions/workflows/build.yml)
[![Release](https://img.shields.io/github/v/release/crisqifawei/notepad11?style=flat-square&label=Release&color=0e7490)](https://notepad11.com/downloads/notepad11/)
[![Nightly](https://img.shields.io/github/v/release/crisqifawei/notepad11?include_prereleases&style=flat-square&label=Nightly&color=6e40c9)](https://github.com/crisqifawei/notepad11/releases)

[Website](https://notepad11.com/downloads/notepad11/) · [Downloads](https://github.com/crisqifawei/notepad11/releases) · [Documentation](https://notepad11.com/documents/notepad11/) · [FAQ](readme/faq/FAQ.md) · [Changelog](https://notepad11.com/downloads/notepad11/update) · [Sponsor](https://github.com/sponsors/notepad11)

---

Notepad11 is a free, open-source text editor with syntax highlighting for Windows. Built on the [Scintilla](https://www.scintilla.org/) editing component and [Lexilla](https://www.scintilla.org/Lexilla.html) lexer library, it has a small memory footprint while being powerful enough for professional programming and everyday text editing.

> Notepad11 is based on code from Florian Balmer's [Notepad2](https://www.flos-freeware.ch/notepad2.html) and XhmikosR's [Notepad2-mod](https://xhmikosr.github.io/notepad2-mod/). MiniPath is based on Florian Balmer's metapath.

## Editions and branding

This repository contains two builds that share the hand-drawn pink notebook logo (`platforms/qt/assets/logo.png`):

- **Qt cross-platform edition** (`platforms/qt/`, primary distributed build): a Qt6/QScintilla CMake project using `platforms/qt/assets/logo.ico` and `logo_hires.png`. It provides multi-tab editing (open multiple files in one window), a status-bar file path and window-title full path, a Find All search results panel, and dark/light themes. Windows and macOS packages are built from this edition.
- **Win32 native edition**: the C/C++ solution `Notepad11.sln`, using `res\Notepad11.ico` as the executable and dialog icon. Built with Visual Studio on Windows; produces a single-document `Notepad11.exe` plus `lng\` language resources.

Both editions use the same pink notebook icon: keep `res\Notepad11.ico` and `platforms\qt\assets\logo.ico` in sync when the logo changes.

## Features

### Editing
- **Code folding** with toggle-all support
- **Bookmarks** for quick navigation within files
- **Word auto-completion** with configurable fill-up characters
- **Mark all occurrences** of a selected word with occurrence count display
- **Find and Replace** with [PCRE2](https://github.com/PCRE2Project/pcre2) regular expression engine
- **[Focused View](readme/focusedview/FocusedView.md)** — filter display to show only lines matching the current word/selection (Ctrl+Alt+V), with fold, bookmark, and highlight modes
- **[TinyExpr++](readme/tinyexprcpp/TinyExprPP.md)** — inline math expression evaluation with 80+ functions (type `expression=?` to evaluate in-place, use `${expr}` in line numbering).
- **Undo/Redo** that preserves selection state
- **Visual Studio–style** copy/paste of the current line (when nothing is selected)
- **Virtual space** rectangular selection (Alt+Drag)
- **Accelerated word navigation** with configurable delimiters
- **Insert GUIDs** directly into your document
- **[Clipboard monitoring mode](readme/config/ClipboardMonitoring.md)** (`/b` command-line switch) — automatically pastes copied text at the caret, with configurable separators, timestamps, and startup minimize delay; stop via **Edit → Toggle Clipboard Monitoring** without closing the editor.

### Syntax Highlighting
Over 55 languages supported, including:

> ANSI Art, ANSYS APDL, Apache Config, Assembly, AutoHotkey, AutoIt3, AviSynth, Awk, Batch, C/C++, C#, CMake, CoffeeScript, CSS, CSV, D, Dart, Diff, F77/Fortran, Go, HTML/XML, Java, JavaScript, JSON, Julia, Kotlin, KiXtart, LaTeX, Lua, Makefiles, Markdown, MATLAB, Nim, NSIS, Pascal, Perl, PHP, PowerShell, Python, R/S-Plus, Registry, Resource Script, Ruby, Rust, Shell Script, SQL, SystemVerilog, Tcl, TOML, VBScript, VHDL, Verilog, Visual Basic, YAML, and more.

### File Handling
- **[AES-256 Rijndael](readme/encryption/Encryption.md)** encryption/decryption (in-app and command-line batch tool)
- **[Encoding detection](readme/uchardet/EncodingDetection.md)** powered by [uchardet](https://www.freedesktop.org/wiki/Software/uchardet/)
- **File change monitoring** with configurable check intervals
- **[`.LOG` auto-timestamp](readme/config/FileContentFlags.md#log-auto-timestamp)** — files whose first line is `.LOG` get a fresh date + time appended on open, matching classic Notepad behaviour
- **[Emacs file variables](readme/config/FileContentFlags.md#emacs-file-variables)** support (encoding, mode, tab-width, etc.)
- **File history** that preserves caret position and encoding
- **Portable design** — runs from USB drives with relative path storage

### Search
- **grepWin** — integrated search-in-files tool with regex support (**Ctrl+Shift+F**)
- **Hyperlink hotspot highlighting** — Ctrl+Click to open in browser, Alt+Click to load in editor

### User Interface
- **High-DPI aware** with high-definition toolbar icons
- **Dark mode** support with customizable colors
- **Customizable status bar** with 16 configurable fields (line, column, encoding, [TinyExpr++](readme/tinyexprcpp/TinyExprPP.md) evaluation, Unicode code point, and more)
- **Customizable toolbar labels** — display function names next to icons
- **Zoom** from 10% to 1000% (Ctrl+Scroll or toolbar buttons)
- **Transparent window mode** with configurable opacity

### Localization
26 language translations:

> Afrikaans, Belarusian, Chinese (Simplified & Traditional), Dutch, English (US & UK), Finnish, French, German, Greek, Hindi, Hungarian, Indonesian, Italian, Japanese, Korean, Polish, Portuguese (Brazil & Portugal), Russian, Slovak, Spanish, Swedish, Turkish, Vietnamese

### Companion Tools
- **[MiniPath](minipath/)** — fast file browser plugin (Ctrl+M)
- **[grepWin](grepWin/)** — powerful search-and-replace across files

## System Requirements

- **OS:** Windows 8.1, 10, or 11
- **Architectures:** x86 (Win32), x64, x64 with AVX2, ARM64

## Download & Install

| Channel | Link |
|---------|------|
| **Stable Release** | [notepad11.com/downloads/notepad11](https://notepad11.com/downloads/notepad11/) |
| **GitHub Releases** | [github.com/crisqifawei/notepad11/releases](https://github.com/crisqifawei/notepad11/releases) |
| **Nightly Builds** | [Pre-releases on GitHub](https://github.com/crisqifawei/notepad11/releases) |

Notepad11 is fully **portable** — no installation required. Extract the archive and run `Notepad11.exe`. Settings are stored in `Notepad11.ini` alongside the executable. See [Replacing Windows Notepad](https://notepad11.com/documents/notepad11/) for system-wide integration.

## Building from Source

### Qt cross-platform edition (primary)

- **Windows (MSYS2 MinGW64)**: install Qt6, QScintilla, CMake, and Ninja for `mingw64`, then configure and build:
  ```bash
  export PATH="/c/msys64/mingw64/bin:/c/msys64/usr/bin:$PATH"
  cmake -S platforms/qt -B platforms/qt/build \
    -DCMAKE_PREFIX_PATH=C:/msys64/mingw64 \
    -DQSCINTILLA_INCLUDE_DIR=C:/msys64/mingw64/include/qt6 \
    -DQSCINTILLA_LIBRARY=C:/msys64/mingw64/lib/libqscintilla2_qt6.dll.a \
    -DCMAKE_BUILD_TYPE=Release
  cmake --build platforms/qt/build --config Release
  /c/msys64/mingw64/bin/windeployqt6.exe --release platforms/qt/build/Notepad11.exe
  ```
  `platforms\qt\setup.iss` then compiles the overwrite-style installer from `platforms\qt\build`; see [Qt cross-platform build](agent-trail/build-and-test/qt-cross-platform-build.md) for details.
- **macOS**: requires a Mac with Xcode command-line tools, Qt6 + QScintilla, and `platforms\qt\package.sh` (`macdeployqt` + `codesign` + `hdiutil`); universal Intel + Apple Silicon `.dmg` builds additionally need the universal Qt 6.8.2 SDK. macOS artifacts cannot be generated from Windows or by the current Windows-only CI (`.github\workflows\build.yml`).

Distributable Windows packages in `releases\`:

- `releases\Notepad11-windows-x64.zip` — portable package with the full deployed Qt runtime (exe, DLLs, plugin directories).
- `releases\Notepad11-windows-x64-setup-7.26.14.exe` — Inno Setup installer built from `platforms\qt\setup.iss`. It uses a fixed `AppId`, `UsePreviousAppDir=yes`, and `CloseApplications=force` to upgrade/overwrite an existing installation in place, and silently removes older per-user installs with a different `AppId`.

### Win32 native edition (Windows)

Requires Visual Studio 2022 (toolset v143) or Visual Studio 2026 (toolset v145) with the Windows SDK. Run from the repository root in PowerShell:

```powershell
# Generate src\VersionEx.h and res\Notepad11.exe.conf.manifest from Versions\ templates
powershell -NoProfile -ExecutionPolicy Bypass -File Version.ps1

# Build x64 Release (or Win32 / x64_AVX2 / ARM64 with Build\BuildAll.cmd Release)
Build\Build_x64.cmd Release
```

The linked executable is written to `Bin\Release_x64_v143\Notepad11.exe` (`v145` on Visual Studio 2026), alongside `lng\` language resources and the `minipath.exe` / `np11encrypt.exe` companion tools. `Bin\` is git-ignored; `Build\scripts\Notepad11-native-setup.iss` can package this edition into a separate overwrite installer. After replacing `res\Notepad11.ico`, rebuild `src\Notepad11.vcxproj` with `/t:Rebuild` so the new icon is embedded.

## Configuration

Notepad11 uses a portable INI file for all settings. Press **Ctrl+F7** to open it directly in the editor.

- **UI settings** (`[Settings]`) — managed through Menu → Settings
- **Advanced settings** (`[Settings2]`) — edit manually; most require a restart
- **Status bar** (`[Statusbar Settings]`) — customize field layout, order, and width
- **Toolbar labels** (`[Toolbar Labels]`) — show function names next to icons

📖 **Full configuration reference:** [readme/config/Configuration.md](readme/config/Configuration.md)

🎨 **Schemas, styles & themes:** [readme/schema/CustomSchema.md](readme/schema/CustomSchema.md) — the layered override model, the style mini-language, `View → Customize Schemes` (**F12**), and how to export / import / collect custom themes.

📄 **File content flags** (`.LOG`, Emacs file variables, encoding tags, shebang lexer hint): [readme/config/FileContentFlags.md](readme/config/FileContentFlags.md) — markers you can put inside a file to control how Notepad11 opens or styles it.

## Command-Line Options

Notepad11 accepts a rich set of command-line switches inherited from Notepad2 / Notepad2-mod, plus several Notepad11-specific extensions. All switches are case-insensitive and may be prefixed with either `/` or `-`.

```bat
Notepad11.exe /utf8sig /crlf d:\temp\Test.txt        :: Open as UTF-8 BOM + CRLF
Notepad11.exe /g 250,5 src\Notepad11.c                :: Jump to line 250, column 5
Notepad11.exe /m TODO main.c                         :: Open and find first "TODO"
Notepad11.exe /b /i                                  :: Pasteboard mode, start in tray
                                                     :: (hold Ctrl during the brief
                                                     :: pre-minimize window to keep
                                                     :: the editor visible)
Notepad11.exe /v report.log                          :: Print silently and exit
Notepad11.exe /?                                     :: Built-in help dialog
```

Coverage at a glance:

- **File arguments & multi-file** — positional paths, `+`, `-`, `/y`, `/z`
- **Encoding** — `/ansi`, `/unicode`, `/unicodebe`, `/utf8`, `/utf8sig`, `/e <name>`
- **Line endings** — `/crlf`, `/cr`, `/lf`
- **Navigation & search** — `/g`, `/m` with regex / case / backslash modifiers
- **File watching** — `/l`, `/l0`, `/l1`
- **New documents** — `/q`, `/qs`, `/c`
- **Pasteboard / clipboard collector** — `/b` (with deferred-minimize and Ctrl-skip when combined with `/i`)
- **Lexers** — `/s`, `/d`, `/h`, `/x`
- **Window placement & behaviour** — `/p` (with presets), `/t`, `/i`, `/o`
- **Window reuse / single-instance** — `/n`, `/ns`, `/r`, `/rs`, `/rp`
- **Printing** — `/v`, `/vd`
- **INI & elevation** — `/f`, `/f0`, `/u`
- **Shell integration** — `appid=`, `sysmru=`

⌨️ **Full reference:** [readme/cmdln/CmdLnOptions.md](readme/cmdln/CmdLnOptions.md) — every switch with arguments, examples, persistence notes, and Notepad2/Notepad2-mod compatibility.

## Menus & Commands

User-facing description of every entry in Notepad11's menus and context menus, structured to mirror the in-app menu tree. Covers File, Edit, Search, View, Appearance, Settings, Help, plus the four context (right-click) menus — with the keyboard shortcut, behaviour notes, and links into the relevant deep-dive docs for each command.

📋 **Menu reference:** [readme/MenuEntriesAndCmds.md](readme/MenuEntriesAndCmds.md)

## File-Path Handling

How Notepad11 turns clickable links, selected text, and path-shaped tokens into real files — including bare paths with line specs (`file.c:42`, `file.c(42)`), `file:///` URLs, relative-path anchor rules (current document's directory → working directory), environment-variable expansion, and the two new selection commands **Open Containing Folder of Selection** / **Open File from Selection**.

🗂️ **File-path reference:** [readme/paths/FilePathHandling.md](readme/paths/FilePathHandling.md)

## Keyboard Shortcuts

Every key combination Notepad11 understands — file, editing, view, search, customization — grouped by menu, with Notepad2 → Notepad11 reassignments flagged.

⌨️ **Notepad11 shortcuts:** [readme/KeyboardShortcuts.md](readme/KeyboardShortcuts.md)
🗂️ **MiniPath shortcuts:** [readme/minipath/KeyboardShortcuts.md](readme/minipath/KeyboardShortcuts.md)

## FAQ

Common questions inherited from Notepad2 / Notepad2-mod, updated for Notepad11 — installation, portable settings, regex (PCRE2), encoding, file change notification, `.LOG` and Emacs file variables, replacing Windows Notepad, and more.

❓ **Frequently Asked Questions:** [readme/faq/FAQ.md](readme/faq/FAQ.md)

## Contributing

Contributions are welcome! Here's how to help:

1. **Report bugs** — [Open an issue](https://github.com/crisqifawei/notepad11/issues) with steps to reproduce
2. **Submit pull requests** — Fork the repo, create a feature branch, and submit a PR against `main`
3. **Translate** — Add or improve translations in the `language\` directory
4. **Spread the word** — Star the repo and share with others

For support, visit [notepad11.com/contact-us](https://notepad11.com/contact-us).

## Credits

Notepad11 builds upon the work of:

| Project | Author | Role |
|---------|--------|------|
| [Notepad2](https://www.flos-freeware.ch/notepad2.html) | Florian Balmer | Original editor |
| [Notepad2-mod](https://xhmikosr.github.io/notepad2-mod/) | XhmikosR | Extended fork |
| [Scintilla](https://www.scintilla.org/) 5.5.8 | Neil Hodgson | Editing component |
| [Lexilla](https://www.scintilla.org/Lexilla.html) 5.4.6 | Neil Hodgson | Syntax highlighting |
| [PCRE2](https://github.com/PCRE2Project/pcre2) 10.47 | PCRE2 Project | Regex engine |
| [TinyExpr++](https://blake-madden.github.io/tinyexpr-plusplus/) | Blake Madden | Expression evaluator |
| [uchardet](https://www.freedesktop.org/wiki/Software/uchardet/) | Mozilla / freedesktop | Encoding detection |
| Fugue Icons | Yusuke Kamiyamane | Toolbar icons |

## Reviews

- [Notepad11 is an advanced text editor that supports many programming languages](https://www.ghacks.net/2020/08/11/notepad11-is-an-advanced-text-editor-that-supports-many-programming-languages/) — gHacks
- [Notepad11 review on Nsane Forums](https://www.nsaneforums.com/topic/382910-guidereview-notepad11-is-an-advanced-text-editor-that-supports-many-programming-languages/) — Nsane Forums

## License

Notepad11 is licensed under the [BSD 3-Clause License](License.txt).

Copyright © 2008–2026 [Rizonesoft](https://rizonesoft.com). All rights reserved.

---

[![Sponsor](https://img.shields.io/badge/Sponsor-%E2%9D%A4-ea4aaa?style=flat-square&logo=github)](https://github.com/sponsors/notepad11)
[![Donate](https://img.shields.io/badge/Donate-PayPal-blue.svg?style=flat-square&logo=paypal)](https://www.paypal.com/donate/?hosted_button_id=7UGGCSDUZJPFE)
