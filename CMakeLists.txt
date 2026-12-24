# SPDX-License-Identifier: GPL-3.0-or-later

cmake_minimum_required(VERSION 3.22)
project(MoonHalo VERSION 1.2.0
    DESCRIPTION "KDE Plasma tray controls for the BenQ RD280U rear light"
    LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)
include(GNUInstallDirs)
find_package(Qt6 6.7 REQUIRED COMPONENTS Widgets DBus LinguistTools)
find_package(KF6StatusNotifierItem REQUIRED)
find_package(KF6DBusAddons REQUIRED)

add_library(halo STATIC src/ddc.cpp src/process.cpp src/codec.cpp src/controller.cpp)
target_include_directories(halo PUBLIC src)
target_link_libraries(halo PUBLIC Qt6::Core)
add_library(panel STATIC src/panel.h src/panel.cpp)
target_link_libraries(panel PUBLIC halo Qt6::Widgets)
qt_add_lrelease(TS_FILES translations/moonhalo_de.ts QM_FILES_OUTPUT_VARIABLE translations)
function(embed_translations target)
    qt_add_resources(${target} languages PREFIX "/i18n"
        BASE "${CMAKE_CURRENT_BINARY_DIR}" FILES ${translations})
endfunction()

add_executable(moonhalo src/main.cpp)
target_compile_definitions(moonhalo PRIVATE MOONHALO_VERSION="${PROJECT_VERSION}")
embed_translations(moonhalo)
qt_add_resources(moonhalo icons PREFIX "/" BASE data FILES data/de.diylab.moonhalo.svg)
target_link_libraries(moonhalo PRIVATE panel KF6::StatusNotifierItem KF6::DBusAddons Qt6::DBus)
foreach(target halo panel moonhalo)
    target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
endforeach()

install(TARGETS moonhalo RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES LICENSE DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/moonhalo)
install(FILES data/de.diylab.moonhalo.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES data/de.diylab.moonhalo.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
