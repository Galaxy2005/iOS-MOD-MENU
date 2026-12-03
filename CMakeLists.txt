cmake_minimum_required(VERSION 3.21)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_VISIBILITY_PRESET hidden)

if ("${CMAKE_SYSTEM_NAME}" STREQUAL "iOS" OR IOS)
    set(CMAKE_OSX_ARCHITECTURES "arm64")
endif()

project(iOS-Mod-Menu VERSION 1.0.0)

file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS src/*.cpp)
add_library(${PROJECT_NAME} SHARED ${SOURCES})

if (NOT DEFINED ENV{GEODE_SDK})
    message(FATAL_ERROR "Unable to find Geode SDK")
endif()

add_subdirectory($ENV{GEODE_SDK} ${CMAKE_CURRENT_BINARY_DIR}/geode)

# GDR2 replay reader and the official legacy GDR1 -> GDR2 converter.
CPMAddPackage("gh:maxnut/GDReplayFormat#gdr2")
CPMAddPackage("gh:maxnut/GDR-converter#71104a9e0ae9bee19f3fc4b784303fc2929eab9d")
target_link_libraries(${PROJECT_NAME} libGDR GDRconverter)

setup_geode_mod(${PROJECT_NAME})
