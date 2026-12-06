# The tests run in the build directory, with a copy of the resources, and save their images there.
file(COPY ${CMAKE_CURRENT_SOURCE_DIR}/resources DESTINATION ${CMAKE_CURRENT_BINARY_DIR})
list(APPEND CMAKE_CTEST_ARGUMENTS "--output-on-failure")

add_executable(pntr_tcl_test pntr_tcl_test.c)
target_link_libraries(pntr_tcl_test PRIVATE pntr_tcl)
set_property(TARGET pntr_tcl_test PROPERTY C_STANDARD 99)
set_property(TARGET pntr_tcl_test PROPERTY C_STANDARD_REQUIRED TRUE)
if (MSVC)
    target_compile_options(pntr_tcl_test PRIVATE /W4 /WX)
else()
    target_compile_options(pntr_tcl_test PRIVATE -Wall -Wextra -Wpedantic -Werror -Wconversion -Wsign-conversion)
    target_link_libraries(pntr_tcl_test PRIVATE m)
endif()
add_test(NAME pntr_tcl_test COMMAND pntr_tcl_test WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

# The command line tool, from a file, and from stdin.
if (PNTR_TCL_BUILD_CLI)
    # The README's example still draws the image it shows.
    file(COPY ${PROJECT_SOURCE_DIR}/examples/face.png DESTINATION ${CMAKE_CURRENT_BINARY_DIR}/resources)
    add_test(NAME pntr_tcl_face COMMAND pntr_tcl_cli --size=200x200 ${PROJECT_SOURCE_DIR}/examples/face.tcl resources/face_check.tcl WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    add_test(NAME pntr_tcl_cli COMMAND pntr_tcl_cli --size=20x10 resources/script_cli.tcl WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})
    if (UNIX)
        add_test(NAME pntr_tcl_cli_stdin COMMAND sh -c "printf 'clear red\\nputs [size]\\nassert pixel 0 0 white\\n' | $<TARGET_FILE:pntr_tcl_cli>")
        set_tests_properties(pntr_tcl_cli_stdin PROPERTIES PASS_REGULAR_EXPRESSION "^256 256\nline 3: pixel 0 0 is #e62937ff, not white\n$")
    endif()
endif()
