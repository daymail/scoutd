cmake_minimum_required(VERSION 3.16..3.28)
project("scoutd" VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(PLUG_INSTALL_DIR "/usr/lib/scoutd/modules" CACHE STRING "Plugin install directory")

find_package(Qt6 6.9 REQUIRED COMPONENTS Core DBus Sql Gui)
qt_standard_project_setup()

add_executable(scoutd scoutd.cc)

target_sources(scoutd PRIVATE scoutmanager.h scoutmodule.h)

set_target_properties(scoutd PROPERTIES AUTOMOC ON)

target_link_libraries(scoutd PRIVATE
    Qt::Core
    Qt::DBus
    Qt::Sql
    Qt::Gui
)

add_subdirectory(plugins)
