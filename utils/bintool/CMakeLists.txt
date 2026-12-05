allforall_add_tools(bintool_targets)

find_package(OpenSSL REQUIRED)
find_package(LIEF CONFIG REQUIRED)
find_path(CAPSTONE_INCLUDE_DIR NAMES capstone/capstone.h REQUIRED)
find_library(CAPSTONE_LIBRARY NAMES capstone REQUIRED)

if(TARGET exe)
    target_include_directories(exe SYSTEM PRIVATE "${CAPSTONE_INCLUDE_DIR}")
    target_link_libraries(exe PRIVATE LIEF::LIEF "${CAPSTONE_LIBRARY}")
endif()

if(TARGET hashbin)
    target_link_libraries(hashbin PRIVATE OpenSSL::Crypto)
endif()
