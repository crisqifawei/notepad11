cmake_minimum_required(VERSION 3.21)
project(Notepad11 VERSION 7.26.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

# QScintilla ships no CMake package config; locate the Homebrew Qt6 build manually.
find_path(QSCINTILLA_INCLUDE_DIR Qsci/qsciscintilla.h
    PATHS /opt/homebrew/include /usr/local/include)
find_library(QSCINTILLA_LIBRARY NAMES qscintilla2_qt6
    PATHS /opt/homebrew/lib /usr/local/lib)

if(NOT QSCINTILLA_INCLUDE_DIR OR NOT QSCINTILLA_LIBRARY)
    message(FATAL_ERROR
        "QScintilla (Qt6) not found. Install it with: brew install qscintilla2")
endif()

qt_add_executable(Notepad11 MACOSX_BUNDLE
    src/main.cpp
    src/MainWindow.cpp
    src/MainWindow.h
    src/FindReplaceDialog.cpp
    src/FindReplaceDialog.h
    assets/Notepad11.icns
)

target_include_directories(Notepad11 PRIVATE ${QSCINTILLA_INCLUDE_DIR})
target_link_libraries(Notepad11 PRIVATE Qt6::Widgets ${QSCINTILLA_LIBRARY})

set_source_files_properties(assets/Notepad11.icns PROPERTIES
    MACOSX_PACKAGE_LOCATION "Resources")

set_target_properties(Notepad11 PROPERTIES
    MACOSX_BUNDLE_BUNDLE_NAME "Notepad11"
    MACOSX_BUNDLE_GUI_IDENTIFIER "com.notepad11.Notepad11"
    MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
    MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
    MACOSX_BUNDLE_ICON_FILE "Notepad11.icns"
)

install(TARGETS Notepad11 BUNDLE DESTINATION .)
