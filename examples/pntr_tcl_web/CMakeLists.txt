# pntr_tcl_web: The pntr_tcl sandbox, built with Emscripten.
#
#     emcmake cmake -B build -S examples/pntr_tcl_web
#     cmake --build build
cmake_minimum_required(VERSION 3.16)
project(pntr_tcl_web LANGUAGES C)

if (NOT EMSCRIPTEN)
    message(FATAL_ERROR "pntr_tcl_web builds with Emscripten, like: emcmake cmake -B build -S examples/pntr_tcl_web")
endif()

# pntr_tcl, and pntr through it, without its command line tool or tests.
get_filename_component(PNTR_TCL_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/../.. ABSOLUTE)
add_subdirectory(${PNTR_TCL_ROOT} pntr_tcl)

add_executable(pntr_tcl_web pntr_tcl_web.c)
target_link_libraries(pntr_tcl_web PRIVATE pntr_tcl)
set_property(TARGET pntr_tcl_web PROPERTY C_STANDARD 99)
target_compile_options(pntr_tcl_web PRIVATE -Wall -Wextra -Werror)

# The samples are in /samples, with the font they use next to them.
set(PNTR_TCL_WEB_SAMPLES ${CMAKE_CURRENT_SOURCE_DIR}/samples)
set(PNTR_TCL_WEB_FONT ${PNTR_TCL_ROOT}/test/resources/tuffy.ttf)
file(GLOB PNTR_TCL_WEB_SAMPLE_FILES ${PNTR_TCL_WEB_SAMPLES}/*.tcl)
target_link_options(pntr_tcl_web PRIVATE
    -sMODULARIZE=1
    -sEXPORT_NAME=createPntrTclWeb
    -sENVIRONMENT=web,worker
    -sALLOW_MEMORY_GROWTH=1
    -sSTACK_SIZE=1048576
    -sEXPORTED_FUNCTIONS=_pntr_tcl_web_run,_pntr_tcl_web_pixels,_pntr_tcl_web_width,_pntr_tcl_web_height,_pntr_tcl_web_error,_pntr_tcl_web_output
    -sEXPORTED_RUNTIME_METHODS=ccall,cwrap,HEAPU8,FS,UTF8ToString
    "SHELL:--preload-file ${PNTR_TCL_WEB_SAMPLES}@/samples"
    "SHELL:--preload-file ${PNTR_TCL_WEB_FONT}@/samples/tuffy.ttf"
)
set_property(TARGET pntr_tcl_web APPEND PROPERTY LINK_DEPENDS ${PNTR_TCL_WEB_SAMPLE_FILES} ${PNTR_TCL_WEB_FONT})
