function(allforall_add_tools output_variable)
    file(GLOB tool_sources CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
    )

    set(tool_targets)
    foreach(source IN LISTS tool_sources)
        get_filename_component(tool_name "${source}" NAME_WE)
        add_executable("${tool_name}" "${source}")
        target_compile_features("${tool_name}" PRIVATE cxx_std_20)
        target_include_directories("${tool_name}" PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/include"
        )
        target_compile_options("${tool_name}" PRIVATE
            $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall>
            $<$<CXX_COMPILER_ID:GNU,Clang>:-Wextra>
        )
        install(TARGETS "${tool_name}" RUNTIME DESTINATION bin)
        list(APPEND tool_targets "${tool_name}")
    endforeach()

    set("${output_variable}" "${tool_targets}" PARENT_SCOPE)
endfunction()
