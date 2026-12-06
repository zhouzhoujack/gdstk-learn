include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

# --- Dependencies ---

find_package(ZLIB 1.2.7 REQUIRED)
find_package(Qhull 8 REQUIRED)

# --- Source and header lists ---

set(HEADER_LIST
    "${gdstk_SOURCE_DIR}/src/element/label.hpp"
    "${gdstk_SOURCE_DIR}/src/element/rawcell.hpp"
    "${gdstk_SOURCE_DIR}/src/element/reference.hpp"
    "${gdstk_SOURCE_DIR}/src/element/repetition.hpp"
    "${gdstk_SOURCE_DIR}/src/gdstk.hpp"
    "${gdstk_SOURCE_DIR}/src/geometry/clipper_tools.hpp"
    "${gdstk_SOURCE_DIR}/src/geometry/curve.hpp"
    "${gdstk_SOURCE_DIR}/src/geometry/font.hpp"
    "${gdstk_SOURCE_DIR}/src/geometry/polygon.hpp"
    "${gdstk_SOURCE_DIR}/src/hierarchy/cell.hpp"
    "${gdstk_SOURCE_DIR}/src/hierarchy/library.hpp"
    "${gdstk_SOURCE_DIR}/src/io/gdsii.hpp"
    "${gdstk_SOURCE_DIR}/src/io/gdswriter.hpp"
    "${gdstk_SOURCE_DIR}/src/io/layername.hpp"
    "${gdstk_SOURCE_DIR}/src/io/oasis.hpp"
    "${gdstk_SOURCE_DIR}/src/io/raithdata.hpp"
    "${gdstk_SOURCE_DIR}/src/io/style.hpp"
    "${gdstk_SOURCE_DIR}/src/path/flexpath.hpp"
    "${gdstk_SOURCE_DIR}/src/path/pathcommon.hpp"
    "${gdstk_SOURCE_DIR}/src/path/robustpath.hpp"
    "${gdstk_SOURCE_DIR}/src/util/allocator.hpp"
    "${gdstk_SOURCE_DIR}/src/util/array.hpp"
    "${gdstk_SOURCE_DIR}/src/util/map.hpp"
    "${gdstk_SOURCE_DIR}/src/util/property.hpp"
    "${gdstk_SOURCE_DIR}/src/util/set.hpp"
    "${gdstk_SOURCE_DIR}/src/util/sort.hpp"
    "${gdstk_SOURCE_DIR}/src/util/tagmap.hpp"
    "${gdstk_SOURCE_DIR}/src/util/utils.hpp"
    "${gdstk_SOURCE_DIR}/src/util/vec.hpp")

# Public headers live next to their implementation files.  The
# `#include <gdstk/xxx.hpp>` spelling used by the sources, the Python module,
# the examples and downstream consumers is preserved by a generated, flat
# include tree of symbolic links.  Installation still copies the headers flat
# into <prefix>/include/gdstk.
set(GDSTK_BUILD_INCLUDE_DIR "${CMAKE_CURRENT_BINARY_DIR}/include")
file(MAKE_DIRECTORY "${GDSTK_BUILD_INCLUDE_DIR}/gdstk")
foreach(HEADER ${HEADER_LIST})
    get_filename_component(HEADER_NAME "${HEADER}" NAME)
    set(HEADER_LINK "${GDSTK_BUILD_INCLUDE_DIR}/gdstk/${HEADER_NAME}")
    file(REMOVE "${HEADER_LINK}")
    file(CREATE_LINK "${HEADER}" "${HEADER_LINK}" SYMBOLIC)
endforeach()

set(SOURCE_LIST
    element/label.cpp
    element/rawcell.cpp
    element/reference.cpp
    element/repetition.cpp
    geometry/clipper_tools.cpp
    geometry/curve.cpp
    geometry/polygon.cpp
    hierarchy/cell.cpp
    hierarchy/library.cpp
    io/gdsii.cpp
    io/layername.cpp
    io/oasis.cpp
    io/raithdata.cpp
    io/style.cpp
    path/flexpath.cpp
    path/robustpath.cpp
    util/property.cpp
    util/utils.cpp)

# --- Library target ---

add_library(gdstk STATIC ${SOURCE_LIST} ${HEADER_LIST} $<TARGET_OBJECTS:clipper>)
add_library(gdstk::gdstk ALIAS gdstk)

target_compile_features(gdstk PUBLIC cxx_std_11)

set_target_properties(gdstk PROPERTIES
    POSITION_INDEPENDENT_CODE ON
    PUBLIC_HEADER "${HEADER_LIST}")

# Compiler warnings (applied only to this target, not propagated to consumers)
if(CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
    target_compile_options(gdstk PRIVATE /nologo /W3 /EHsc /wd4996)
else()
    target_compile_options(gdstk PRIVATE
        -Wall -Wextra -Wshadow -Wvla -Wformat
        -Wno-missing-field-initializers -Wno-missing-braces
        -Wno-cast-function-type -Wno-unused-parameter)
endif()

if(APPLE)
    set_target_properties(gdstk PROPERTIES
        OSX_DEPLOYMENT_TARGET "10.9")
endif()

target_include_directories(gdstk
    PUBLIC
        $<BUILD_INTERFACE:${GDSTK_BUILD_INCLUDE_DIR}>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
    PRIVATE
        $<TARGET_PROPERTY:clipper,INTERFACE_INCLUDE_DIRECTORIES>)

target_link_libraries(gdstk
    PUBLIC
        ZLIB::ZLIB)

# Qhull is only used internally (src/util/utils.cpp) — no Qhull headers are exposed
# in gdstk's public API. We use BUILD_LOCAL_INTERFACE to link Qhull during the
# build without it appearing in the exported targets file. GdstkConfig.cmake
# handles finding Qhull and appending it to gdstk::gdstk's link interface for
# downstream static-library consumers.
target_link_libraries(gdstk PRIVATE $<BUILD_LOCAL_INTERFACE:QHULL::QHULL>)

if(UNIX)
    target_link_libraries(gdstk PUBLIC m)
endif()

# --- IDE source grouping ---

source_group(
    TREE "${PROJECT_SOURCE_DIR}/src"
    PREFIX "Source Files"
    FILES ${HEADER_LIST})

# --- Install rules ---

install(TARGETS gdstk
    EXPORT gdstkTargets
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
    PUBLIC_HEADER DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/gdstk)

install(EXPORT gdstkTargets
    FILE gdstkTargets.cmake
    NAMESPACE gdstk::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/gdstk)

# --- Package config files ---

configure_package_config_file(
    "${gdstk_SOURCE_DIR}/cmake/gdstkConfig.cmake.in"
    "${CMAKE_CURRENT_BINARY_DIR}/gdstkConfig.cmake"
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/gdstk)

write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/gdstkConfigVersion.cmake"
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion)

install(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/gdstkConfig.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/gdstkConfigVersion.cmake"
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/gdstk)

# Install FindQhull.cmake so downstream consumers can find Qhull
install(FILES
    "${gdstk_SOURCE_DIR}/cmake_modules/FindQhull.cmake"
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/cmake_modules)

# --- pkg-config ---

configure_file(
    "${gdstk_SOURCE_DIR}/cmake/gdstk.pc.in"
    "${CMAKE_CURRENT_BINARY_DIR}/gdstk.pc"
    @ONLY)

install(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/gdstk.pc"
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/pkgconfig)
