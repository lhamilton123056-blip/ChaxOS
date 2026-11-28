cmake_minimum_required(VERSION 3.10)
project(ChaxOS CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include_directories(${CMAKE_SOURCE_DIR})

# Módulos de cada subequipo (sin main ni tests)
file(GLOB MODULE_SOURCES
    common/*.cpp
    process/*.cpp
    cpu/*.cpp
    memory/*.cpp)

add_executable(chaxos main.cpp ${MODULE_SOURCES})
