cmake_minimum_required(VERSION 3.16)
project(coreutils LANGUAGES CXX)

# C++ Standard
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)
FetchContent_Declare(
    CLI11
    GIT_REPOSITORY https://github.com/CLIUtils/CLI11.git
    GIT_TAG v2.7.2
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(CLI11)

# Output executables to <build_dir>/bin/<tool>
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")

# Automatically discover all tool subdirectories in src/
file(GLOB SUBDIRS CONFIGURE_DEPENDS
    LIST_DIRECTORIES true
    RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}/src"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*"
)

foreach(DIR ${SUBDIRS})
    if(IS_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/src/${DIR}")
        # Gather all .cpp files for this tool
        file(GLOB TOOL_SOURCES CONFIGURE_DEPENDS
            "${CMAKE_CURRENT_SOURCE_DIR}/src/${DIR}/*.cpp"
        )
        
        if(TOOL_SOURCES)
            add_executable(${DIR} ${TOOL_SOURCES})

            # Support both #include <common.h> and #include <ls/myheader.h>
            target_include_directories(${DIR} PRIVATE 
                "${CMAKE_CURRENT_SOURCE_DIR}/include"
                "${CMAKE_CURRENT_SOURCE_DIR}/src"
            )

            # Compiler warnings
            if(MSVC)
                target_compile_options(${DIR} PRIVATE /W4)
            else()
                target_compile_options(${DIR} PRIVATE -Wall -Wextra -Wpedantic)
            endif()
            target_link_libraries(${DIR} PRIVATE CLI11::CLI11)
            install(TARGETS ${DIR} RUNTIME DESTINATION bin)
        endif()
    endif()
endforeach()
