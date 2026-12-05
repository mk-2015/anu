allforall_add_tools(textutils_targets)

if(NOT WIN32)
    find_package(Threads REQUIRED)
    if(TARGET parg)
        target_link_libraries(parg PRIVATE Threads::Threads)
    endif()
endif()

if(WIN32)
    foreach(tool IN LISTS textutils_targets)
        target_link_libraries("${tool}" PRIVATE ws2_32)
    endforeach()
endif()
