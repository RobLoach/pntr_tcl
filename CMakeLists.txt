cmake_minimum_required(VERSION 3.16)
project(pntr_tcl
    VERSION 0.2.0
    DESCRIPTION "pntr_tcl: Draw, check and save pntr images with Tcl scripts"
    HOMEPAGE_URL "https://github.com/robloach/pntr_tcl"
    LANGUAGES C
)

if ("${CMAKE_SOURCE_DIR}" STREQUAL "${CMAKE_CURRENT_SOURCE_DIR}")
    set(PNTR_TCL_IS_MAIN TRUE)
else()
    set(PNTR_TCL_IS_MAIN FALSE)
endif()

option(PNTR_TCL_BUILD_CLI "Build the pntr_tcl command line tool" ${PNTR_TCL_IS_MAIN})
option(PNTR_TCL_BUILD_TESTS "Build the tests" ${PNTR_TCL_IS_MAIN})

# pntr, unless it's already there.
list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
find_package(pntr)

# pntr_tcl, with MicroTCL in external/.
add_library(pntr_tcl INTERFACE)
target_include_directories(pntr_tcl INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(pntr_tcl INTERFACE pntr)

# MicroTCL's expr math functions, like sqrt(), come from libm.
if (NOT MSVC)
    target_link_libraries(pntr_tcl INTERFACE m)
endif()

if (PNTR_TCL_BUILD_CLI)
    add_executable(pntr_tcl_cli bin/pntr_tcl.c)
    set_target_properties(pntr_tcl_cli PROPERTIES OUTPUT_NAME pntr_tcl)
    target_link_libraries(pntr_tcl_cli PRIVATE pntr_tcl)
    set_property(TARGET pntr_tcl_cli PROPERTY C_STANDARD 99)
    if (MSVC)
        target_compile_options(pntr_tcl_cli PRIVATE /W4 /WX)
    else()
        target_compile_options(pntr_tcl_cli PRIVATE -Wall -Wextra -Wpedantic -Werror -Wconversion -Wsign-conversion)
    endif()
endif()

if (PNTR_TCL_BUILD_TESTS)
    include(CTest)
    enable_testing()
    if (BUILD_TESTING)
        add_subdirectory(test)
    endif()
endif()
