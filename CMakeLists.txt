cmake_minimum_required(VERSION 3.16)
project(inputforge VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20) # c++ version
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON) # compile_commands.json

include(GNUInstallDirs)

find_package(PkgConfig REQUIRED)
pkg_check_modules(GTKMM REQUIRED IMPORTED_TARGET gtkmm-3.0)
pkg_check_modules(APPINDICATOR REQUIRED IMPORTED_TARGET ayatana-appindicator3-0.1)

set(SOURCES
    src/main.cpp
)

# executable
add_executable(${PROJECT_NAME} ${SOURCES})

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
)

target_precompile_headers(${PROJECT_NAME} PRIVATE
    <gtkmm.h>
)

# variables
target_compile_definitions(${PROJECT_NAME} PRIVATE
    PROJECT_ROOT_DIR="${CMAKE_CURRENT_SOURCE_DIR}"
    PROJECT_NAME="${PROJECT_NAME}"
    PROJECT_GENERIC_NAME="InputForge"
    PROJECT_VERSION="${PROJECT_VERSION}"
    PROJECT_BUILD_TYPE="${CMAKE_BUILD_TYPE}"
)

# bin program installment
install(TARGETS ${PROJECT_NAME}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

# .desktop file installment
install(FILES
    assets/inputforge.desktop
    DESTINATION ${CMAKE_INSTALL_DATADIR}/applications
)
