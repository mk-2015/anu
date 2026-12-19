
cmake_minimum_required(VERSION 3.20)

project(ibpcl
    VERSION 1.0.0
    DESCRIPTION "Process Control Library"
    LANGUAGES C
)

# C standard
set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

# Build options
option(IBPCL_BUILD_SHARED "Build shared library" ON)
option(IBPCL_BUILD_STATIC "Build static library" ON)

if(NOT IBPCL_BUILD_SHARED AND NOT IBPCL_BUILD_STATIC)
    message(FATAL_ERROR "At least one library type must be enabled")
endif()

# Automatically discover implementation files
file(GLOB_RECURSE IBPCL_SOURCES
    CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.c"
)

if(NOT IBPCL_SOURCES)
    message(FATAL_ERROR "No implementation files found in src/")
endif()

message(STATUS "PCL implementation files:")
foreach(source IN LISTS IBPCL_SOURCES)
    file(RELATIVE_PATH relative_source
        "${CMAKE_CURRENT_SOURCE_DIR}"
        "${source}"
    )
    message(STATUS "  ${relative_source}")
endforeach()

# Common target configuration
function(ibpcl_configure_target target)
    target_include_directories(${target}
        PUBLIC
            $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
            $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
    )

    if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(${target} PRIVATE
            -Wall
            -Wextra
            -Wpedantic
            -Iinclude
            -Isrc
            -DHARM
        )
    endif()
endfunction()

include(GNUInstallDirs)

# Shared library
if(IBPCL_BUILD_SHARED)
    add_library(ibpcl_shared SHARED ${IBPCL_SOURCES})

    set_target_properties(ibpcl_shared PROPERTIES
        OUTPUT_NAME ibpcl
        VERSION ${PROJECT_VERSION}
        SOVERSION ${PROJECT_VERSION_MAJOR}
        C_VISIBILITY_PRESET hidden
    )

    ibpcl_configure_target(ibpcl_shared)

    install(TARGETS ibpcl_shared
        EXPORT ibpclTargets
        LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    )
endif()

# Static library
if(IBPCL_BUILD_STATIC)
    add_library(ibpcl_static STATIC ${IBPCL_SOURCES})

    set_target_properties(ibpcl_static PROPERTIES
        OUTPUT_NAME ibpcl
    )

    ibpcl_configure_target(ibpcl_static)

    install(TARGETS ibpcl_static
        EXPORT ibpclTargets
        ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    )
endif()

# Public headers
install(
    DIRECTORY include/
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)

# CMake targets
install(
    EXPORT ibpclTargets
    NAMESPACE ibpcl::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/ibpcl
)
