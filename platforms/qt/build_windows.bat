@echo off
setlocal
REM ============================================================
REM  Windows 构建脚本 - Notepad11 (Qt6 + QScintilla)
REM
REM  前置条件:
REM    - 已安装 Qt6 (MSVC 或 MinGW)
REM    - 已安装 QScintilla (Qt6 版), 见下方 QSCINTILLA_ROOT
REM    - CMake >= 3.21 与 C++17 编译器在 PATH 中
REM
REM  可通过环境变量覆盖默认值 (或直接修改下面的默认值):
REM    QTDIR             Qt6 安装前缀, 如 C:\Qt\6.7.2\msvc2019_64
REM    QSCINTILLA_ROOT   QScintilla 安装前缀 (含 include\Qsci 与 lib)
REM    BUILD_TYPE        Release (默认) / Debug
REM    BUILD_DIR         构建输出目录 (默认: build-windows)
REM
REM  获取 QScintilla (Qt6):
REM    - vcpkg:  vcpkg install qscintilla:x64-windows
REM              然后 set QSCINTILLA_ROOT=%VCPKG_ROOT%\installed\x64-windows
REM    - 源码:  https://www.riverbankcomputing.com/software/qscintilla
REM              用 qmake 编译后 set QSCINTILLA_ROOT=<安装前缀>
REM ============================================================

set "SRC_DIR=%~dp0"
set "SRC_DIR=%SRC_DIR:~0,-1%"

if "%BUILD_TYPE%"=="" set "BUILD_TYPE=Release"
if "%BUILD_DIR%"=="" set "BUILD_DIR=%SRC_DIR%\build-windows"

if "%QTDIR%"=="" (
    echo [ERROR] 未设置 QTDIR, 请指向 Qt6 安装前缀, 例如:
    echo         set QTDIR=C:\Qt\6.7.2\msvc2019_64
    goto :fail
)

if "%QSCINTILLA_ROOT%"=="" (
    echo [ERROR] 未设置 QSCINTILLA_ROOT, 请指向 QScintilla Qt6 安装前缀, 例如:
    echo         set QSCINTILLA_ROOT=C:\vcpkg\installed\x64-windows
    echo         或用 qmake 编译 QScintilla 源码后指向其安装目录
    goto :fail
)

echo ============================================
echo  Building Notepad11 for Windows
echo ============================================

echo [1/3] Configuring with CMake...
cmake -S "%SRC_DIR%" -B "%BUILD_DIR%" ^
    -DCMAKE_PREFIX_PATH="%QTDIR%" ^
    -DQSCINTILLA_ROOT="%QSCINTILLA_ROOT%" ^
    -DCMAKE_BUILD_TYPE=%BUILD_TYPE%
if errorlevel 1 goto :fail

echo [2/3] Building...
cmake --build "%BUILD_DIR%" --config %BUILD_TYPE%
if errorlevel 1 goto :fail

echo [3/3] Deploying Qt runtime (windeployqt)...

REM 定位 exe: 单配置 generator 输出到 BUILD_DIR, 多配置 (Visual Studio)
REM generator 输出到 BUILD_DIR\<CONFIG>.
set "EXE="
if exist "%BUILD_DIR%\Notepad11.exe" set "EXE=%BUILD_DIR%\Notepad11.exe"
if exist "%BUILD_DIR%\%BUILD_TYPE%\Notepad11.exe" set "EXE=%BUILD_DIR%\%BUILD_TYPE%\Notepad11.exe"

if "%EXE%"=="" (
    echo [WARN] 未找到 Notepad11.exe, 跳过部署.
    goto :done
)

for %%i in ("%EXE%") do set "EXE_DIR=%%~dpi"

if exist "%QTDIR%\bin\windeployqt.exe" (
    if "%BUILD_TYPE%"=="Debug" (
        "%QTDIR%\bin\windeployqt.exe" --debug "%EXE%"
    ) else (
        "%QTDIR%\bin\windeployqt.exe" --release "%EXE%"
    )
) else (
    echo [WARN] 未找到 %QTDIR%\bin\windeployqt.exe, 请手动运行 windeployqt.
)

REM QScintilla 不是 Qt 库, windeployqt 不会复制其 DLL, 手动复制.
set "QSCI_DLL="
if "%BUILD_TYPE%"=="Debug" (
    if exist "%QSCINTILLA_ROOT%\bin\qscintilla2_qt6d.dll" set "QSCI_DLL=%QSCINTILLA_ROOT%\bin\qscintilla2_qt6d.dll"
    if exist "%QSCINTILLA_ROOT%\lib\qscintilla2_qt6d.dll" set "QSCI_DLL=%QSCINTILLA_ROOT%\lib\qscintilla2_qt6d.dll"
) else (
    if exist "%QSCINTILLA_ROOT%\bin\qscintilla2_qt6.dll" set "QSCI_DLL=%QSCINTILLA_ROOT%\bin\qscintilla2_qt6.dll"
    if exist "%QSCINTILLA_ROOT%\lib\qscintilla2_qt6.dll" set "QSCI_DLL=%QSCINTILLA_ROOT%\lib\qscintilla2_qt6.dll"
)

if "%QSCI_DLL%"=="" (
    echo [WARN] 未找到 QScintilla 的 DLL, 请手动复制 qscintilla2_qt6*.dll 到:
    echo        %EXE_DIR%
) else (
    copy /y "%QSCI_DLL%" "%EXE_DIR%"
)

REM windeployqt 不复制 MinGW 运行库; MSYS2 构建时手动补齐.
for %%R in (libgcc_s_seh-1.dll libstdc++-6.dll libwinpthread-1.dll) do (
    if exist "%QTDIR%\bin\%%R" copy /y "%QTDIR%\bin\%%R" "%EXE_DIR%" >nul
)

:done
echo.
echo ============================================
echo  Build SUCCESS!
echo  Output: %EXE%
echo ============================================
pause
exit /b 0

:fail
echo.
echo ============================================
echo  Build FAILED!
echo ============================================
pause
exit /b 1
