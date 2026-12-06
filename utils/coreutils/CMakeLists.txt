cmake_minimum_required(VERSION 3.16)
project(coreutils LANGUAGES CXX)

# C++ Standard
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Output executables to <build_dir>/bin/<tool>
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")

# Automatically discover all tool subdirectories in src/
file(GLOB SUBDIRS RELATIVE "${CMAKE_SOURCE_DIR}/src" "${CMAKE_SOURCE_DIR}/src/*")

foreach(DIR ${SUBDIRS})
    if(IS_DIRECTORY "${CMAKE_SOURCE_DIR}/src/${DIR}")
        # Gather all .cpp files for this tool
        file(GLOB TOOL_SOURCES "${CMAKE_SOURCE_DIR}/src/${DIR}/*.cpp")
        
        if(TOOL_SOURCES)
            add_executable(${DIR} ${TOOL_SOURCES})

            # Support both #include <common.h> and #include <ls/myheader.h>
            target_include_directories(${DIR} PRIVATE 
                "${CMAKE_SOURCE_DIR}/include"
                "${CMAKE_SOURCE_DIR}/src"
            )

            # Compiler warnings
            if(MSVC)
                target_compile_options(${DIR} PRIVATE /W4)
            else()
                target_compile_options(${DIR} PRIVATE -Wall -Wextra -Wpedantic)
            endif()
        endif()
    endif()
endforeach()
