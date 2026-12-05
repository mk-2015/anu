allforall_add_tools(inetin_targets)

find_package(Boost REQUIRED)
find_package(CURL REQUIRED)
find_package(OpenSSL REQUIRED)
find_package(Threads REQUIRED)

find_path(CARES_INCLUDE_DIR NAMES ares.h REQUIRED)
find_library(CARES_LIBRARY NAMES cares libcares REQUIRED)

foreach(tool IN LISTS inetin_targets)
    target_include_directories("${tool}" SYSTEM PRIVATE ${Boost_INCLUDE_DIRS})
    target_link_libraries("${tool}" PRIVATE Threads::Threads)
endforeach()

if(TARGET serve)
    target_include_directories(serve BEFORE PRIVATE "${cpp_httplib_SOURCE_DIR}")
    target_link_libraries(serve PRIVATE httplib::httplib)
endif()

if(TARGET sttp)
    target_link_libraries(sttp PRIVATE CURL::libcurl)
endif()

if(TARGET stls)
    target_link_libraries(stls PRIVATE OpenSSL::SSL OpenSSL::Crypto)
endif()

if(TARGET sdns)
    target_include_directories(sdns SYSTEM PRIVATE "${CARES_INCLUDE_DIR}")
    target_link_libraries(sdns PRIVATE "${CARES_LIBRARY}")
endif()

if(WIN32)
    foreach(tool IN LISTS inetin_targets)
        target_link_libraries("${tool}" PRIVATE ws2_32 advapi32)
    endforeach()
endif()
