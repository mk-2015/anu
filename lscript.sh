#!/bin/bash

sudo mkdir -p /usr/local/lib/cmake/LIEF
sudo tee /usr/local/lib/cmake/LIEF/LIEFConfig.cmake > /dev/null << 'EOF'
if(NOT TARGET LIEF::LIEF)
    find_library(LIEF_LIBRARY NAMES LIEF PATHS "/usr/local/lib" NO_DEFAULT_PATH)
    if(NOT LIEF_LIBRARY)
        find_library(LIEF_LIBRARY NAMES LIEF REQUIRED)
    endif()

    add_library(LIEF::LIEF UNKNOWN IMPORTED)
    set_target_properties(LIEF::LIEF PROPERTIES
        IMPORTED_LOCATION "${LIEF_LIBRARY}"
        INTERFACE_INCLUDE_DIRECTORIES "/usr/local/include"
    )
endif()
set(LIEF_FOUND TRUE)
EOF
sudo mkdir -p /usr/local/share/cmake/LIEF
sudo cp /usr/local/lib/cmake/LIEF/LIEFConfig.cmake /usr/local/share/cmake/LIEF/
