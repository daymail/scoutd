cmake_minimum_required(VERSION 3.16..3.28)
project("scout" VERSION 1.0 LANGUAGES C)

add_library(scout_log scout_log.c)
add_executable(scout scoutd.c)
target_link_libraries(scout scout_log)
