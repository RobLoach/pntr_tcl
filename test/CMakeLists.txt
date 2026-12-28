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
    # The examples still draw the images the README shows. Their screenshots are saved next to copies of them.
    file(COPY ${PROJECT_SOURCE_DIR}/examples/face.tcl ${PROJECT_SOURCE_DIR}/examples/hello.tcl DESTINATION ${CMAKE_CURRENT_BINARY_DIR}/examples)
    file(COPY ${PROJECT_SOURCE_DIR}/examples/face.png ${PROJECT_SOURCE_DIR}/examples/hello.png DESTINATION ${CMAKE_CURRENT_BINARY_DIR}/resources)
    add_test(NAME pntr_tcl_hello COMMAND pntr_tcl_cli --size=160x80 examples/hello.tcl resources/hello_check.tcl WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})
    add_test(NAME pntr_tcl_face COMMAND pntr_tcl_cli --size=200x200 examples/face.tcl resources/face_check.tcl WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    # The sandbox's samples still run, with the font they use next to them, like in the sandbox.
    file(GLOB PNTR_TCL_WEB_SAMPLES ${PROJECT_SOURCE_DIR}/examples/pntr_tcl_web/samples/*.tcl)
    file(COPY ${PNTR_TCL_WEB_SAMPLES} ${CMAKE_CURRENT_SOURCE_DIR}/resources/tuffy.ttf DESTINATION ${CMAKE_CURRENT_BINARY_DIR}/web_samples)
    foreach(sample ${PNTR_TCL_WEB_SAMPLES})
        get_filename_component(name ${sample} NAME_WE)
        add_test(NAME pntr_tcl_web_${name} COMMAND pntr_tcl_cli web_samples/${name}.tcl WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})
    endforeach()

    add_test(NAME pntr_tcl_cli COMMAND pntr_tcl_cli --size=20x10 resources/script_cli.tcl WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    # The arguments after -- are the scripts' $argv, and are never run as files.
    add_test(NAME pntr_tcl_cli_args COMMAND pntr_tcl_cli --size=4x4 resources/script_args.tcl -- "two words" gold WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})
    add_test(NAME pntr_tcl_cli_no_args COMMAND pntr_tcl_cli resources/script_no_args.tcl -- WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

    # A size too big for an int fails, rather than wrapping around, and so does one over PNTR_TCL_MAX_SIZE.
    add_test(NAME pntr_tcl_cli_size_overflow COMMAND pntr_tcl_cli --size=4294967297x10)
    set_tests_properties(pntr_tcl_cli_size_overflow PROPERTIES PASS_REGULAR_EXPRESSION "--size must be from 1x1 to 16384x16384")
    add_test(NAME pntr_tcl_cli_size_max COMMAND pntr_tcl_cli --size=10x16385)
    set_tests_properties(pntr_tcl_cli_size_max PROPERTIES PASS_REGULAR_EXPRESSION "--size must be from 1x1 to 16384x16384")
    add_test(NAME pntr_tcl_cli_size_format COMMAND pntr_tcl_cli --size=200)
    set_tests_properties(pntr_tcl_cli_size_format PROPERTIES PASS_REGULAR_EXPRESSION "--size must be like 200x100")

    # A mistyped option fails, rather than being ignored.
    add_test(NAME pntr_tcl_cli_unknown_option COMMAND pntr_tcl_cli --sizee=20x10)
    set_tests_properties(pntr_tcl_cli_unknown_option PROPERTIES PASS_REGULAR_EXPRESSION "unknown option \"--sizee=20x10\"")
    if (UNIX)
        # exit stops there, with its code, and without one doesn't hide an earlier failure.
        add_test(NAME pntr_tcl_cli_exit COMMAND sh -c "printf 'catch {exit 3}\\nputs no\\n' | $<TARGET_FILE:pntr_tcl_cli>; echo \"exit $?\"; printf 'nope\\nexit\\n' | $<TARGET_FILE:pntr_tcl_cli>; echo \"exit $?\"")
        set_tests_properties(pntr_tcl_cli_exit PROPERTIES PASS_REGULAR_EXPRESSION "^exit 3\nerror: stdin:1: invalid command name \"nope\"\nexit 1\n$")

        # Each command from stdin replies with a line, its result or its error, without stopping.
        add_test(NAME pntr_tcl_cli_stdin COMMAND sh -c "printf 'clear red\\nputs [size]\\nassert pixel 0 0 white\\nproc twice {n} {\\n    expr {$n * 2}\\n}\\ntwice 21\\n' | $<TARGET_FILE:pntr_tcl_cli>")
        set_tests_properties(pntr_tcl_cli_stdin PROPERTIES PASS_REGULAR_EXPRESSION "^\n256 256\n\nerror: stdin:3: pixel 0 0 is #e62937ff, not white\n\n42\n$")

        # Each reply is one line, with newlines and backslashes escaped, and return isn't an error.
        add_test(NAME pntr_tcl_cli_stdin_replies COMMAND sh -c "printf 'set x \"a\\\\nb\\\\\\\\c\"\\nerror \"bad\\\\nthing\"\\nreturn 5\\n' | $<TARGET_FILE:pntr_tcl_cli>")
        set_tests_properties(pntr_tcl_cli_stdin_replies PROPERTIES PASS_REGULAR_EXPRESSION "^a\\\\nb\\\\\\\\c\nerror: stdin:2: bad\\\\nthing\n5\n$")

        # A command that's unfinished when the input ends fails, saying what it's missing.
        add_test(NAME pntr_tcl_cli_stdin_unfinished COMMAND sh -c "printf 'size\\nproc f {} {\\n    size\\n' | $<TARGET_FILE:pntr_tcl_cli>; echo \"exit $?\"")
        set_tests_properties(pntr_tcl_cli_stdin_unfinished PROPERTIES PASS_REGULAR_EXPRESSION "^256 256\nerror: stdin:2: missing close-brace\nexit 1\n$")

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

        # exit in a file stops the files after it.
        add_test(NAME pntr_tcl_cli_exit_file COMMAND sh -c "$<TARGET_FILE:pntr_tcl_cli> resources/script_exit.tcl resources/script_error.tcl 2>&1; echo exit $?" WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})
        set_tests_properties(pntr_tcl_cli_exit_file PROPERTIES PASS_REGULAR_EXPRESSION "^exit 0\n$")

        # A line longer than the buffer is still counted as one line.
        add_test(NAME pntr_tcl_cli_stdin_long_line COMMAND sh -c "printf 'set a %05000d\\nnope\\n' 0 | $<TARGET_FILE:pntr_tcl_cli>")
        set_tests_properties(pntr_tcl_cli_stdin_long_line PROPERTIES PASS_REGULAR_EXPRESSION "\nerror: stdin:2: invalid command name \"nope\"\n$")
    endif()
endif()
