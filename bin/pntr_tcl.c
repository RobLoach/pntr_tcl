/**
 * pntr_tcl: Runs Tcl scripts that draw on, check and save an image, with pntr_tcl.
 *
 *     pntr_tcl [--size=WIDTHxHEIGHT] [--update] [--limit=COMMANDS] [file.tcl ...]
 *
 * The image starts blank, at 256x256 unless --size says otherwise, and the size command can
 * change it. With --update, assert image saves the image as the reference. Each script, or each
 * command from stdin, can run at most --limit commands, 1000000 unless it says otherwise, or 0
 * for no limit, so that one that never ends, like while 1 {}, fails rather than running forever.
 *
 * Files stop at the first error, printing where it is. With no files, commands come from stdin,
 * each running once it's complete, so another program can drive it: each replies with a line,
 * which is its result, or "error: stdin:3: ..." without stopping, and a command left unfinished
 * at the end is an error too. Either way, the exit code is 1 if anything failed, or an option
 * isn't known.
 *
 *     pntr_tcl --size=200x200 face.tcl
 *     printf 'clear red\nscreenshot red.png\n' | pntr_tcl
 */
#include <stdio.h> // fgets(), fprintf()
#include <stdlib.h> // strtol(), malloc()
#include <string.h> // strncmp(), memcpy()

#define PNTR_ENABLE_DEFAULT_FONT
#define PNTR_ENABLE_TTF
#define PNTR_IMPLEMENTATION
#include "pntr.h"

#define PNTR_TCL_IMPLEMENTATION
#include "../pntr_tcl.h"

/**
 * Runs the commands from stdin, each once it's complete, replying to each with a line.
 *
 * @return False if any command failed.
 */
static bool run_stdin(pntr_tcl* tcl) {
    bool succeeded = true;
    char line[4096];
    size_t length = 0;
    size_t capacity = 4096;
    char* command = (char*)malloc(capacity);
    if (command == NULL) {
        return false;
    }
    command[0] = '\0';
    int lines = 0;
    int start = 1;
    for (;;) {
        bool ended = fgets(line, sizeof(line), stdin) == NULL;
        if (!ended) {
            size_t lineLength = strlen(line);
            if (length + lineLength + 1 > capacity) {
                capacity = (length + lineLength + 1) * 2;
                char* grown = (char*)realloc(command, capacity);
                if (grown == NULL) {
                    succeeded = false;
                    break;
                }
                command = grown;
            }
            memcpy(command + length, line, lineLength + 1);
            length += lineLength;

            // A line longer than the buffer comes in pieces, so it's only counted, and run, once it ends.
            if (lineLength > 0 && line[lineLength - 1] == '\n') {
                lines++;
            }
            else if (!feof(stdin)) {
                continue;
            }
            if (!pntr_tcl_is_complete(command)) {
                continue;
            }
        }
        else if (length == 0) {
            break;
        }

        // A source error already says which file and line it's on, so it's only given that location.
        pntr_unload_memory(tcl->located);
        tcl->located = NULL;
        if (ended) {
            // What's left at the end never finished, like a brace that isn't closed.
            succeeded = false;
            printf("error: stdin:%d: incomplete command\n", start);
        }
        else if (TCL_Eval(tcl->tcl, command) == TCL_OK) {
            printf("%s\n", TCL_GetResult(tcl->tcl));
        }
        else {
            succeeded = false;
            const char* error = TCL_GetResult(tcl->tcl);
            if (tcl->located != NULL && strcmp(error, tcl->located) == 0) {
                printf("error: %s\n", error);
            }
            else {
                int errorLine = TCL_GetErrorLine(tcl->tcl);
                printf("error: stdin:%d: %s\n", start + ((errorLine > 0) ? errorLine - 1 : 0), error);
            }
        }
        fflush(stdout);
        length = 0;
        command[0] = '\0';
        start = lines + 1;
        if (ended) {
            break;
        }
    }
    free(command);
    return succeeded;
}

int main(int argc, char* argv[]) {
    int width = 256;
    int height = 256;
    bool update = false;
    long limit = 1000000;
    int files = 0;
    for (int i = 1; i < argc; i++) {
        if (strncmp(argv[i], "--size=", 7) == 0) {
            // Checked as longs, as casting them first would wrap ones too big for an int.
            char* end = NULL;
            long w = strtol(argv[i] + 7, &end, 10);
            long h = (end != NULL && *end == 'x') ? strtol(end + 1, &end, 10) : 0;
            if (w <= 0 || h <= 0 || w > PNTR_TCL_MAX_INT || h > PNTR_TCL_MAX_INT || end == NULL || *end != '\0') {
                fprintf(stderr, "pntr_tcl: --size must be like 200x100\n");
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
            printf("pntr_tcl [--size=WIDTHxHEIGHT] [--update] [--limit=COMMANDS] [file.tcl ...]\n");
            return 0;
        }
        else if (strncmp(argv[i], "--", 2) == 0) {
            fprintf(stderr, "pntr_tcl: unknown option \"%s\"\n", argv[i]);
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

    bool succeeded = true;
    if (files > 0) {
        for (int i = 1; i < argc && succeeded; i++) {
            if (strncmp(argv[i], "--", 2) != 0) {
                succeeded = pntr_tcl_eval_file(tcl, argv[i]);
            }
        }
    }
    else {
        succeeded = run_stdin(tcl);
    }

    if (!succeeded && files > 0) {
        fflush(stdout);
        fprintf(stderr, "%s\n", pntr_tcl_error(tcl));
    }
    pntr_unload_tcl(tcl);
    pntr_unload_image(image);
    return succeeded ? 0 : 1;
}
