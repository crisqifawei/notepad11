cmake_minimum_required(VERSION 3.21)
project(Notepad11 VERSION 7.26.15 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Network Svg PrintSupport)

# ---------------------------------------------------------------------------
# QScintilla (Qt6)
# ---------------------------------------------------------------------------
# QScintilla ships no CMake package config, so locate it manually.
# Point QSCINTILLA_ROOT at the install prefix that contains both
#   include/Qsci/qsciscintilla.h   and   lib/qscintilla2_qt6*
#   macOS (Homebrew):  auto-detected under /opt/homebrew or /usr/local
#   Windows (vcpkg):   -DQSCINTILLA_ROOT=<vcpkg>/installed/x64-windows
#   Windows (source):  build with qmake, then -DQSCINTILLA_ROOT=<prefix>
#   Linux:             auto-detected under /usr
# ---------------------------------------------------------------------------
set(QSCINTILLA_ROOT "" CACHE PATH "QScintilla Qt6 install prefix")

find_path(QSCINTILLA_INCLUDE_DIR Qsci/qsciscintilla.h
    HINTS ${QSCINTILLA_ROOT}
    PATH_SUFFIXES include
    PATHS
        /opt/homebrew/include
        /usr/local/include
        /usr/include
)

find_library(QSCINTILLA_LIBRARY
    NAMES qscintilla2_qt6 qscintilla2_qt6d
    HINTS ${QSCINTILLA_ROOT}
    PATH_SUFFIXES lib
    PATHS
        /opt/homebrew/lib
        /usr/local/lib
        /usr/lib
)

if(NOT QSCINTILLA_INCLUDE_DIR OR NOT QSCINTILLA_LIBRARY)
    message(FATAL_ERROR
        "QScintilla (Qt6) not found. Set QSCINTILLA_ROOT to its install prefix:\n"
        "  macOS:   brew install qscintilla2\n"
        "  Windows: -DQSCINTILLA_ROOT=C:/path/to/qscintilla (see build_windows.bat)\n"
        "  Linux:   install libqscintilla2-qt6-dev")
endif()

set(NOTEPAD11_SOURCES
    src/main.cpp
    src/MainWindow.cpp
    src/MainWindow.h
    src/FindReplaceDialog.cpp
    src/FindReplaceDialog.h
    src/TextOps.cpp
    src/TextOps.h
    src/UpdateChecker.cpp
    src/UpdateChecker.h
)

if(APPLE)
    configure_file(assets/Info.plist.in ${CMAKE_BINARY_DIR}/Info.plist @ONLY)
    qt_add_executable(Notepad11 MACOSX_BUNDLE
        ${NOTEPAD11_SOURCES}
        assets/Notepad11.icns
        resources.qrc
    )

    set_source_files_properties(assets/Notepad11.icns PROPERTIES
        MACOSX_PACKAGE_LOCATION "Resources")

    set_target_properties(Notepad11 PROPERTIES
        MACOSX_BUNDLE_BUNDLE_NAME "Notepad11"
        MACOSX_BUNDLE_GUI_IDENTIFIER "com.notepad11.Notepad11"
        MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
        MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
        MACOSX_BUNDLE_ICON_FILE "Notepad11.icns"
        MACOSX_BUNDLE_INFO_PLIST "${CMAKE_BINARY_DIR}/Info.plist"
    )

    install(TARGETS Notepad11 BUNDLE DESTINATION .)
else()
    # Windows/Linux: WIN32 builds a GUI-subsystem executable (no console window)
    # on Windows and is a no-op elsewhere.
    qt_add_executable(Notepad11 WIN32
        ${NOTEPAD11_SOURCES}
        resources.qrc
    )

    # Windows: embed logo.ico as the executable icon via the resource script.
    if(WIN32)
        target_sources(Notepad11 PRIVATE assets/logo.rc)
    endif()
endif()

target_compile_definitions(Notepad11 PRIVATE APP_VERSION="${PROJECT_VERSION}")
target_include_directories(Notepad11 PRIVATE ${QSCINTILLA_INCLUDE_DIR})
target_link_libraries(Notepad11 PRIVATE Qt6::Widgets Qt6::Network Qt6::Svg Qt6::PrintSupport ${QSCINTILLA_LIBRARY})

# Unit tests for the UI-independent text/encoding helpers (src/TextOps.*).
option(NOTEPAD11_BUILD_TESTS "Build Notepad11 Qt unit tests" OFF)
if(NOTEPAD11_BUILD_TESTS)
    find_package(Qt6 REQUIRED COMPONENTS Test)
    enable_testing()
    qt_add_executable(TextOpsTest tests/TextOpsTest.cpp src/TextOps.cpp src/TextOps.h)
    target_include_directories(TextOpsTest PRIVATE src)
    target_link_libraries(TextOpsTest PRIVATE Qt6::Core Qt6::Test)
    add_test(NAME TextOpsTest COMMAND TextOpsTest)
endif()
