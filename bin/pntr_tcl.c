/**
 * pntr_tcl: Runs Tcl scripts that draw on, check and save an image, with pntr_tcl.
 *
 *     pntr_tcl [--size=WIDTHxHEIGHT] [--update] [--limit=COMMANDS] [file.tcl ...] [-- arg ...]
 *
 * The image starts blank, at 256x256 unless --size says otherwise, and the size command can
 * change it, either way up to PNTR_TCL_MAX_SIZE, 16384x16384 unless it's defined otherwise. With --update, assert image saves the image as the reference. Each script, or each
 * command from stdin, can run at most --limit commands, 1000000 unless it says otherwise, or 0
 * for no limit, so that one that never ends, like while 1 {}, fails rather than running forever.
 *
 * Files stop at the first error, printing where it is. With no files, commands come from stdin,
 * each running once it's complete, so another program can drive it: each replies with a line,
 * which is its result, or "error: stdin:3: ..." without stopping. One that's unfinished when the
 * input ends fails, like in a file. Either way, the exit code is 1 if anything failed.
 *
 * Along with pntr_tcl's commands, exit ?code? stops there, without running any more files or
 * commands, with an exit code from 0 to 255. Without one, it's 0, or 1 if anything failed before it.
 *
 * The arguments after -- are the scripts' $argv, with $argc of them, like Tcl's tclsh, and $argv0
 * is the first file.
 *
 *     pntr_tcl --size=200x200 face.tcl
 *     printf 'clear red\nscreenshot red.png\n' | pntr_tcl
 *     pntr_tcl badge.tcl -- "Rob Loach" gold
 */
#include <stdio.h> // fprintf()
#include <stdlib.h> // strtol()
#include <string.h> // strncmp()

#define PNTR_ENABLE_DEFAULT_FONT
#define PNTR_ENABLE_TTF
#define PNTR_IMPLEMENTATION
#include "pntr.h"

#define PNTR_TCL_IMPLEMENTATION
#include "../pntr_tcl.h"

/**
 * What the exit command did, in pntr_tcl::userData.
 */
typedef struct exit_state {
    bool exited; /**< Whether a script called exit. */
    int code; /**< The exit code it gave. */
} exit_state;

/**
 * exit ?code?: Stops running scripts.
 */
static TCL_Result command_exit(TCL* tcl, int argc, const char* argv[], void* userdata) {
    exit_state* state = (exit_state*)userdata;
    int code = 0;
    if (TCL_CheckArgs(tcl, argc, 0, 1, "exit ?code?") != TCL_OK || (argc > 1 && pntr_tcl_get_int(tcl, argv[1], &code) != TCL_OK)) {
        return TCL_ERROR;
    }
    // The system only keeps the lowest 8 bits, so 256 would be a success.
    if (code < 0 || code > 255) {
        return TCL_Error(tcl, "exit code must be from 0 to 255");
    }
    state->exited = true;
    state->code = code;
    return TCL_Stop(tcl);
}

int main(int argc, char* argv[]) {
    int width = 256;
    int height = 256;
    bool update = false;
    long limit = 1000000;
    int files = 0;
    int last = argc; // Past the last option or file, which is where -- is.
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--") == 0) {
            last = i;
            break;
        }
        else if (strncmp(argv[i], "--size=", 7) == 0) {
            // Checked as longs, as casting them first would wrap ones too big for an int.
            char* end = NULL;
            long w = strtol(argv[i] + 7, &end, 10);
            long h = (end != NULL && *end == 'x') ? strtol(end + 1, &end, 10) : 0;
            if (end == NULL || *end != '\0' || w == 0 || h == 0) {
                fprintf(stderr, "pntr_tcl: --size must be like 200x100\n");
                return 1;
            }
            if (w < 1 || h < 1 || w > PNTR_TCL_MAX_SIZE || h > PNTR_TCL_MAX_SIZE) {
                fprintf(stderr, "pntr_tcl: --size must be from 1x1 to %dx%d\n", PNTR_TCL_MAX_SIZE, PNTR_TCL_MAX_SIZE);
                return 1;
            }
            width = (int)w;
            height = (int)h;
        }
        else if (strcmp(argv[i], "--update") == 0) {
            update = true;
        }
        else if (strncmp(argv[i], "--limit=", 8) == 0) {
            char* end = NULL;
            limit = strtol(argv[i] + 8, &end, 10);
            if (limit < 0 || limit > 2147483647L || end == argv[i] + 8 || *end != '\0') {
                fprintf(stderr, "pntr_tcl: --limit must be a number of commands, or 0 for no limit\n");
                return 1;
            }
        }
        else if (strcmp(argv[i], "--help") == 0) {
            printf("pntr_tcl [--size=WIDTHxHEIGHT] [--update] [--limit=COMMANDS] [file.tcl ...] [-- arg ...]\n");
            return 0;
        }
        else if (argv[i][0] == '-') {
            fprintf(stderr, "pntr_tcl: unknown option \"%s\", see --help\n", argv[i]);
            return 1;
        }
        else {
            files++;
        }
    }

    pntr_image* image = pntr_gen_image_color(width, height, PNTR_BLANK);
    pntr_tcl* tcl = (image != NULL) ? pntr_load_tcl(image) : NULL;
    if (tcl == NULL) {
        fprintf(stderr, "pntr_tcl: %s\n", pntr_get_error());
        pntr_unload_image(image);
        return 1;
    }
    tcl->update = update;
    TCL_SetCommandLimit(tcl->tcl, (int)limit);
    exit_state state = {false, 0};

    // argv0, argv and argc, like Tcl's tclsh, with the arguments after --.
    const char* first = "pntr_tcl";
    for (int i = 1; i < last; i++) {
        if (strncmp(argv[i], "--", 2) != 0) {
            first = argv[i];
            break;
        }
    }
    int count = (last < argc) ? argc - last - 1 : 0;
    if (!pntr_tcl_set_args(tcl, first, count, (const char* const*)argv + last + 1) || TCL_CreateCommand(tcl->tcl, "exit", command_exit, &state, NULL) != TCL_OK) {
        fprintf(stderr, "pntr_tcl: out of memory\n");
        pntr_unload_tcl(tcl);
        pntr_unload_image(image);
        return 1;
    }

    bool succeeded = true;
    if (files > 0) {
        for (int i = 1; i < last && succeeded && !state.exited; i++) {
            if (strncmp(argv[i], "--", 2) != 0) {
                succeeded = pntr_tcl_eval_file(tcl, argv[i]);
            }
        }
    }
    else {
        succeeded = pntr_tcl_eval_stdin(tcl);
    }

    if (!succeeded && files > 0) {
        fflush(stdout);
        fprintf(stderr, "%s\n", pntr_tcl_error(tcl));
    }
    pntr_unload_tcl(tcl);
    pntr_unload_image(image);
    return (state.code != 0) ? state.code : (succeeded ? 0 : 1);
}
