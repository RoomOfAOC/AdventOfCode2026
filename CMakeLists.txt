cmake_minimum_required(VERSION 3.31 FATAL_ERROR)

if(WIN32)
    set(CMAKE_TOOLCHAIN_FILE "D:/vcpkg/scripts/buildsystems/vcpkg.cmake" CACHE INTERNAL "" FORCE)
endif()

project(AOC2026)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

function(addExe name)
    set(SRC_DIR ${CMAKE_CURRENT_SOURCE_DIR}/${name})
    file(GLOB_RECURSE src LIST_DIRECTORIES false CONFIGURE_DEPENDS ${SRC_DIR}/*.h ${SRC_DIR}/*.cpp)
    add_executable(${name} ${src})
endfunction()

addExe(day1)
addExe(day2)
addExe(day3)
addExe(day4)
addExe(day5)
addExe(day6)
addExe(day7)
addExe(day8)
addExe(day9)
addExe(day10)
addExe(day11)
addExe(day12)

find_package(Z3 CONFIG REQUIRED)
target_link_libraries(day7 PRIVATE z3::libz3)