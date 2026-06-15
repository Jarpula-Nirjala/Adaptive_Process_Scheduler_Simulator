cmake_minimum_required(VERSION 3.16)
project(abas_scheduler CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(MSVC)
    add_compile_options(/O2 /W4)
else()
    add_compile_options(-O2 -Wall -Wextra -pthread)
endif()

add_executable(abas_benchmark src/main.cpp src/benchmark.cpp)

if(NOT MSVC)
    target_link_libraries(abas_benchmark pthread)
endif()
