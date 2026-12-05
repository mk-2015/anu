file(GLOB_RECURSE timex_sources CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
)

find_package(ICU REQUIRED COMPONENTS uc i18n)

foreach(library IN ITEMS timex_static timex_shared)
    if(library STREQUAL "timex_static")
        add_library("${library}" STATIC ${timex_sources})
    else()
        add_library("${library}" SHARED ${timex_sources})
    endif()

    target_compile_features("${library}" PUBLIC cxx_std_20)
    target_include_directories("${library}" PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
    )
    target_include_directories("${library}" PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/src"
    )
    target_compile_options("${library}" PRIVATE
        $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall>
        $<$<CXX_COMPILER_ID:GNU,Clang>:-Wextra>
        $<$<CXX_COMPILER_ID:GNU,Clang>:-Wpedantic>
    )
    target_link_libraries("${library}" PUBLIC ICU::uc ICU::i18n)
endforeach()

if(WIN32)
    set_target_properties(timex_static PROPERTIES OUTPUT_NAME timex_static)
    set_target_properties(timex_shared PROPERTIES OUTPUT_NAME timex)
else()
    set_target_properties(timex_static timex_shared PROPERTIES OUTPUT_NAME timex)
endif()

install(TARGETS timex_static timex_shared
    ARCHIVE DESTINATION lib
    LIBRARY DESTINATION lib
    RUNTIME DESTINATION bin
)
install(DIRECTORY include/ DESTINATION include)
