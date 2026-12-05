allforall_add_tools(devutils_targets)

find_package(Boost REQUIRED)

if(TARGET var)
    target_include_directories(var SYSTEM PRIVATE ${Boost_INCLUDE_DIRS})
endif()

find_package(PkgConfig REQUIRED)
pkg_check_modules(GTK3 REQUIRED IMPORTED_TARGET gtk+-3.0)
if(TARGET bsg)
    target_link_libraries(bsg PRIVATE PkgConfig::GTK3)
endif()
find_package(Threads REQUIRED)
foreach(tool IN LISTS devutils_targets)
    target_link_libraries("${tool}" PRIVATE Threads::Threads)
endforeach()

