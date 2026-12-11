# Minimum CMake version needed.
cmake_minimum_required(VERSION 3.16)
# Project name and version.
project(MDNova VERSION 1.1.0 LANGUAGES CXX)

# Let CMake run Qt's code generators automatically: moc (signals and slots), rcc
# (images.qrc) and uic (.ui files).
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOUIC_SEARCH_PATHS ${CMAKE_CURRENT_SOURCE_DIR}/ui)
# Add the source and build folders to the include path, so our own headers and the generated
# ui_*.h files are found.
set(CMAKE_INCLUDE_CURRENT_DIR ON)

# Compile as C++17 and fail if the compiler does not support it.
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# If no build type was chosen, build in Release mode (optimized).
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Compilación type" FORCE)
endif()

# Find Qt 6 with the Widgets (GUI) and Sql (database access) modules.
find_package(Qt6 REQUIRED COMPONENTS Widgets Sql)

# The program and all its sources.
add_executable(MDNova
    src/main.cpp
    src/mainwindow.cpp
    src/notetreewidget.cpp
    src/databasemanager.cpp
    src/markdownhighlighter.cpp
    src/about.cpp
    src/settings.cpp

    include/mainwindow.h
    include/notetreewidget.h
    include/databasemanager.h
    include/markdownhighlighter.h
    include/about.h
    include/settings.h

    ui/mainwindow.ui
    ui/about.ui
    ui/settings.ui

    resources/images.qrc
)

# Let the compiler find our headers in include
target_include_directories(MDNova PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)

# Link the program with the Qt libraries.
target_link_libraries(MDNova PRIVATE Qt6::Widgets Qt6::Sql)

# Define APP_VERSION as a string macro ("1.1.0") that C++ code can use (see main.cpp).
target_compile_definitions(MDNova PRIVATE APP_VERSION=\"${PROJECT_VERSION}\")


# Installation rules (also used by cpack to build the .deb).
include(GNUInstallDirs)

# The installed executable is called 'mdnova' (lowercase).
set_target_properties(MDNova PROPERTIES OUTPUT_NAME mdnova)
# Install the executable into bin/.
install(TARGETS MDNova RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})

# Menu entry (.desktop file), so the app appears in the desktop's application menu.
install(FILES packaging/mdnova.desktop
        DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
# License file required by Debian packages (/usr/share/doc/mdnova/copyright).
install(FILES packaging/copyright
        DESTINATION ${CMAKE_INSTALL_DATADIR}/doc/mdnova)
        
# Debian requires the changelog compressed as changelog.gz, written in Debian changelog
# format. gzip is needed to create it.
find_program(GZIP_EXECUTABLE gzip)
if(NOT GZIP_EXECUTABLE)
    message(FATAL_ERROR "Se necesita gzip para generar changelog.gz")
endif()
# Compress packaging/changelog into the build folder when CMake configures the project.
execute_process(
    COMMAND ${GZIP_EXECUTABLE} -9nc ${CMAKE_SOURCE_DIR}/packaging/changelog
    OUTPUT_FILE ${CMAKE_BINARY_DIR}/changelog.gz)
# Run CMake again automatically when the changelog changes.
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS packaging/changelog)

# Install the compressed changelog next to the copyright file.
install(FILES ${CMAKE_BINARY_DIR}/changelog.gz
        DESTINATION ${CMAKE_INSTALL_DATADIR}/doc/mdnova)

# Install the app icon in every standard size into the hicolor icon theme, renamed to
# mdnova.png so the .desktop file can refer to it as 'mdnova'.
foreach(size 16 24 32 48 64 128 256 512)
    set(icon_file "${CMAKE_CURRENT_SOURCE_DIR}/resources/images/mdnova-${size}.png")
    if(EXISTS "${icon_file}")
        install(FILES "${icon_file}"
                DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/${size}x${size}/apps
                RENAME mdnova.png)
    endif()
endforeach()

# Debian package (.deb) settings.
set(CPACK_GENERATOR "DEB")
set(CPACK_PACKAGE_NAME "mdnova")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
# Short and long package descriptions, shown by apt and software centers.
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY
    "Markdown note-taking app with a hierarchical note tree")
set(CPACK_PACKAGE_DESCRIPTION
    "MDNova is a desktop app for writing and organizing notes in Markdown. \
Notes live in a tree you can nest and reorder, the editor highlights Markdown \
syntax, and everything is stored in a single local SQLite file.")
# Package maintainer (required by the DEB generator).
set(CPACK_PACKAGE_CONTACT "Favio Massei <actionisvital@gmail.com>")

# Debian package section (category).
set(CPACK_DEBIAN_PACKAGE_SECTION "editors")
# Use the standard Debian file name: mdnova_<version>_<architecture>.deb
set(CPACK_DEBIAN_FILE_NAME DEB-DEFAULT)
# Strip debug symbols from the binaries inside the package (lintian reports unstripped
# binaries as an error).
set(CPACK_STRIP_FILES ON)

# Detect the shared-library dependencies (Qt and others) automatically from the executable.
set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
# Dependencies that cannot be detected automatically because they are plugins loaded at
# runtime: the SQLite driver for Qt and the SVG support used by the icons.
set(CPACK_DEBIAN_PACKAGE_DEPENDS "libqt6sql6-sqlite, libqt6svg6")

# Must come last: it reads all the CPACK_* variables set above.
include(CPack)
