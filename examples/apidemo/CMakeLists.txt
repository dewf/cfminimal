cmake_minimum_required(VERSION 3.20)
project(apidemo LANGUAGES CXX)

if(NOT DEFINED CMAKE_CXX_STANDARD)
    set(CMAKE_CXX_STANDARD 23)
endif()
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/../.." "${CMAKE_CURRENT_BINARY_DIR}/cfminimal")

add_executable(apidemo
    source/apidemo.cpp
)

target_link_libraries(apidemo PRIVATE cfminimal::cfminimal)

if(MSVC)
    target_compile_options(apidemo PRIVATE
        /W3
        /permissive-
        /utf-8
    )
endif()

set_property(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}" PROPERTY VS_STARTUP_PROJECT apidemo)
