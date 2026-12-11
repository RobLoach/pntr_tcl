/**
 * pntr_tcl_web: Runs Tcl scripts that draw on an image, for the pntr_tcl sandbox in the browser.
 *
 * Each run runs the script on a fresh image, as if it were sandbox.tcl in the samples directory,
 * so that errors say where they are, like "sandbox.tcl:3: ...", and the samples' files, like the
 * font, are found. After it, the image's pixels, what puts printed and the error, if any, stay
 * around for JavaScript to read, until the next run.
 *
 *     pntr_tcl_web_run("clear red\nputs [size]", 256, 256);
 */
#include <stdio.h> // snprintf()
#include <stdlib.h> // realloc(), free()
#include <string.h> // strlen(), memcpy()
#include <unistd.h> // chdir()

#include <emscripten.h>

/**
 * Collects what puts prints, to stdout or stderr, for pntr_tcl_web_output().
 */
static void pntr_tcl_web_puts(const char* text, size_t length);
#define PNTR_TCL_PUTS(tcl, text, length) ((void)(tcl), pntr_tcl_web_puts((text), (length)))
#define PNTR_TCL_PUTS_ERROR(tcl, text, length) ((void)(tcl), pntr_tcl_web_puts((text), (length)))

#define PNTR_ENABLE_DEFAULT_FONT
#define PNTR_ENABLE_TTF
#define PNTR_IMPLEMENTATION
#include "pntr.h"

/**
 * The widest and tallest the image can be, to start with or from size, scale or rotate, as the browser
 * has less memory to spare, and JavaScript copies the pixels again to show them.
 */
#define PNTR_TCL_MAX_SIZE 4096

#define PNTR_TCL_IMPLEMENTATION
#include "pntr_tcl.h"

/**
 * The most that puts can print in one run, so that one printing in a loop can't use up the memory.
 */
#define PNTR_TCL_WEB_MAX_OUTPUT (1024 * 1024)

static pntr_image* pntr_tcl_web_image = NULL;
static char* pntr_tcl_web_error_text = NULL;
static char* pntr_tcl_web_output_text = NULL;
static size_t pntr_tcl_web_output_length = 0;
static size_t pntr_tcl_web_output_capacity = 0;

static void pntr_tcl_web_puts(const char* text, size_t length) {
    if (pntr_tcl_web_output_length + length > PNTR_TCL_WEB_MAX_OUTPUT) {
        return;
    }
    if (pntr_tcl_web_output_length + length + 1 > pntr_tcl_web_output_capacity) {
        size_t capacity = (pntr_tcl_web_output_length + length + 1) * 2;
        char* grown = (char*)realloc(pntr_tcl_web_output_text, capacity);
        if (grown == NULL) {
            return;
        }
        pntr_tcl_web_output_text = grown;
        pntr_tcl_web_output_capacity = capacity;
    }
    memcpy(pntr_tcl_web_output_text + pntr_tcl_web_output_length, text, length);
    pntr_tcl_web_output_length += length;
    pntr_tcl_web_output_text[pntr_tcl_web_output_length] = '\0';
}

/**
 * Keeps a copy of the error, for pntr_tcl_web_error().
 */
static void pntr_tcl_web_set_error(const char* error) {
    free(pntr_tcl_web_error_text);
    size_t length = strlen(error);
    pntr_tcl_web_error_text = (char*)malloc(length + 1);
    if (pntr_tcl_web_error_text != NULL) {
        memcpy(pntr_tcl_web_error_text, error, length + 1);
    }
}

/**
 * Runs a script on a fresh, blank image of the given size.
 *
 * @return 1 on success, or 0 when it failed, with pntr_tcl_web_error() saying why.
 */
EMSCRIPTEN_KEEPALIVE int pntr_tcl_web_run(const char* script, int width, int height) {
    pntr_unload_image(pntr_tcl_web_image);
    pntr_tcl_web_image = NULL;
    pntr_tcl_web_output_length = 0;
    if (pntr_tcl_web_output_text != NULL) {
        pntr_tcl_web_output_text[0] = '\0';
    }
    pntr_tcl_web_set_error("");

    // Files that scripts use, like the samples' font, are next to the samples.
    if (chdir("/samples") != 0) {
        pntr_tcl_web_set_error("couldn't find the samples");
        return 0;
    }
    if (width <= 0 || height <= 0 || width > PNTR_TCL_MAX_SIZE || height > PNTR_TCL_MAX_SIZE) {
        char error[64];
        snprintf(error, sizeof(error), "the size must be from 1x1 to %dx%d", PNTR_TCL_MAX_SIZE, PNTR_TCL_MAX_SIZE);
        pntr_tcl_web_set_error(error);
        return 0;
    }
    pntr_tcl_web_image = pntr_gen_image_color(width, height, PNTR_BLANK);
    pntr_tcl* tcl = (pntr_tcl_web_image != NULL) ? pntr_load_tcl(pntr_tcl_web_image) : NULL;
    if (tcl == NULL) {
        pntr_tcl_web_set_error("couldn't create the image");
        return 0;
    }

    // Scripts that never end, or nest too deeply for the stack, fail rather than hanging the page.
    TCL_SetCommandLimit(tcl->tcl, 1000000);
    TCL_SetDepthLimit(tcl->tcl, 200);
    TCL_SetStringLimit(tcl->tcl, 16 * 1024 * 1024);

    bool succeeded = pntr_tcl_eval_named(tcl, script, "sandbox.tcl");
    if (!succeeded) {
        pntr_tcl_web_set_error(pntr_tcl_error(tcl));
    }
    pntr_unload_tcl(tcl);
    return succeeded ? 1 : 0;
}

/**
 * The image's RGBA pixels, a row after another, from the last run.
 */
EMSCRIPTEN_KEEPALIVE unsigned char* pntr_tcl_web_pixels(void) {
    return (pntr_tcl_web_image != NULL) ? (unsigned char*)pntr_tcl_web_image->data : NULL;
}

EMSCRIPTEN_KEEPALIVE int pntr_tcl_web_width(void) {
    return (pntr_tcl_web_image != NULL) ? pntr_tcl_web_image->width : 0;
}

EMSCRIPTEN_KEEPALIVE int pntr_tcl_web_height(void) {
    return (pntr_tcl_web_image != NULL) ? pntr_tcl_web_image->height : 0;
}

/**
 * The error from the last run, like "sandbox.tcl:3: ...", or an empty string.
 */
EMSCRIPTEN_KEEPALIVE const char* pntr_tcl_web_error(void) {
    return (pntr_tcl_web_error_text != NULL) ? pntr_tcl_web_error_text : "";
}

/**
 * What puts printed in the last run.
 */
EMSCRIPTEN_KEEPALIVE const char* pntr_tcl_web_output(void) {
    return (pntr_tcl_web_output_text != NULL) ? pntr_tcl_web_output_text : "";
}
