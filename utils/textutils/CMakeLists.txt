allforall_add_tools(textutils_targets)

find_package(Threads REQUIRED)
if(TARGET parg)
    target_link_libraries(parg PRIVATE Threads::Threads)
endif()
