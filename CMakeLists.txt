cmake_minimum_required(VERSION 3.10)
project(ChaxOS CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# process/ y process/tools: para que main.cpp y la prueba de integracion encuentren Pcb.h, StubMmu.h, etc.
include_directories(${CMAKE_SOURCE_DIR} ${CMAKE_SOURCE_DIR}/process ${CMAKE_SOURCE_DIR}/process/tools)

# Módulos de cada subequipo (sin main ni tests)
file(GLOB MODULE_SOURCES
    common/*.cpp
    process/*.cpp
    cpu/*.cpp
    memory/*.cpp)

add_executable(chaxos main.cpp ${MODULE_SOURCES})

# Prueba de integracion (PCB + CPU + memoria). Correr desde la raiz del repositorio.
add_executable(test_integration tests/test_integration.cpp ${MODULE_SOURCES})
