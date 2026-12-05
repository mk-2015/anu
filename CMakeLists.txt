cmake_minimum_required(VERSION 3.20)
project(AllForAll LANGUAGES CXX)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")

set(ALLFORALL_UTILS devutils inetin bintool textutils timex pmake)
option(HELP "Show AllForAll CMake options" OFF)
if(HELP)
    message(STATUS "AllForAll CMake options:")
    message(STATUS "  -DOPT_DISABLE=\"bintool;timex\"  Skip selected utility groups")
    message(STATUS "  -DHELP=ON                      Show this help")
    message(STATUS "Utility groups: ${ALLFORALL_UTILS}")
    return()
endif()

set(OPT_DISABLE "" CACHE STRING "Semicolon-separated utility groups to skip")
foreach(utility IN LISTS OPT_DISABLE)
    if(NOT utility IN_LIST ALLFORALL_UTILS)
        message(FATAL_ERROR
            "Unknown utility '${utility}' in OPT_DISABLE. Choose from: ${ALLFORALL_UTILS}"
        )
    endif()
endforeach()

set(ALLFORALL_ENABLED_UTILS "${ALLFORALL_UTILS}")
foreach(utility IN LISTS OPT_DISABLE)
    list(REMOVE_ITEM ALLFORALL_ENABLED_UTILS "${utility}")
endforeach()

if(POLICY CMP0167)
    cmake_policy(SET CMP0167 NEW)
endif()

if(APPLE)
    message(FATAL_ERROR "macOS is not currently supported.")
endif()

if(NOT CMAKE_SYSTEM_NAME MATCHES "Linux|FreeBSD|OpenBSD|NetBSD")
    message(FATAL_ERROR "Unsupported operating system: ${CMAKE_SYSTEM_NAME}")
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")

list(APPEND CMAKE_MODULE_PATH "${PROJECT_SOURCE_DIR}/cmake")
include(AllForAllTools)

if("devutils" IN_LIST ALLFORALL_ENABLED_UTILS OR "inetin" IN_LIST ALLFORALL_ENABLED_UTILS)
    include(FetchContent)
    set(HTTPLIB_USE_OPENSSL_IF_AVAILABLE ON CACHE BOOL "" FORCE)
    set(HTTPLIB_REQUIRE_OPENSSL ON CACHE BOOL "" FORCE)
    set(HTTPLIB_USE_ZLIB_IF_AVAILABLE OFF CACHE BOOL "" FORCE)
    set(HTTPLIB_USE_BROTLI_IF_AVAILABLE OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(
        cpp_httplib
        GIT_REPOSITORY https://github.com/yhirose/cpp-httplib.git
        GIT_TAG v0.18.6
        GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(cpp_httplib)
endif()

foreach(utility IN LISTS ALLFORALL_ENABLED_UTILS)
    add_subdirectory("utils/${utility}")
endforeach()
