cmake_minimum_required(VERSION 3.16)
project(cfminimal LANGUAGES CXX)

if(NOT DEFINED CMAKE_CXX_STANDARD)
    set(CMAKE_CXX_STANDARD 14)
endif()
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CFMINIMAL_SOURCES
    source/AbstractRangeManager.cpp
    source/util.cpp
    source/CF/CFArray.cpp
    source/CF/CFAttributedString.cpp
    source/CF/CFBoolean.cpp
    source/CF/CFDictionary.cpp
    source/CF/CFMisc.cpp
    source/CF/CFMutableArray.cpp
    source/CF/CFMutableAttributedString.cpp
    source/CF/CFMutableDictionary.cpp
    source/CF/CFMutableString.cpp
    source/CF/CFNumber.cpp
    source/CF/CFObject.cpp
    source/CF/CFString.cpp
    source/CF/CFURL.cpp
)

set(CFMINIMAL_HEADERS
    source/AbstractRangeManager.h
    source/cfminimal.h
    source/util.h
    source/CF/CFArray.h
    source/CF/CFAttributedString.h
    source/CF/CFBoolean.h
    source/CF/CFDictionary.h
    source/CF/CFMisc.h
    source/CF/CFMutableArray.h
    source/CF/CFMutableAttributedString.h
    source/CF/CFMutableDictionary.h
    source/CF/CFMutableString.h
    source/CF/CFNumber.h
    source/CF/CFObject.h
    source/CF/CFString.h
    source/CF/CFTypes.h
    source/CF/CFURL.h
)

add_library(cfminimal STATIC
    ${CFMINIMAL_SOURCES}
    ${CFMINIMAL_HEADERS}
)
add_library(cfminimal::cfminimal ALIAS cfminimal)

target_include_directories(cfminimal
    PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/source"
)

target_compile_features(cfminimal PUBLIC cxx_std_14)

set_target_properties(cfminimal PROPERTIES
    CXX_EXTENSIONS OFF
    POSITION_INDEPENDENT_CODE ON # required when linking statically into shared libraries (e.g. OpenDL)
)

if(WIN32)
    target_compile_definitions(cfminimal PRIVATE
        UNICODE
        _UNICODE
        WIN32_LEAN_AND_MEAN
    )
endif()

if(MSVC)
    target_compile_options(cfminimal PRIVATE
        /W3
        /permissive-
        /utf-8
    )
endif()

source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}/source" FILES
    ${CFMINIMAL_SOURCES}
    ${CFMINIMAL_HEADERS}
)
