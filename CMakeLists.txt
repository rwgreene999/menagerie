cmake_minimum_required(VERSION 3.21)

project(menagerie VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

option(MENAGERIE_BUILD_TESTS "Build the Menagerie core tests" ON)
option(MENAGERIE_WARNINGS "Enable extra compiler warnings" ON)

find_package(Qt6 6.2 REQUIRED COMPONENTS Core Gui Widgets)

# ---------------------------------------------------------------------------
# Core library: settings, colours, simulation.  No widgets, so the boids code
# can be tested headlessly and reused by another front end.
# ---------------------------------------------------------------------------
add_library(menagerie_core STATIC
    src/MenagerieSettings.h
    src/MenagerieSettings.cpp
    src/ColorPalette.h
    src/ColorPalette.cpp
    src/AppConfig.h
    src/AppConfig.cpp
    src/core/Vec2.h
    src/sim/SpatialGrid.h
    src/sim/SpatialGrid.cpp
    src/sim/Murmuration.h
    src/sim/Murmuration.cpp
    src/sim/MenagerieSimulation.h
    src/sim/MenagerieSimulation.cpp
)

target_include_directories(menagerie_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(menagerie_core PUBLIC
    Qt6::Core
    Qt6::Gui
)

# ---------------------------------------------------------------------------
# Application
# ---------------------------------------------------------------------------
add_executable(menagerie
    src/main.cpp
    src/CommandLine.h
    src/CommandLine.cpp
    src/render/SpriteAtlas.h
    src/render/SpriteAtlas.cpp
    src/ui/MenagerieWidget.h
    src/ui/MenagerieWidget.cpp
    src/ui/OptionsDialog.h
    src/ui/OptionsDialog.cpp
    src/ui/MainWindow.h
    src/ui/MainWindow.cpp
    resources.qrc
)

target_link_libraries(menagerie PRIVATE
    menagerie_core
    Qt6::Widgets
)

target_compile_definitions(menagerie PRIVATE
    MENAGERIE_VERSION="${PROJECT_VERSION}"
)

if(MENAGERIE_WARNINGS)
    foreach(target menagerie menagerie_core)
        if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
            target_compile_options(${target} PRIVATE
                -Wall -Wextra -Wpedantic -Wshadow
                -Wno-unused-parameter
            )
        endif()
    endforeach()
endif()

# ---------------------------------------------------------------------------
# Tests
# ---------------------------------------------------------------------------
if(MENAGERIE_BUILD_TESTS)
    enable_testing()

    add_executable(menagerie_tests
        tests/test_core.cpp
        src/render/SpriteAtlas.h
        src/render/SpriteAtlas.cpp
        resources.qrc
    )
    target_link_libraries(menagerie_tests PRIVATE menagerie_core Qt6::Gui)
    add_test(NAME menagerie_core COMMAND menagerie_tests)
endif()

# ---------------------------------------------------------------------------
# Installation and packaging
# ---------------------------------------------------------------------------
include(GNUInstallDirs)

install(TARGETS menagerie
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

install(FILES packaging/menagerie.desktop
    DESTINATION ${CMAKE_INSTALL_DATADIR}/applications
)

install(FILES assets/icons/menagerie.svg
    DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps
)

foreach(icon_size 16 24 32 48 64 128 256)
    install(FILES assets/icons/png/menagerie-${icon_size}.png
        DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/${icon_size}x${icon_size}/apps
        RENAME menagerie.png
    )
endforeach()

install(FILES README.md
    DESTINATION ${CMAKE_INSTALL_DOCDIR}
)

install(FILES docs/screenshot.png
    DESTINATION ${CMAKE_INSTALL_DOCDIR}/docs
)

set(CPACK_PACKAGE_NAME "menagerie")
set(CPACK_PACKAGE_VENDOR "Misty Mountain Group")
set(CPACK_PACKAGE_CONTACT "Misty Mountain Group")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY
    "Interactive murmuration of birds, bats, fish or dots that follows the mouse")
set(CPACK_PACKAGE_DESCRIPTION
    "Menagerie draws between 10 and 5000 members that follow the mouse, avoid each other like a murmuration, gather when the mouse moves quickly, and periodically choose a new group movement pattern. Choose birds, bats, fish or small dots. Click inside the window for options.")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_GENERATOR "DEB")
set(CPACK_DEBIAN_PACKAGE_MAINTAINER "Misty Mountain Group")
set(CPACK_DEBIAN_PACKAGE_SECTION "games")
set(CPACK_DEBIAN_PACKAGE_PRIORITY "optional")

# shlibdeps would pick up the Ubuntu 24.04 't64' package names, which do not
# exist on older releases.  These alternatives let the same .deb install on
# both the pre-t64 and post-t64 Qt 6 packaging schemes.
set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS OFF)
set(CPACK_DEBIAN_PACKAGE_DEPENDS
    "libc6 (>= 2.34), libstdc++6 (>= 11), libqt6core6 (>= 6.2) | libqt6core6t64 (>= 6.2), libqt6gui6 (>= 6.2) | libqt6gui6t64 (>= 6.2), libqt6widgets6 (>= 6.2) | libqt6widgets6t64 (>= 6.2), qt6-qpa-plugins, libxkbcommon0, libgl1")

set(CPACK_PACKAGE_EXECUTABLES "menagerie" "Menagerie")
set(CPACK_CREATE_DESKTOP_LINKS "menagerie")
set(CPACK_STRIP_FILES ON)

include(CPack)

# ---------------------------------------------------------------------------
# Optional single-file portable bundle
# ---------------------------------------------------------------------------
add_custom_target(portable
    COMMAND ${CMAKE_COMMAND} -E env
        MENAGERIE_BINARY=$<TARGET_FILE:menagerie>
        MENAGERIE_VERSION=${PROJECT_VERSION}
        MENAGERIE_BUILD_DIR=${CMAKE_CURRENT_BINARY_DIR}
        bash ${CMAKE_CURRENT_SOURCE_DIR}/packaging/make-portable.sh
    DEPENDS menagerie
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
    COMMENT "Creating a single-file portable Menagerie bundle"
    VERBATIM
)
