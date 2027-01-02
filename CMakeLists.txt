cmake_minimum_required(VERSION 3.16)
project(remapforge VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20) # c++ version
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON) # compile_commands.json

include(GNUInstallDirs)

find_package(PkgConfig REQUIRED)
find_package(nlohmann_json REQUIRED)
pkg_check_modules(GTKMM REQUIRED IMPORTED_TARGET gtkmm-4.0)
pkg_check_modules(APPINDICATOR REQUIRED IMPORTED_TARGET ayatana-appindicator-glib)
pkg_check_modules(EVDEV REQUIRED IMPORTED_TARGET libevdev)
pkg_check_modules(UDEV REQUIRED IMPORTED_TARGET libudev)
pkg_check_modules(READLINE REQUIRED IMPORTED_TARGET readline)

set(SOURCES
    src/main.cpp

    src/core/args_parser.cpp
    src/core/cli.cpp
    src/core/config_loader.cpp
    src/core/constants.cpp
    src/core/device_handler.cpp
    src/core/output_parser.cpp
    src/core/remapper.cpp
    src/core/tray.cpp

    src/ui/error_window.cpp
    src/ui/main_window.cpp
    src/ui/settings_window.cpp

    src/utils/logger.cpp
    src/utils/ui_helper.cpp
)

# executable
add_executable(${PROJECT_NAME} ${SOURCES})

# gresource
find_program(GLIB_COMPILE_RESOURCES glib-compile-resources)
if(GLIB_COMPILE_RESOURCES)
    set(GRESOURCE_XML ${CMAKE_CURRENT_SOURCE_DIR}/assets/resources.gresource.xml)
    set(GRESOURCE_C ${CMAKE_CURRENT_BINARY_DIR}/resources.c)

    add_custom_command(
        OUTPUT ${GRESOURCE_C}
        COMMAND ${GLIB_COMPILE_RESOURCES}
            --target=${GRESOURCE_C}
            --generate-source
            --sourcedir=${CMAKE_CURRENT_SOURCE_DIR}/assets
            ${GRESOURCE_XML}
        DEPENDS ${GRESOURCE_XML}
                ${CMAKE_CURRENT_SOURCE_DIR}/assets/default_config.json
        VERBATIM
    )

    add_library(resources OBJECT ${GRESOURCE_C})
    target_link_libraries(resources PRIVATE PkgConfig::GTKMM)
    target_sources(${PROJECT_NAME} PRIVATE $<TARGET_OBJECTS:resources>)
else()
    message(FATAL_ERROR "glib-compile-resources not found! Install glib2 or glib2-devel.")
endif()

# caching
find_program(CCACHE_PROGRAM ccache)
if(CCACHE_PROGRAM)
    set(CMAKE_CXX_COMPILER_LAUNCHER "${CCACHE_PROGRAM}")
    set(CMAKE_C_COMPILER_LAUNCHER "${CCACHE_PROGRAM}")
    message(STATUS "Using ccache: ${CCACHE_PROGRAM}")
endif()

target_include_directories(${PROJECT_NAME} PRIVATE src)

target_link_libraries(${PROJECT_NAME} PRIVATE
    PkgConfig::GTKMM
    PkgConfig::APPINDICATOR
    nlohmann_json::nlohmann_json
    PkgConfig::EVDEV
    PkgConfig::UDEV
    PkgConfig::READLINE
)

target_precompile_headers(${PROJECT_NAME} PRIVATE
    <gtkmm.h>
    <ayatana-appindicator.h>
    <giomm.h>
    <glibmm.h>
    <nlohmann/json.hpp>
    <libevdev/libevdev.h>
    <libevdev/libevdev-uinput.h>
    <libudev.h>
)

# variables
target_compile_definitions(${PROJECT_NAME} PRIVATE
    PROJECT_ROOT_DIR="${CMAKE_CURRENT_SOURCE_DIR}"
    PROJECT_NAME="${PROJECT_NAME}"
    PROJECT_GENERIC_NAME="RemapForge"
    PROJECT_VERSION="${PROJECT_VERSION}"
    PROJECT_BUILD_TYPE="${CMAKE_BUILD_TYPE}"
)

# bin program installment
install(TARGETS ${PROJECT_NAME}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

# .desktop file installment
install(FILES
  assets/${PROJECT_NAME}.desktop
    DESTINATION ${CMAKE_INSTALL_DATADIR}/applications
)
