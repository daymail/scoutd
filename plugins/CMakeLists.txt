set(PLUGIN_LIB_DIR "/usr/lib/scoutd/modules" CACHE STRING "Plugin library install directory")

add_library(wallscout SHARED
    wallscout.h
    wallscout.cpp
    sysinfo.h
    sysinfo.cpp
    filewatcher.h
)

find_package(OpenCV REQUIRED)

target_link_libraries(wallscout PRIVATE
    Qt::Core
    Qt::Sql
    Qt::Gui
    ${OpenCV_LIBRARIES}
)

set_target_properties(wallscout PROPERTIES PREFIX "lib")

install(TARGETS wallscout LIBRARY DESTINATION ${PLUGIN_LIB_DIR})
