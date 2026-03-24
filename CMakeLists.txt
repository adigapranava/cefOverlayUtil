cmake_minimum_required(VERSION 3.16)
project(videoCefOverlay)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# Find GStreamer
find_package(PkgConfig REQUIRED)
pkg_check_modules(GST REQUIRED gstreamer-1.0 gstreamer-base-1.0 gstreamer-video-1.0)

# Setup CEF
set(CEF_ROOT "/opt/cef" CACHE PATH "Path to CEF directory")
message(STATUS "Using CEF from ${CEF_ROOT}")

# Include the CEF CMakeLists.txt for libcef_dll_wrapper
add_subdirectory(${CEF_ROOT} cef_build)
find_library(CEF_LIBRARY NAMES cef PATHS "${CEF_ROOT}/Release" REQUIRED)

set(COMMON_SRCS
    common/frame_queue.cpp
    cef/cef_handler.cpp
)

# GStreamer Plugin
add_library(gstcefsrc SHARED
    plugin/gstcefsrc.cpp
    ${COMMON_SRCS}
)
target_include_directories(gstcefsrc PRIVATE ${GST_INCLUDE_DIRS} ${CEF_ROOT})
target_link_directories(gstcefsrc PRIVATE ${GST_LIBRARY_DIRS})
target_link_libraries(gstcefsrc PRIVATE ${GST_LIBRARIES} libcef_dll_wrapper ${CEF_LIBRARY})
target_compile_definitions(gstcefsrc PRIVATE PACKAGE="cefsrc" VERSION="1.0")

# CEF Linux requires some additional libraries
target_link_libraries(gstcefsrc PRIVATE X11)

# CLI overlay tool
add_executable(overlay
    cli/main.cpp
    ${COMMON_SRCS}
)
target_include_directories(overlay PRIVATE ${GST_INCLUDE_DIRS} ${CEF_ROOT})
target_link_directories(overlay PRIVATE ${GST_LIBRARY_DIRS})
target_link_libraries(overlay PRIVATE ${GST_LIBRARIES} libcef_dll_wrapper ${CEF_LIBRARY})
target_link_libraries(overlay PRIVATE X11)
