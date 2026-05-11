cmake_minimum_required(VERSION 3.16)
project(pdfsub_cpp
    VERSION 0.1.0
    DESCRIPTION "Modern C++ SDK for the PDFSub API (header-only wrapper over libpdfsub)"
    HOMEPAGE_URL "https://pdfsub.com/api/docs/sdks/cpp"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Header-only: declare an INTERFACE library that consumers link.
add_library(pdfsub_cpp INTERFACE)
target_include_directories(pdfsub_cpp INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)

# Find the underlying C library (libpdfsub) so consumers don't need to
# wire it up themselves.
find_path(PDFSUB_INCLUDE_DIR pdfsub.h)
find_library(PDFSUB_LIBRARY pdfsub)
if(NOT PDFSUB_INCLUDE_DIR OR NOT PDFSUB_LIBRARY)
    message(FATAL_ERROR "libpdfsub not found. Install via vcpkg / Conan / apt / brew first (see https://pdfsub.com/api/docs/sdks/c).")
endif()
target_include_directories(pdfsub_cpp INTERFACE ${PDFSUB_INCLUDE_DIR})
target_link_libraries(pdfsub_cpp INTERFACE ${PDFSUB_LIBRARY})

# Install rules
include(GNUInstallDirs)
install(TARGETS pdfsub_cpp
    EXPORT pdfsub_cppTargets
)
install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(EXPORT pdfsub_cppTargets
    FILE pdfsub_cppTargets.cmake
    NAMESPACE pdfsub::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/pdfsub_cpp
)
