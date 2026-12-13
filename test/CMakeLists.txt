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
endif()
add_test(NAME pntr_tcl_test COMMAND pntr_tcl_test WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

# A project that links only pntr_tcl still builds with expr's math functions, like sqrt().
add_executable(pntr_tcl_consumer pntr_tcl_consumer.c)
target_link_libraries(pntr_tcl_consumer PRIVATE pntr_tcl)
add_test(NAME pntr_tcl_consumer COMMAND pntr_tcl_consumer)

# The command line tool, from a file, and from stdin.
if (PNTR_TCL_BUILD_CLI)
    # The README's example still draws the image it shows. Its screenshot is saved next to a copy of it.
    file(COPY ${PROJECT_SOURCE_DIR}/examples/face.tcl DESTINATION ${CMAKE_CURRENT_BINARY_DIR}/examples)
    file(COPY ${PROJECT_SOURCE_DIR}/examples/face.png DESTINATION ${CMAKE_CURRENT_BINARY_DIR}/resources)
    add_test(NAME pntr_tcl_face COMMAND pntr_tcl_cli --size=200x200 examples/face.tcl resources/face_check.tcl WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    # The sandbox's samples still run, with the font they use next to them, like in the sandbox.
    file(GLOB PNTR_TCL_WEB_SAMPLES ${PROJECT_SOURCE_DIR}/examples/pntr_tcl_web/samples/*.tcl)
    file(COPY ${PNTR_TCL_WEB_SAMPLES} ${CMAKE_CURRENT_SOURCE_DIR}/resources/tuffy.ttf DESTINATION ${CMAKE_CURRENT_BINARY_DIR}/web_samples)
    foreach(sample ${PNTR_TCL_WEB_SAMPLES})
        get_filename_component(name ${sample} NAME_WE)
        add_test(NAME pntr_tcl_web_${name} COMMAND pntr_tcl_cli web_samples/${name}.tcl WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})
    endforeach()

    add_test(NAME pntr_tcl_cli COMMAND pntr_tcl_cli --size=20x10 resources/script_cli.tcl WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    # A size too big for an int fails, rather than wrapping around.
    add_test(NAME pntr_tcl_cli_size_overflow COMMAND pntr_tcl_cli --size=4294967297x10)
    set_tests_properties(pntr_tcl_cli_size_overflow PROPERTIES PASS_REGULAR_EXPRESSION "--size must be like 200x100")

    # An option that isn't known fails, rather than being taken as a file and skipped.
    add_test(NAME pntr_tcl_cli_unknown_option COMMAND pntr_tcl_cli --sizee=10x10)
    set_tests_properties(pntr_tcl_cli_unknown_option PROPERTIES PASS_REGULAR_EXPRESSION "pntr_tcl: unknown option \"--sizee=10x10\"")
    add_test(NAME pntr_tcl_cli_help COMMAND pntr_tcl_cli --help)
    set_tests_properties(pntr_tcl_cli_help PROPERTIES PASS_REGULAR_EXPRESSION "^pntr_tcl \\[--size=WIDTHxHEIGHT\\]")
    if (UNIX)
        # Each command from stdin replies with a line, its result or its error, without stopping.
        add_test(NAME pntr_tcl_cli_stdin COMMAND sh -c "printf 'clear red\\nputs [size]\\nassert pixel 0 0 white\\nproc twice {n} {\\n    expr {$n * 2}\\n}\\ntwice 21\\n' | $<TARGET_FILE:pntr_tcl_cli>")
        set_tests_properties(pntr_tcl_cli_stdin PROPERTIES PASS_REGULAR_EXPRESSION "^\n256 256\n\nerror: stdin:3: pixel 0 0 is #e62937ff, not white\n\n42\n$")

        # A script that never ends stops at the limit.
        add_test(NAME pntr_tcl_cli_limit COMMAND sh -c "printf 'while 1 {}\\n' | $<TARGET_FILE:pntr_tcl_cli> --limit=1000")
        set_tests_properties(pntr_tcl_cli_limit PROPERTIES PASS_REGULAR_EXPRESSION "^error: stdin:1: command count limit exceeded\n$")

        # A source error is only given its own location, even from a source within a source.
        add_test(NAME pntr_tcl_cli_stdin_source COMMAND sh -c "printf 'set a 1\\nsource resources/script_sources_error.tcl\\n' | $<TARGET_FILE:pntr_tcl_cli>" WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})
        set_tests_properties(pntr_tcl_cli_stdin_source PROPERTIES PASS_REGULAR_EXPRESSION "^1\nerror: resources/script_error.tcl:3: invalid command name \"nope\"\n$")

        # An error from stdin is on its line in stdin, even in a procedure defined by an earlier command.
        add_test(NAME pntr_tcl_cli_stdin_line COMMAND sh -c "printf 'set a 1\\n\\nnope\\n' | $<TARGET_FILE:pntr_tcl_cli>")
        set_tests_properties(pntr_tcl_cli_stdin_line PROPERTIES PASS_REGULAR_EXPRESSION "^1\n\nerror: stdin:3: invalid command name \"nope\"\n$")
        add_test(NAME pntr_tcl_cli_stdin_proc COMMAND sh -c "printf 'set a 1\\nproc fails {} {\\n    nope\\n}\\nfails\\n' | $<TARGET_FILE:pntr_tcl_cli>")
        set_tests_properties(pntr_tcl_cli_stdin_proc PROPERTIES PASS_REGULAR_EXPRESSION "^1\n\nerror: stdin:3: invalid command name \"nope\"\n$")

        # One in a sourced file, or a procedure it defines, is on its line in that file.
        add_test(NAME pntr_tcl_cli_stdin_source_error COMMAND sh -c "printf 'set a 1\\nsource resources/script_error.tcl\\n' | $<TARGET_FILE:pntr_tcl_cli>" WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})
        set_tests_properties(pntr_tcl_cli_stdin_source_error PROPERTIES PASS_REGULAR_EXPRESSION "^1\nerror: resources/script_error.tcl:3: invalid command name \"nope\"\n$")
        add_test(NAME pntr_tcl_cli_stdin_source_proc COMMAND sh -c "printf 'source resources/script_proc.tcl\\n\\nfails\\n' | $<TARGET_FILE:pntr_tcl_cli>" WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})
        set_tests_properties(pntr_tcl_cli_stdin_source_proc PROPERTIES PASS_REGULAR_EXPRESSION "^\n\nerror: resources/script_proc.tcl:4: invalid command name \"nope\"\n$")

        # exit stops there, ending with its code.
        add_test(NAME pntr_tcl_cli_stdin_exit COMMAND sh -c "printf 'puts a\\nexit 3\\nputs b\\n' | $<TARGET_FILE:pntr_tcl_cli>; echo exit $?")
        set_tests_properties(pntr_tcl_cli_stdin_exit PROPERTIES PASS_REGULAR_EXPRESSION "^a\n\nexit 3\n$")
        add_test(NAME pntr_tcl_cli_stdin_exit_usage COMMAND sh -c "printf 'exit nope\\nexit 1 2\\n' | $<TARGET_FILE:pntr_tcl_cli>; echo exit $?")
        set_tests_properties(pntr_tcl_cli_stdin_exit_usage PROPERTIES PASS_REGULAR_EXPRESSION "^error: stdin:1: [^\n]*nope[^\n]*\nerror: stdin:2: [^\n]*exit \\?code\\?[^\n]*\nexit 1\n$")

        # exit in a file stops the files after it.
        add_test(NAME pntr_tcl_cli_exit_file COMMAND sh -c "$<TARGET_FILE:pntr_tcl_cli> resources/script_exit.tcl resources/script_error.tcl 2>&1; echo exit $?" WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})
        set_tests_properties(pntr_tcl_cli_exit_file PROPERTIES PASS_REGULAR_EXPRESSION "^exit 0\n$")

        # A command left unfinished at the end fails, rather than being dropped.
        add_test(NAME pntr_tcl_cli_stdin_incomplete COMMAND sh -c "printf 'set a 1\\nclear {red\\n' | $<TARGET_FILE:pntr_tcl_cli>; echo exit $?")
        set_tests_properties(pntr_tcl_cli_stdin_incomplete PROPERTIES PASS_REGULAR_EXPRESSION "^1\nerror: stdin:2: incomplete command\nexit 1\n$")

        # A line longer than the buffer is still counted as one line.
        add_test(NAME pntr_tcl_cli_stdin_long_line COMMAND sh -c "printf 'set a %05000d\\nnope\\n' 0 | $<TARGET_FILE:pntr_tcl_cli>")
        set_tests_properties(pntr_tcl_cli_stdin_long_line PROPERTIES PASS_REGULAR_EXPRESSION "\nerror: stdin:2: invalid command name \"nope\"\n$")
    endif()
endif()
