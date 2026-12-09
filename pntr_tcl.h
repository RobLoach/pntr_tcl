/*
 * pntr_tcl.h - Draw, check and save pntr images with Tcl scripts
 *
 * Website:
 *   https://github.com/robloach/pntr_tcl
 *
 * License:
 *   pntr_tcl: Draw, check and save pntr images with Tcl scripts
 *   Copyright (C) 2026 Rob Loach (https://robloach.net)
 *
 *   This software is provided 'as-is', without any express or implied
 *   warranty.  In no event will the authors be held liable for any damages
 *   arising from the use of this software.
 *
 *   Permission is granted to anyone to use this software for any purpose,
 *   including commercial applications, and to alter it and redistribute it
 *   freely, subject to the following restrictions:
 *
 *   1. The origin of this software must not be misrepresented; you must not
 *       claim that you wrote the original software. If you use this software
 *       in a product, an acknowledgment in the product documentation would be
 *       appreciated but is not required.
 *   2. Altered source versions must be plainly marked as such, and must not be
 *       misrepresented as being the original software.
 *   3. This notice may not be removed or altered from any source distribution.
 */
#ifndef PNTR_TCL_H__
#define PNTR_TCL_H__

/**
 * @defgroup pntr_tcl pntr_tcl
 * @{
 *
 * @brief Draw, check and save pntr images with [Tcl](https://www.tcl-lang.org/) scripts, through
 * [MicroTCL](https://github.com/RobLoach/MicroTCL).
 *
 * Include pntr.h first, then pntr_tcl.h. In one source file, define `PNTR_TCL_IMPLEMENTATION`
 * before including it, which also adds MicroTCL's implementation.
 *
 * @code
 * #define PNTR_IMPLEMENTATION
 * #include "pntr.h"
 *
 * #define PNTR_TCL_IMPLEMENTATION
 * #include "pntr_tcl.h"
 *
 * pntr_image* image = pntr_gen_image_color(200, 200, PNTR_BLACK);
 * pntr_tcl* tcl = pntr_load_tcl(image);
 * if (!pntr_tcl_eval_file(tcl, "face.tcl")) {
 *     printf("%s\n", pntr_tcl_error(tcl)); // Like "face.tcl:3: invalid command name "nope""
 * }
 * pntr_unload_tcl(tcl);
 * @endcode
 *
 * @code
 * # face.tcl
 * clear #87ceeb
 * fillcircle 100 105 70 #ffd93b
 * foreach x {75 125} {
 *     fillcircle $x 85 9 black
 * }
 * arc 100 105 38 25 155 black 3
 * text 76 12 black "Hello!"
 * assert pixel 100 105 #ffd93b
 * assert {[size] eq "200 200"}
 * screenshot face.png
 * @endcode
 *
 * Along with the Tcl commands of MicroTCL, like `set`, `proc`, `foreach` and `expr`, the commands are:
 *
 * | Command | Description |
 * | --- | --- |
 * | `clear color` | Fill the image with a color. |
 * | `pixel x y ?color?` | Draw a pixel, or get the color of one in the image, like `#e62937ff`. |
 * | `rect x y width height color ?thickness?` | Draw a rectangle outline. |
 * | `fillrect x y width height color` | Draw a filled rectangle. |
 * | `roundrect x y width height radius color ?thickness?` | Draw a rounded rectangle outline. |
 * | `fillroundrect x y width height radius color` | Draw a filled rounded rectangle. |
 * | `line x1 y1 x2 y2 color ?thickness?` | Draw a line. |
 * | `polyline color ?thickness? x1 y1 x2 y2 ...` | Draw connected lines. |
 * | `triangle x1 y1 x2 y2 x3 y3 color ?thickness?` | Draw a triangle outline. |
 * | `filltriangle x1 y1 x2 y2 x3 y3 color` | Draw a filled triangle. |
 * | `polygon color ?thickness? x1 y1 x2 y2 x3 y3 ...` | Draw a polygon outline. |
 * | `fillpolygon color x1 y1 x2 y2 x3 y3 ...` | Draw a filled polygon. |
 * | `circle x y radius color ?thickness?` | Draw a circle outline. |
 * | `fillcircle x y radius color` | Draw a filled circle. |
 * | `ellipse x y radiusX radiusY color ?thickness?` | Draw an ellipse outline. |
 * | `fillellipse x y radiusX radiusY color` | Draw a filled ellipse. |
 * | `arc x y radius start end color ?thickness?` | Draw an arc, in degrees clockwise from the right. |
 * | `gradient x y width height topLeft topRight bottomLeft bottomRight` | Draw a rectangle blending between its corner colors. |
 * | `text x y color text` | Draw text with pntr_tcl::font, or the default font. |
 * | `textsize text` | Get how big text is when drawn, as "width height". |
 * | `font file ?size?`, `font file characters`, `font default` | Use a TTF font, a BMFont image with its characters, or the default font. |
 * | `image file x y` | Draw an image file. |
 * | `size ?width height ?color??` | Get the image's size as "width height", or resize the canvas, keeping the image at the top left. |
 * | `flip ?direction?` | Mirror the image, `horizontal` by default, `vertical` or `both`. |
 * | `rotate degrees ?smooth?` | Rotate the image clockwise, growing the canvas to fit it with blank corners, or swapping its width and height for a quarter turn. |
 * | `scale factor ?smooth?`, `scale width height ?smooth?` | Stretch the image by a factor, like `2` or `0.5`, or to a size. |
 * | `crop x y width height` | Cut the image down to an area within it. |
 * | `screenshot file ?scale?` | Save the image, optionally scaled up. |
 * | `ascii ?columns?` | Get the image as ASCII art. |
 * | `assert expression ?message?` | Fail unless the expression is true. |
 * | `assert image file ?tolerance? ?diff?` | Fail unless the image matches the file, optionally saving a diff. |
 * | `assert pixel x y color ?tolerance?` | Fail unless the pixel is the color. |
 * | `ignore x y width height`, `ignore none` | Have `assert image` ignore an area, like a clock, or stop ignoring them. |
 * | `source file` | Run another script, relative to the one running. |
 * | `puts ?-nonewline? text` | Print text, through PNTR_TCL_PUTS. |
 *
 * Files that `image`, `font`, `screenshot` and `assert image` use are relative to the script running,
 * like with `source`, or to the current directory when no script file is running.
 *
 * `rotate` and `scale` keep pixels sharp, for pixel art, unless they're `smooth`. The commands that change
 * the image's size, `size`, `rotate`, `scale` and `crop`, change it in place, so pntr_tcl::image stays the same pointer.
 *
 * Colors are names like `red`, in any case, or hex like `#ff0000`, `#ff000080`, `#f00` and
 * `#f008`. The names are pntr's: black, white, raywhite, gray, lightgray, darkgray, red, maroon, orange, yellow,
 * gold, green, lime, darkgreen, skyblue, blue, darkblue, purple, violet, darkpurple, pink,
 * magenta, beige, brown, darkbrown and blank. The tolerance is how far each color channel may be
 * from the expected one, from 0 to 255. With pntr_tcl::update set, `assert image` saves the
 * image to the file rather than comparing with it, which updates reference images.
 *
 * Numbers are from -1000000 to 1000000, which is far beyond any image, while keeping drawing fast.
 * Thicknesses are from 1 to 64, ellipse radii and rounded corners are from 0 to 30000, and font
 * sizes are from 1 to 256.
 *
 * For a script that isn't in a file, pntr_tcl_eval() runs it, and pntr_tcl_eval_named() runs it
 * as if it were a file, so errors say where they are in it, and the files it uses are relative to it.
 *
 * Add your own commands to pntr_tcl::tcl with TCL_CreateCommand(), and get the pntr_tcl back
 * in them with pntr_tcl_get().
 *
 * Configuration:
 * - PNTR_TCL_IMPLEMENTATION: Define in one source file to add the implementation.
 * - PNTR_TCL_MICROTCL_H: The path to MicroTCL.h. Defaults to the one in the external directory.
 * - PNTR_TCL_NO_MICROTCL_IMPLEMENTATION: Don't add MicroTCL's implementation, when it's elsewhere.
 *   Otherwise, MicroTCL's memory goes through pntr_load_memory(), pntr_unload_memory() and
 *   pntr_memory_copy(), unless MICROTCL_MALLOC, MICROTCL_FREE or MICROTCL_MEMCPY say otherwise.
 * - PNTR_TCL_MAX_IGNORED: The most areas that `assert image` can ignore. Defaults to 16.
 * - PNTR_TCL_MAX_INT: The largest whole number that a command takes. Defaults to 1000000.
 * - PNTR_TCL_MAX_THICKNESS: The thickest that lines can be. Defaults to 64.
 * - PNTR_TCL_MAX_ELLIPSE: The largest radius of an ellipse or a rounded corner. Defaults to 30000.
 * - PNTR_TCL_MAX_FONT_SIZE: The largest size of a TTF font. Defaults to 256.
 * - PNTR_TCL_PUTS(tcl, text, length): Where `puts` writes, given the pntr_tcl. Defaults to stdout,
 *   or nowhere with PNTR_NO_STDIO.
 *
 * @see https://github.com/RobLoach/MicroTCL
 */

#ifndef PNTR_TCL_MICROTCL_H
    /**
     * The path to MicroTCL.h, which defaults to the one in the external directory.
     */
    #define PNTR_TCL_MICROTCL_H "external/MicroTCL.h"
#endif
#include PNTR_TCL_MICROTCL_H

#ifndef PNTR_TCL_MAX_INT
    /**
     * The largest whole number that a command takes, like a position, size, radius or thickness,
     * which is far beyond any image, while keeping drawing fast.
     */
    #define PNTR_TCL_MAX_INT 1000000
#endif

#ifndef PNTR_TCL_MAX_THICKNESS
    /**
     * The thickest that lines can be. pntr draws them a point at a time, with the thickness squared
     * at each, so thicker would be slow.
     */
    #define PNTR_TCL_MAX_THICKNESS 64
#endif

#ifndef PNTR_TCL_MAX_ELLIPSE
    /**
     * The largest an ellipse's radius can be, so that pntr's math on it doesn't overflow, and the
     * largest a rounded rectangle's corners can be, as they're drawn a point at a time.
     */
    #define PNTR_TCL_MAX_ELLIPSE 30000
#endif

#ifndef PNTR_TCL_MAX_FONT_SIZE
    /**
     * The largest size of a TTF font. pntr bakes all of its characters into an image, which grows
     * with the size squared, so larger would take a lot of memory.
     */
    #define PNTR_TCL_MAX_FONT_SIZE 256
#endif

#ifndef PNTR_TCL_MAX_IGNORED
    /**
     * The most areas that `assert image` can be told to ignore.
     */
    #define PNTR_TCL_MAX_IGNORED 16
#endif

#ifdef __cplusplus
extern "C" {
#endif

/**
 * A Tcl interpreter with commands that draw on, check and save an image.
 *
 * @see pntr_load_tcl()
 */
typedef struct pntr_tcl {
    TCL* tcl; /**< The interpreter, to evaluate with or add commands to. Its user data is this pntr_tcl. */
    pntr_image* image; /**< The image that the commands draw on and check. */
    pntr_font* font; /**< The font for the text command. When NULL, the default font is used. */
    void* userData; /**< Custom data, for the application's own commands. */
    bool update; /**< When true, `assert image` saves the image rather than comparing with it. */
    const char* fileName; /**< The file being run, which the files it uses are relative to, or NULL. */
    pntr_font* defaultFont; /**< The default font, once loaded for the text command. */
    pntr_font* loadedFont; /**< The font loaded by the font command, which is unloaded with the interpreter. */
    pntr_rectangle ignored[PNTR_TCL_MAX_IGNORED]; /**< The areas that `assert image` ignores. */
    int ignoredCount; /**< How many areas `assert image` ignores. */
    char* located; /**< The last error that was given a location, so a `source` error isn't given two. */
    char* error; /**< The last error, with where it is, from pntr_tcl_error(). */
} pntr_tcl;

/**
 * Creates a Tcl interpreter with the commands that draw on and check the image.
 *
 * @param image The image to draw on and check. Can be changed later through pntr_tcl::image.
 *
 * @return The new interpreter, or NULL on failure, or when the image is NULL. Unload it with pntr_unload_tcl().
 */
PNTR_API pntr_tcl* pntr_load_tcl(pntr_image* image);

/**
 * Unloads an interpreter. The image is not unloaded.
 *
 * @param tcl The interpreter to unload.
 */
PNTR_API void pntr_unload_tcl(pntr_tcl* tcl);

/**
 * Evaluates a script.
 *
 * @param tcl The interpreter.
 * @param script The script.
 *
 * @return True on success. On failure, pntr_tcl_error() says what failed, and where.
 */
PNTR_API bool pntr_tcl_eval(pntr_tcl* tcl, const char* script);

/**
 * Evaluates a script as if it were the given file, without reading it. Errors say where they are in it, like
 * `sandbox.tcl:3: ...`, and files that it uses, like with `source` or `image`, are relative to it.
 *
 * @param tcl The interpreter.
 * @param script The script.
 * @param fileName The file that the script is as if it were, or NULL to evaluate it like pntr_tcl_eval().
 *
 * @return True on success. On failure, pntr_tcl_error() says what failed, and where.
 */
PNTR_API bool pntr_tcl_eval_named(pntr_tcl* tcl, const char* script, const char* fileName);

/**
 * Loads and evaluates a script file. Files that it uses, like with `source` or `image`, are relative to it.
 *
 * @param tcl The interpreter.
 * @param fileName The file to run.
 *
 * @return True on success. On failure, pntr_tcl_error() says what failed, and where.
 */
PNTR_API bool pntr_tcl_eval_file(pntr_tcl* tcl, const char* fileName);

/**
 * Gets the last error, with where it is, like `face.tcl:3: invalid command name "nope"`.
 *
 * @param tcl The interpreter.
 *
 * @return The error, or the result of the last evaluation if it succeeded.
 */
PNTR_API const char* pntr_tcl_error(pntr_tcl* tcl);

/**
 * Gets the pntr_tcl of an interpreter, from within a command added to it.
 *
 * @param tcl The interpreter, as passed to the command.
 *
 * @return The pntr_tcl.
 */
PNTR_API pntr_tcl* pntr_tcl_get(TCL* tcl);

/**
 * Parses a color, like "red", "#ff0000" or "#ff000080", setting an error on failure.
 *
 * @param tcl The interpreter, for the error.
 * @param text The text to parse.
 * @param color Where to put the color.
 *
 * @return TCL_OK, or TCL_ERROR.
 */
PNTR_API TCL_Result pntr_tcl_get_color(TCL* tcl, const char* text, pntr_color* color);

/**
 * Parses a whole number that fits in an int, setting an error on failure.
 *
 * @param tcl The interpreter, for the error.
 * @param text The text to parse.
 * @param value Where to put the number.
 *
 * @return TCL_OK, or TCL_ERROR.
 */
PNTR_API TCL_Result pntr_tcl_get_int(TCL* tcl, const char* text, int* value);

/**
 * Whether a script is complete, with its braces, brackets and quotes closed, and not ending with a
 * backslash. Reading a script a line at a time, like from stdin, this says when to run it.
 *
 * @param script The script so far.
 *
 * @return True when it's complete.
 */
PNTR_API bool pntr_tcl_is_complete(const char* script);

#ifdef __cplusplus
}
#endif

/**
 * @}
 */

#endif  // PNTR_TCL_H__

#ifdef PNTR_TCL_IMPLEMENTATION
#ifndef PNTR_TCL_IMPLEMENTATION_ONCE
#define PNTR_TCL_IMPLEMENTATION_ONCE

#ifndef PNTR_TCL_NO_MICROTCL_IMPLEMENTATION
    // MicroTCL's memory goes through pntr's, so PNTR_MALLOC, PNTR_FREE and PNTR_MEMCPY apply to it.
    #ifndef MICROTCL_MALLOC
        #define MICROTCL_MALLOC(size) pntr_load_memory(size)
    #endif
    #ifndef MICROTCL_FREE
        #define MICROTCL_FREE(pointer) pntr_unload_memory(pointer)
    #endif
    #ifndef MICROTCL_MEMCPY
        #define MICROTCL_MEMCPY(destination, source, size) pntr_memory_copy((destination), (void*)(size_t)(source), (size))
    #endif
    #define MICROTCL_IMPLEMENTATION
    #include PNTR_TCL_MICROTCL_H
#endif

#include <string.h> // strcmp(), strlen(), memcpy()

#ifndef PNTR_TCL_PUTS
    #ifdef PNTR_NO_STDIO
        #define PNTR_TCL_PUTS(tcl, text, length) ((void)(tcl), (void)(text), (void)(length))
    #else
        #include <stdio.h> // fwrite()
        /**
         * Where `puts` writes, given the pntr_tcl, the text and its length. Defaults to stdout.
         */
        #define PNTR_TCL_PUTS(tcl, text, length) ((void)(tcl), fwrite((text), 1, (length), stdout))
    #endif
#endif

// Sine and cosine for arcs, from pntr when its implementation is here, or math.h otherwise.
#if defined(PNTR_SINF) && defined(PNTR_COSF)
    #define PNTR_TCL_SINF PNTR_SINF
    #define PNTR_TCL_COSF PNTR_COSF
#else
    #include <math.h> // sinf(), cosf()
    #define PNTR_TCL_SINF sinf
    #define PNTR_TCL_COSF cosf
#endif
#define PNTR_TCL_PI 3.14159265f

/**
 * The most points an arc is drawn with, and the most a polygon can have.
 */
#define PNTR_TCL_MAX_POINTS 512


#ifdef __cplusplus
extern "C" {
#endif

PNTR_API pntr_tcl* pntr_tcl_get(TCL* tcl) {
    return (pntr_tcl*)TCL_GetUserData(tcl);
}

/**
 * Writes the output of `puts` through PNTR_TCL_PUTS.
 */
static void _pntr_tcl_puts(TCL* tcl, const char* text, size_t length, void* userdata) {
    (void)tcl;
    PNTR_TCL_PUTS((pntr_tcl*)userdata, text, length);
}

/**
 * Checks how many arguments a command has, failing with its usage otherwise.
 */
static TCL_Result _pntr_tcl_args(TCL* tcl, int argc, int minimum, int maximum, const char* usage) {
    if (argc - 1 < minimum || (maximum >= 0 && argc - 1 > maximum)) {
        return TCL_WrongArgs(tcl, usage);
    }
    return TCL_OK;
}

PNTR_API TCL_Result pntr_tcl_get_int(TCL* tcl, const char* text, int* value) {
    int number = 0;
    if (TCL_ParseInt(tcl, text, &number) != TCL_OK) {
        return TCL_ERROR;
    }
    // Far beyond any image, while small enough that drawing with it can't overflow or run forever.
    if (number > PNTR_TCL_MAX_INT || number < -PNTR_TCL_MAX_INT) {
        return TCL_Error(tcl, "expected a number from -%d to %d but got \"%s\"", PNTR_TCL_MAX_INT, PNTR_TCL_MAX_INT, text);
    }
    *value = number;
    return TCL_OK;
}

static int _pntr_tcl_hex(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

/**
 * Whether the two strings are equal, ignoring ASCII case. strcasecmp() isn't on every compiler.
 */
static bool _pntr_tcl_equals_nocase(const char* a, const char* b) {
    for (; *a != '\0' && *b != '\0'; a++, b++) {
        char x = (*a >= 'A' && *a <= 'Z') ? (char)(*a - 'A' + 'a') : *a;
        char y = (*b >= 'A' && *b <= 'Z') ? (char)(*b - 'A' + 'a') : *b;
        if (x != y) {
            return false;
        }
    }
    return *a == *b;
}

PNTR_API TCL_Result pntr_tcl_get_color(TCL* tcl, const char* text, pntr_color* color) {
    // Hex, like #ff0000 or #ff000080, or short, like #f00 or #f008.
    if (text[0] == '#') {
        size_t length = strlen(text + 1);
        unsigned char channels[4] = {0, 0, 0, 255};
        bool valid = length == 3 || length == 4 || length == 6 || length == 8;
        size_t digits = (length <= 4) ? 1 : 2;
        for (size_t i = 0; valid && i < length; i += digits) {
            int high = _pntr_tcl_hex(text[1 + i]);
            int low = (digits == 1) ? high : _pntr_tcl_hex(text[2 + i]);
            valid = high >= 0 && low >= 0;
            channels[i / digits] = (unsigned char)(high * 16 + low);
        }
        if (valid) {
            *color = pntr_new_color(channels[0], channels[1], channels[2], channels[3]);
            return TCL_OK;
        }
    }

    // Not static, as pntr's colors aren't constant expressions.
    const struct {
        const char* name;
        pntr_color color;
    } colors[] = {
        {"black", PNTR_BLACK},
        {"white", PNTR_WHITE},
        {"raywhite", PNTR_RAYWHITE},
        {"gray", PNTR_GRAY},
        {"lightgray", PNTR_LIGHTGRAY},
        {"darkgray", PNTR_DARKGRAY},
        {"red", PNTR_RED},
        {"maroon", PNTR_MAROON},
        {"orange", PNTR_ORANGE},
        {"yellow", PNTR_YELLOW},
        {"gold", PNTR_GOLD},
        {"green", PNTR_GREEN},
        {"lime", PNTR_LIME},
        {"darkgreen", PNTR_DARKGREEN},
        {"skyblue", PNTR_SKYBLUE},
        {"blue", PNTR_BLUE},
        {"darkblue", PNTR_DARKBLUE},
        {"purple", PNTR_PURPLE},
        {"violet", PNTR_VIOLET},
        {"darkpurple", PNTR_DARKPURPLE},
        {"pink", PNTR_PINK},
        {"magenta", PNTR_MAGENTA},
        {"beige", PNTR_BEIGE},
        {"brown", PNTR_BROWN},
        {"darkbrown", PNTR_DARKBROWN},
        {"blank", PNTR_BLANK},
    };
    for (size_t i = 0; i < sizeof(colors) / sizeof(colors[0]); i++) {
        if (_pntr_tcl_equals_nocase(text, colors[i].name)) {
            *color = colors[i].color;
            return TCL_OK;
        }
    }
    return TCL_Error(tcl, "expected a color like red or #ff0000 but got \"%s\"", text);
}

/**
 * Parses the whole numbers of the arguments from first, setting an error on the first that isn't.
 */
static TCL_Result _pntr_tcl_ints(TCL* tcl, const char* argv[], int first, int count, int* values) {
    for (int i = 0; i < count; i++) {
        if (pntr_tcl_get_int(tcl, argv[first + i], &values[i]) != TCL_OK) {
            return TCL_ERROR;
        }
    }
    return TCL_OK;
}

/**
 * Adds an offset to a position, rounded to the nearest whole number, and clamped so that a huge
 * radius can't overflow.
 */
static int _pntr_tcl_offset(int base, float offset) {
    float limit = (float)PNTR_TCL_MAX_INT;
    offset = (offset > limit) ? limit : (offset < -limit) ? -limit : offset;
    long long value = (long long)base + ((offset >= 0.0f) ? (long long)(offset + 0.5f) : -(long long)(-offset + 0.5f));
    return (value > PNTR_TCL_MAX_INT) ? PNTR_TCL_MAX_INT : (value < -PNTR_TCL_MAX_INT) ? -PNTR_TCL_MAX_INT : (int)value;
}

/**
 * Whether the two colors are within the tolerance of each other, for every channel.
 */
static bool _pntr_tcl_colors_match(pntr_color a, pntr_color b, int tolerance) {
    int channels[4] = {
        (int)a.rgba.r - (int)b.rgba.r,
        (int)a.rgba.g - (int)b.rgba.g,
        (int)a.rgba.b - (int)b.rgba.b,
        (int)a.rgba.a - (int)b.rgba.a,
    };
    for (int i = 0; i < 4; i++) {
        if (channels[i] > tolerance || -channels[i] > tolerance) {
            return false;
        }
    }
    return true;
}

// Drawing

static TCL_Result _pntr_tcl_clear(TCL* tcl, int argc, const char* argv[], void* userdata) {
    pntr_color color;
    if (_pntr_tcl_args(tcl, argc, 1, 1, "clear color") != TCL_OK || pntr_tcl_get_color(tcl, argv[1], &color) != TCL_OK) {
        return TCL_ERROR;
    }
    pntr_clear_background(((pntr_tcl*)userdata)->image, color);
    return TCL_OK;
}

/**
 * Sets an error if x y is outside of the image.
 */
static TCL_Result _pntr_tcl_inside(TCL* tcl, pntr_image* image, int x, int y) {
    if (x < 0 || y < 0 || x >= image->width || y >= image->height) {
        return TCL_Error(tcl, "%d %d is outside of the %dx%d image", x, y, image->width, image->height);
    }
    return TCL_OK;
}

static TCL_Result _pntr_tcl_pixel(TCL* tcl, int argc, const char* argv[], void* userdata) {
    int v[2];
    pntr_color color;
    if (_pntr_tcl_args(tcl, argc, 2, 3, "pixel x y ?color?") != TCL_OK || _pntr_tcl_ints(tcl, argv, 1, 2, v) != TCL_OK) {
        return TCL_ERROR;
    }

    // Without a color, get it, as hex with the alpha. Drawing outside of the image does nothing.
    if (argc == 3) {
        if (_pntr_tcl_inside(tcl, ((pntr_tcl*)userdata)->image, v[0], v[1]) != TCL_OK) {
            return TCL_ERROR;
        }
        color = pntr_image_get_color(((pntr_tcl*)userdata)->image, v[0], v[1]);
        return TCL_SetResultf(tcl, "#%02x%02x%02x%02x", color.rgba.r, color.rgba.g, color.rgba.b, color.rgba.a);
    }
    if (pntr_tcl_get_color(tcl, argv[3], &color) != TCL_OK) {
        return TCL_ERROR;
    }
    pntr_draw_point(((pntr_tcl*)userdata)->image, v[0], v[1], color);
    return TCL_OK;
}

/**
 * Parses a line thickness, from 1 to PNTR_TCL_MAX_THICKNESS.
 */
static TCL_Result _pntr_tcl_thickness(TCL* tcl, const char* text, int* thickness) {
    if (pntr_tcl_get_int(tcl, text, thickness) != TCL_OK) {
        return TCL_ERROR;
    }
    if (*thickness < 1 || *thickness > PNTR_TCL_MAX_THICKNESS) {
        return TCL_Error(tcl, "thickness must be from 1 to %d", PNTR_TCL_MAX_THICKNESS);
    }
    return TCL_OK;
}

/**
 * Fails unless an ellipse's radii are from 0 to PNTR_TCL_MAX_ELLIPSE.
 */
static TCL_Result _pntr_tcl_ellipse_radii(TCL* tcl, int radiusX, int radiusY) {
    if (radiusX < 0 || radiusY < 0 || radiusX > PNTR_TCL_MAX_ELLIPSE || radiusY > PNTR_TCL_MAX_ELLIPSE) {
        return TCL_Error(tcl, "an ellipse's radii must be from 0 to %d", PNTR_TCL_MAX_ELLIPSE);
    }
    return TCL_OK;
}

/**
 * Fails unless a rounded rectangle's corner radius is from 0 to PNTR_TCL_MAX_ELLIPSE.
 */
static TCL_Result _pntr_tcl_corner_radius(TCL* tcl, int radius) {
    if (radius < 0 || radius > PNTR_TCL_MAX_ELLIPSE) {
        return TCL_Error(tcl, "radius must be from 0 to %d", PNTR_TCL_MAX_ELLIPSE);
    }
    return TCL_OK;
}

/**
 * Runs the commands shaped like "name ints... color ?thickness?", like rect and line.
 */
static TCL_Result _pntr_tcl_shape(TCL* tcl, int argc, const char* argv[], int ints, bool thick, const char* usage, int* v, pntr_color* color, int* thickness) {
    if (_pntr_tcl_args(tcl, argc, ints + 1, thick ? ints + 2 : ints + 1, usage) != TCL_OK || _pntr_tcl_ints(tcl, argv, 1, ints, v) != TCL_OK || pntr_tcl_get_color(tcl, argv[ints + 1], color) != TCL_OK) {
        return TCL_ERROR;
    }
    *thickness = 1;
    if (thick && argc > ints + 2) {
        return _pntr_tcl_thickness(tcl, argv[ints + 2], thickness);
    }
    return TCL_OK;
}

static TCL_Result _pntr_tcl_rect(TCL* tcl, int argc, const char* argv[], void* userdata) {
    int v[4], thickness;
    pntr_color color;
    if (_pntr_tcl_shape(tcl, argc, argv, 4, true, "rect x y width height color ?thickness?", v, &color, &thickness) != TCL_OK) {
        return TCL_ERROR;
    }
    pntr_draw_rectangle_thick(((pntr_tcl*)userdata)->image, v[0], v[1], v[2], v[3], thickness, color);
    return TCL_OK;
}

static TCL_Result _pntr_tcl_fillrect(TCL* tcl, int argc, const char* argv[], void* userdata) {
    int v[4], thickness;
    pntr_color color;
    if (_pntr_tcl_shape(tcl, argc, argv, 4, false, "fillrect x y width height color", v, &color, &thickness) != TCL_OK) {
        return TCL_ERROR;
    }
    pntr_draw_rectangle_fill(((pntr_tcl*)userdata)->image, v[0], v[1], v[2], v[3], color);
    return TCL_OK;
}

static TCL_Result _pntr_tcl_roundrect(TCL* tcl, int argc, const char* argv[], void* userdata) {
    int v[5], thickness;
    pntr_color color;
    if (_pntr_tcl_shape(tcl, argc, argv, 5, true, "roundrect x y width height radius color ?thickness?", v, &color, &thickness) != TCL_OK || _pntr_tcl_corner_radius(tcl, v[4]) != TCL_OK) {
        return TCL_ERROR;
    }
    pntr_draw_rectangle_thick_rounded(((pntr_tcl*)userdata)->image, v[0], v[1], v[2], v[3], v[4], v[4], v[4], v[4], thickness, color);
    return TCL_OK;
}

static TCL_Result _pntr_tcl_fillroundrect(TCL* tcl, int argc, const char* argv[], void* userdata) {
    int v[5], thickness;
    pntr_color color;
    if (_pntr_tcl_shape(tcl, argc, argv, 5, false, "fillroundrect x y width height radius color", v, &color, &thickness) != TCL_OK || _pntr_tcl_corner_radius(tcl, v[4]) != TCL_OK) {
        return TCL_ERROR;
    }
    pntr_draw_rectangle_rounded_fill(((pntr_tcl*)userdata)->image, v[0], v[1], v[2], v[3], v[4], color);
    return TCL_OK;
}

static TCL_Result _pntr_tcl_line(TCL* tcl, int argc, const char* argv[], void* userdata) {
    int v[4], thickness;
    pntr_color color;
    if (_pntr_tcl_shape(tcl, argc, argv, 4, true, "line x1 y1 x2 y2 color ?thickness?", v, &color, &thickness) != TCL_OK) {
        return TCL_ERROR;
    }
    pntr_draw_line_thick(((pntr_tcl*)userdata)->image, v[0], v[1], v[2], v[3], thickness, color);
    return TCL_OK;
}

static TCL_Result _pntr_tcl_triangle(TCL* tcl, int argc, const char* argv[], void* userdata) {
    int v[6], thickness;
    pntr_color color;
    if (_pntr_tcl_shape(tcl, argc, argv, 6, true, "triangle x1 y1 x2 y2 x3 y3 color ?thickness?", v, &color, &thickness) != TCL_OK) {
        return TCL_ERROR;
    }
    pntr_draw_triangle_thick(((pntr_tcl*)userdata)->image, v[0], v[1], v[2], v[3], v[4], v[5], thickness, color);
    return TCL_OK;
}

static TCL_Result _pntr_tcl_filltriangle(TCL* tcl, int argc, const char* argv[], void* userdata) {
    int v[6], thickness;
    pntr_color color;
    if (_pntr_tcl_shape(tcl, argc, argv, 6, false, "filltriangle x1 y1 x2 y2 x3 y3 color", v, &color, &thickness) != TCL_OK) {
        return TCL_ERROR;
    }
    pntr_draw_triangle_fill(((pntr_tcl*)userdata)->image, v[0], v[1], v[2], v[3], v[4], v[5], color);
    return TCL_OK;
}

static TCL_Result _pntr_tcl_circle(TCL* tcl, int argc, const char* argv[], void* userdata) {
    int v[3], thickness;
    pntr_color color;
    if (_pntr_tcl_shape(tcl, argc, argv, 3, true, "circle x y radius color ?thickness?", v, &color, &thickness) != TCL_OK) {
        return TCL_ERROR;
    }
    pntr_draw_circle_thick(((pntr_tcl*)userdata)->image, v[0], v[1], v[2], thickness, color);
    return TCL_OK;
}

static TCL_Result _pntr_tcl_fillcircle(TCL* tcl, int argc, const char* argv[], void* userdata) {
    int v[3], thickness;
    pntr_color color;
    if (_pntr_tcl_shape(tcl, argc, argv, 3, false, "fillcircle x y radius color", v, &color, &thickness) != TCL_OK) {
        return TCL_ERROR;
    }
    pntr_draw_circle_fill(((pntr_tcl*)userdata)->image, v[0], v[1], v[2], color);
    return TCL_OK;
}

static TCL_Result _pntr_tcl_ellipse(TCL* tcl, int argc, const char* argv[], void* userdata) {
    int v[4], thickness;
    pntr_color color;
    if (_pntr_tcl_shape(tcl, argc, argv, 4, true, "ellipse x y radiusX radiusY color ?thickness?", v, &color, &thickness) != TCL_OK || _pntr_tcl_ellipse_radii(tcl, v[2], v[3]) != TCL_OK) {
        return TCL_ERROR;
    }
    pntr_draw_ellipse_thick(((pntr_tcl*)userdata)->image, v[0], v[1], v[2], v[3], thickness, color);
    return TCL_OK;
}

static TCL_Result _pntr_tcl_fillellipse(TCL* tcl, int argc, const char* argv[], void* userdata) {
    int v[4], thickness;
    pntr_color color;
    if (_pntr_tcl_shape(tcl, argc, argv, 4, false, "fillellipse x y radiusX radiusY color", v, &color, &thickness) != TCL_OK || _pntr_tcl_ellipse_radii(tcl, v[2], v[3]) != TCL_OK) {
        return TCL_ERROR;
    }
    pntr_draw_ellipse_fill(((pntr_tcl*)userdata)->image, v[0], v[1], v[2], v[3], color);
    return TCL_OK;
}

/**
 * Runs polyline, polygon and fillpolygon: a color, an optional thickness, then pairs of points.
 */
static TCL_Result _pntr_tcl_points(TCL* tcl, int argc, const char* argv[], pntr_tcl* state, int minimum, bool thick, int kind, const char* usage) {
    pntr_color color;
    if (argc < 2 || pntr_tcl_get_color(tcl, argv[1], &color) != TCL_OK) {
        return (argc < 2) ? TCL_WrongArgs(tcl, usage) : TCL_ERROR;
    }
    int first = (thick && argc % 2 == 1) ? 3 : 2;
    int thickness = 1;
    if (first == 3 && _pntr_tcl_thickness(tcl, argv[2], &thickness) != TCL_OK) {
        return TCL_ERROR;
    }
    int count = (argc - first) / 2;
    if (count < minimum || (argc - first) % 2 != 0 || count > PNTR_TCL_MAX_POINTS) {
        return TCL_WrongArgs(tcl, usage);
    }

    pntr_vector points[PNTR_TCL_MAX_POINTS];
    for (int i = 0; i < count; i++) {
        if (pntr_tcl_get_int(tcl, argv[first + i * 2], &points[i].x) != TCL_OK || pntr_tcl_get_int(tcl, argv[first + i * 2 + 1], &points[i].y) != TCL_OK) {
            return TCL_ERROR;
        }
    }
    if (kind == 0) {
        pntr_draw_polyline_thick(state->image, points, count, thickness, color);
    }
    else if (kind == 1) {
        pntr_draw_polygon_thick(state->image, points, count, thickness, color);
    }
    else {
        pntr_draw_polygon_fill(state->image, points, count, color);
    }
    return TCL_OK;
}

static TCL_Result _pntr_tcl_polyline(TCL* tcl, int argc, const char* argv[], void* userdata) {
    return _pntr_tcl_points(tcl, argc, argv, (pntr_tcl*)userdata, 2, true, 0, "polyline color ?thickness? x1 y1 x2 y2 ...");
}

static TCL_Result _pntr_tcl_polygon(TCL* tcl, int argc, const char* argv[], void* userdata) {
    return _pntr_tcl_points(tcl, argc, argv, (pntr_tcl*)userdata, 3, true, 1, "polygon color ?thickness? x1 y1 x2 y2 x3 y3 ...");
}

static TCL_Result _pntr_tcl_fillpolygon(TCL* tcl, int argc, const char* argv[], void* userdata) {
    return _pntr_tcl_points(tcl, argc, argv, (pntr_tcl*)userdata, 3, false, 2, "fillpolygon color x1 y1 x2 y2 x3 y3 ...");
}

static TCL_Result _pntr_tcl_arc(TCL* tcl, int argc, const char* argv[], void* userdata) {
    int v[2] = {0, 0};
    float radius = 0.0f;
    float start = 0.0f;
    float end = 0.0f;
    pntr_color color = PNTR_BLANK;
    int thickness = 1;
    if (_pntr_tcl_args(tcl, argc, 6, 7, "arc x y radius start end color ?thickness?") != TCL_OK || _pntr_tcl_ints(tcl, argv, 1, 2, v) != TCL_OK ||
        TCL_ParseFloat(tcl, argv[3], &radius) != TCL_OK || TCL_ParseFloat(tcl, argv[4], &start) != TCL_OK || TCL_ParseFloat(tcl, argv[5], &end) != TCL_OK ||
        pntr_tcl_get_color(tcl, argv[6], &color) != TCL_OK || (argc > 7 && _pntr_tcl_thickness(tcl, argv[7], &thickness) != TCL_OK)) {
        return TCL_ERROR;
    }
    if (!(radius >= 0.0f && radius <= (float)PNTR_TCL_MAX_INT)) {
        return TCL_Error(tcl, "radius must be from 0 to %d", PNTR_TCL_MAX_INT);
    }

    // Points along the arc, about two pixels apart, from the start to the end angle inclusive.
    float sweep = (end > start) ? end - start : start - end;
    float length = radius * sweep * PNTR_TCL_PI / 180.0f / 2.0f;
    int segments = (length < (float)(PNTR_TCL_MAX_POINTS - 5)) ? (int)length + 4 : PNTR_TCL_MAX_POINTS - 1;
    pntr_vector points[PNTR_TCL_MAX_POINTS];
    for (int i = 0; i <= segments; i++) {
        float angle = (start + (end - start) * (float)i / (float)segments) * PNTR_TCL_PI / 180.0f;
        points[i].x = _pntr_tcl_offset(v[0], radius * PNTR_TCL_COSF(angle));
        points[i].y = _pntr_tcl_offset(v[1], radius * PNTR_TCL_SINF(angle));
    }
    pntr_draw_polyline_thick(((pntr_tcl*)userdata)->image, points, segments + 1, thickness, color);
    return TCL_OK;
}

static TCL_Result _pntr_tcl_gradient(TCL* tcl, int argc, const char* argv[], void* userdata) {
    int v[4];
    pntr_color corners[4];
    if (_pntr_tcl_args(tcl, argc, 8, 8, "gradient x y width height topLeft topRight bottomLeft bottomRight") != TCL_OK || _pntr_tcl_ints(tcl, argv, 1, 4, v) != TCL_OK) {
        return TCL_ERROR;
    }
    for (int i = 0; i < 4; i++) {
        if (pntr_tcl_get_color(tcl, argv[5 + i], &corners[i]) != TCL_OK) {
            return TCL_ERROR;
        }
    }
    pntr_draw_rectangle_gradient(((pntr_tcl*)userdata)->image, v[0], v[1], v[2], v[3], corners[0], corners[1], corners[2], corners[3]);
    return TCL_OK;
}

/**
 * The font that text is drawn with: pntr_tcl::font, or the default font, setting an error when
 * there's neither.
 */
static pntr_font* _pntr_tcl_font_for_text(TCL* tcl, pntr_tcl* state) {
    if (state->font != NULL) {
        return state->font;
    }
    if (state->defaultFont == NULL) {
        state->defaultFont = pntr_load_font_default();
    }
    if (state->defaultFont == NULL) {
        TCL_Error(tcl, "no font, set pntr_tcl::font or define PNTR_ENABLE_DEFAULT_FONT");
    }
    return state->defaultFont;
}

static TCL_Result _pntr_tcl_text(TCL* tcl, int argc, const char* argv[], void* userdata) {
    pntr_tcl* state = (pntr_tcl*)userdata;
    int v[2];
    pntr_color color;
    if (_pntr_tcl_args(tcl, argc, 4, 4, "text x y color text") != TCL_OK || _pntr_tcl_ints(tcl, argv, 1, 2, v) != TCL_OK || pntr_tcl_get_color(tcl, argv[3], &color) != TCL_OK) {
        return TCL_ERROR;
    }
    pntr_font* font = _pntr_tcl_font_for_text(tcl, state);
    if (font == NULL) {
        return TCL_ERROR;
    }
    pntr_draw_text(state->image, font, argv[4], v[0], v[1], color);
    return TCL_OK;
}

static TCL_Result _pntr_tcl_textsize(TCL* tcl, int argc, const char* argv[], void* userdata) {
    if (_pntr_tcl_args(tcl, argc, 1, 1, "textsize text") != TCL_OK) {
        return TCL_ERROR;
    }
    pntr_font* font = _pntr_tcl_font_for_text(tcl, (pntr_tcl*)userdata);
    if (font == NULL) {
        return TCL_ERROR;
    }
    pntr_vector size = pntr_measure_text_ex(font, argv[1], 0);
    return TCL_SetResultf(tcl, "%d %d", size.x, size.y);
}

/**
 * Resolves a path relative to the directory of the file being run, like C's \#include. Free it with pntr_unload_memory().
 */
static char* _pntr_tcl_path(pntr_tcl* state, const char* path) {
    bool absolute = path[0] == '/' || path[0] == '\\' || (path[0] != '\0' && path[1] == ':');
    size_t directory = 0;
    if (state->fileName != NULL && !absolute) {
        for (size_t i = 0; state->fileName[i] != '\0'; i++) {
            if (state->fileName[i] == '/' || state->fileName[i] == '\\') {
                directory = i + 1;
            }
        }
    }
    size_t length = strlen(path);
    char* resolved = (char*)pntr_load_memory(directory + length + 1);
    if (resolved != NULL) {
        if (directory > 0) {
            memcpy(resolved, state->fileName, directory);
        }
        memcpy(resolved + directory, path, length + 1);
    }
    return resolved;
}

/**
 * Whether the file name ends with the extension, ignoring case.
 */
static bool _pntr_tcl_has_extension(const char* fileName, const char* extension) {
    size_t length = strlen(fileName);
    size_t extensionLength = strlen(extension);
    if (length < extensionLength) {
        return false;
    }
    for (size_t i = 0; i < extensionLength; i++) {
        char c = fileName[length - extensionLength + i];
        if (c >= 'A' && c <= 'Z') {
            c = (char)(c - 'A' + 'a');
        }
        if (c != extension[i]) {
            return false;
        }
    }
    return true;
}

static TCL_Result _pntr_tcl_font(TCL* tcl, int argc, const char* argv[], void* userdata) {
    pntr_tcl* state = (pntr_tcl*)userdata;
    if (_pntr_tcl_args(tcl, argc, 1, 2, "font file ?size?, font file characters, or font default") != TCL_OK) {
        return TCL_ERROR;
    }
    pntr_font* font = NULL;
    if (strcmp(argv[1], "default") == 0 && argc > 2) {
        return TCL_WrongArgs(tcl, "font file ?size?, font file characters, or font default");
    }
    if (strcmp(argv[1], "default") != 0) {
        bool ttf = _pntr_tcl_has_extension(argv[1], ".ttf");
        int size = 16;
        if (ttf && argc > 2 && pntr_tcl_get_int(tcl, argv[2], &size) != TCL_OK) {
            return TCL_ERROR;
        }
        if (ttf && (size < 1 || size > PNTR_TCL_MAX_FONT_SIZE)) {
            return TCL_Error(tcl, "font size must be from 1 to %d", PNTR_TCL_MAX_FONT_SIZE);
        }

        // A BMFont image is followed by the characters it has.
        if (!ttf && argc < 3) {
            return TCL_WrongArgs(tcl, "font file characters");
        }
        char* path = _pntr_tcl_path(state, argv[1]);
        if (path == NULL) {
            return TCL_Error(tcl, "out of memory");
        }
        font = ttf ? pntr_load_font_ttf(path, size) : pntr_load_font_bmf(path, argv[2]);
        if (font == NULL) {
            // Without PNTR_ENABLE_TTF, TTF fonts never load, so say why.
            const char* reason = "";
#ifndef PNTR_ENABLE_TTF
            reason = ttf ? ", which needs PNTR_ENABLE_TTF" : "";
#endif
            TCL_Error(tcl, "couldn't load \"%s\"%s", path, reason);
            pntr_unload_memory(path);
            return TCL_ERROR;
        }
        pntr_unload_memory(path);
    }

    // Replace the font the interpreter loaded before.
    pntr_unload_font(state->loadedFont);
    state->loadedFont = font;
    state->font = font;
    return TCL_OK;
}

static TCL_Result _pntr_tcl_image(TCL* tcl, int argc, const char* argv[], void* userdata) {
    int v[2];
    if (_pntr_tcl_args(tcl, argc, 3, 3, "image file x y") != TCL_OK || _pntr_tcl_ints(tcl, argv, 2, 2, v) != TCL_OK) {
        return TCL_ERROR;
    }
    char* path = _pntr_tcl_path((pntr_tcl*)userdata, argv[1]);
    if (path == NULL) {
        return TCL_Error(tcl, "out of memory");
    }
    pntr_image* image = pntr_load_image(path);
    if (image == NULL) {
        TCL_Error(tcl, "couldn't load \"%s\"", path);
        pntr_unload_memory(path);
        return TCL_ERROR;
    }
    pntr_unload_memory(path);
    pntr_draw_image(((pntr_tcl*)userdata)->image, image, v[0], v[1]);
    pntr_unload_image(image);
    return TCL_OK;
}

// Image

static TCL_Result _pntr_tcl_size(TCL* tcl, int argc, const char* argv[], void* userdata) {
    pntr_tcl* state = (pntr_tcl*)userdata;
    if (argc == 1) {
        return TCL_SetResultf(tcl, "%d %d", state->image->width, state->image->height);
    }
    int v[2];
    pntr_color fill = PNTR_BLANK;
    if (_pntr_tcl_args(tcl, argc, 2, 3, "size ?width height ?color??") != TCL_OK || _pntr_tcl_ints(tcl, argv, 1, 2, v) != TCL_OK ||
        (argc > 3 && pntr_tcl_get_color(tcl, argv[3], &fill) != TCL_OK)) {
        return TCL_ERROR;
    }
    if (v[0] <= 0 || v[1] <= 0) {
        return TCL_Error(tcl, "width and height must be positive");
    }

    // The canvas is resized in place, so the image stays the same pointer.
    if (!pntr_image_resize_canvas(state->image, v[0], v[1], 0, 0, fill)) {
        return TCL_Error(tcl, "couldn't resize to %dx%d", v[0], v[1]);
    }
    return TCL_OK;
}

/**
 * Replaces the image's pixels with the transformed ones, which are unloaded. The canvas is resized in place,
 * like with `size`, so the image stays the same pointer, which the application owns.
 */
static TCL_Result _pntr_tcl_adopt(TCL* tcl, pntr_tcl* state, pntr_image* transformed) {
    if (transformed == NULL) {
        return TCL_Error(tcl, "couldn't transform the image");
    }
    if (!pntr_image_resize_canvas(state->image, transformed->width, transformed->height, 0, 0, PNTR_BLANK)) {
        TCL_Error(tcl, "couldn't resize to %dx%d", transformed->width, transformed->height);
        pntr_unload_image(transformed);
        return TCL_ERROR;
    }
    // Copied rather than drawn, so transparent pixels stay as they are rather than being blended.
    for (int y = 0; y < transformed->height; y++) {
        memcpy(&PNTR_PIXEL(state->image, 0, y), &PNTR_PIXEL(transformed, 0, y), (size_t)transformed->width * sizeof(pntr_color));
    }
    pntr_unload_image(transformed);
    return TCL_OK;
}

/**
 * Parses the optional filter of `rotate` and `scale`: nearest neighbor, which keeps pixel art crisp, unless it's smooth.
 */
static TCL_Result _pntr_tcl_filter(TCL* tcl, const char* text, pntr_filter* filter) {
    if (strcmp(text, "smooth") != 0) {
        return TCL_Error(tcl, "expected smooth but got \"%s\"", text);
    }
    *filter = PNTR_FILTER_BILINEAR;
    return TCL_OK;
}

static TCL_Result _pntr_tcl_flip(TCL* tcl, int argc, const char* argv[], void* userdata) {
    if (_pntr_tcl_args(tcl, argc, 0, 1, "flip ?horizontal|vertical|both?") != TCL_OK) {
        return TCL_ERROR;
    }
    const char* direction = (argc > 1) ? argv[1] : "horizontal";
    bool both = strcmp(direction, "both") == 0;
    bool horizontal = both || strcmp(direction, "horizontal") == 0;
    bool vertical = both || strcmp(direction, "vertical") == 0;
    if (!horizontal && !vertical) {
        return TCL_Error(tcl, "expected horizontal, vertical or both but got \"%s\"", direction);
    }
    pntr_image_flip(((pntr_tcl*)userdata)->image, horizontal, vertical);
    return TCL_OK;
}

static TCL_Result _pntr_tcl_rotate(TCL* tcl, int argc, const char* argv[], void* userdata) {
    pntr_tcl* state = (pntr_tcl*)userdata;
    float degrees = 0.0f;
    pntr_filter filter = PNTR_FILTER_NEARESTNEIGHBOR;
    if (_pntr_tcl_args(tcl, argc, 1, 2, "rotate degrees ?smooth?") != TCL_OK || TCL_ParseFloat(tcl, argv[1], &degrees) != TCL_OK ||
        (argc > 2 && _pntr_tcl_filter(tcl, argv[2], &filter) != TCL_OK)) {
        return TCL_ERROR;
    }
    if (!(degrees >= -(float)PNTR_TCL_MAX_INT && degrees <= (float)PNTR_TCL_MAX_INT)) {
        return TCL_Error(tcl, "degrees must be from -%d to %d", PNTR_TCL_MAX_INT, PNTR_TCL_MAX_INT);
    }
    // Clockwise, like `arc`. pntr_image_rotate() says it turns clockwise, though positive degrees turn counterclockwise.
    return _pntr_tcl_adopt(tcl, state, pntr_image_rotate(state->image, -degrees, filter));
}

static TCL_Result _pntr_tcl_scale(TCL* tcl, int argc, const char* argv[], void* userdata) {
    pntr_tcl* state = (pntr_tcl*)userdata;
    pntr_filter filter = PNTR_FILTER_NEARESTNEIGHBOR;
    if (argc > 2 && strcmp(argv[argc - 1], "smooth") == 0) {
        filter = PNTR_FILTER_BILINEAR;
        argc--;
    }
    if (_pntr_tcl_args(tcl, argc, 1, 2, "scale factor ?smooth?, or scale width height ?smooth?") != TCL_OK) {
        return TCL_ERROR;
    }

    // A factor scales both sides, rounding down like pntr_image_scale().
    int v[2];
    if (argc == 2) {
        float factor = 0.0f;
        if (TCL_ParseFloat(tcl, argv[1], &factor) != TCL_OK) {
            return TCL_ERROR;
        }
        double width = (double)state->image->width * (double)factor;
        double height = (double)state->image->height * (double)factor;
        if (!(width >= 1.0 && height >= 1.0 && width < (double)PNTR_TCL_MAX_INT + 1.0 && height < (double)PNTR_TCL_MAX_INT + 1.0)) {
            return TCL_Error(tcl, "the scaled width and height must be from 1 to %d", PNTR_TCL_MAX_INT);
        }
        v[0] = (int)width;
        v[1] = (int)height;
    }
    else if (_pntr_tcl_ints(tcl, argv, 1, 2, v) != TCL_OK) {
        return TCL_ERROR;
    }
    if (v[0] <= 0 || v[1] <= 0) {
        return TCL_Error(tcl, "width and height must be positive");
    }
    return _pntr_tcl_adopt(tcl, state, pntr_image_resize(state->image, v[0], v[1], filter));
}

static TCL_Result _pntr_tcl_crop(TCL* tcl, int argc, const char* argv[], void* userdata) {
    pntr_tcl* state = (pntr_tcl*)userdata;
    int v[4];
    if (_pntr_tcl_args(tcl, argc, 4, 4, "crop x y width height") != TCL_OK || _pntr_tcl_ints(tcl, argv, 1, 4, v) != TCL_OK) {
        return TCL_ERROR;
    }
    if (v[2] <= 0 || v[3] <= 0) {
        return TCL_Error(tcl, "width and height must be positive");
    }
    if (v[0] < 0 || v[1] < 0 || v[0] + v[2] > state->image->width || v[1] + v[3] > state->image->height) {
        return TCL_Error(tcl, "%d %d %d %d is outside of the %dx%d image", v[0], v[1], v[2], v[3], state->image->width, state->image->height);
    }

    // Cropped in place, so the image stays the same pointer.
    if (!pntr_image_crop(state->image, v[0], v[1], v[2], v[3])) {
        return TCL_Error(tcl, "couldn't crop to %dx%d", v[2], v[3]);
    }
    return TCL_OK;
}

static TCL_Result _pntr_tcl_screenshot(TCL* tcl, int argc, const char* argv[], void* userdata) {
    pntr_tcl* state = (pntr_tcl*)userdata;
    int scale = 1;
    if (_pntr_tcl_args(tcl, argc, 1, 2, "screenshot file ?scale?") != TCL_OK || (argc > 2 && pntr_tcl_get_int(tcl, argv[2], &scale) != TCL_OK)) {
        return TCL_ERROR;
    }
    if (scale <= 0) {
        return TCL_Error(tcl, "scale must be positive");
    }
    pntr_image* image = state->image;
    if (scale > 1) {
        image = pntr_image_scale(state->image, (float)scale, (float)scale, PNTR_FILTER_NEARESTNEIGHBOR);
        if (image == NULL) {
            return TCL_Error(tcl, "couldn't scale the image");
        }
    }
    char* path = _pntr_tcl_path(state, argv[1]);
    bool saved = path != NULL && pntr_save_image(image, path);
    if (image != state->image) {
        pntr_unload_image(image);
    }
    TCL_Result result = saved ? TCL_OK : (path == NULL) ? TCL_Error(tcl, "out of memory") : TCL_Error(tcl, "couldn't save \"%s\"", path);
    pntr_unload_memory(path);
    return result;
}

static TCL_Result _pntr_tcl_ascii(TCL* tcl, int argc, const char* argv[], void* userdata) {
    pntr_tcl* state = (pntr_tcl*)userdata;
    int columns = 80;
    if (_pntr_tcl_args(tcl, argc, 0, 1, "ascii ?columns?") != TCL_OK || (argc > 1 && pntr_tcl_get_int(tcl, argv[1], &columns) != TCL_OK)) {
        return TCL_ERROR;
    }
    if (columns <= 0 || columns > 1000) {
        return TCL_Error(tcl, "columns must be from 1 to 1000");
    }

    // Characters are about twice as tall as they are wide.
    int rows = columns * state->image->height / state->image->width / 2;
    rows = (rows > 0) ? rows : 1;
    pntr_image* scaled = pntr_image_resize(state->image, columns, rows, PNTR_FILTER_BILINEAR);
    if (scaled == NULL) {
        return TCL_Error(tcl, "couldn't scale the image");
    }
    unsigned char* gray = (unsigned char*)pntr_image_to_pixelformat(scaled, NULL, PNTR_PIXELFORMAT_GRAYSCALE);
    pntr_unload_image(scaled);
    char* text = (char*)pntr_load_memory((size_t)((columns + 1) * rows + 1));
    if (gray == NULL || text == NULL) {
        pntr_unload_memory(gray);
        pntr_unload_memory(text);
        return TCL_Error(tcl, "out of memory");
    }

    const char* characters = " .'`^\",:;Il!i><~+_-?][}{1)(|\\/tfjrxnuvczXYUJCLQ0OZmwqpdbkhao*#MW&8%B@$";
    size_t length = 0;
    for (int y = 0; y < rows; y++) {
        for (int x = 0; x < columns; x++) {
            text[length++] = characters[gray[y * columns + x] * 69 / 255];
        }
        if (y < rows - 1) {
            text[length++] = '\n';
        }
    }
    text[length] = '\0';
    TCL_Result result = TCL_SetResult(tcl, text);
    pntr_unload_memory(gray);
    pntr_unload_memory(text);
    return result;
}

/**
 * Whether `assert image` ignores the pixel.
 */
static bool _pntr_tcl_is_ignored(pntr_tcl* state, int x, int y) {
    for (int i = 0; i < state->ignoredCount; i++) {
        pntr_rectangle area = state->ignored[i];
        if (x >= area.x && y >= area.y && x < area.x + area.width && y < area.y + area.height) {
            return true;
        }
    }
    return false;
}

static TCL_Result _pntr_tcl_ignore(TCL* tcl, int argc, const char* argv[], void* userdata) {
    pntr_tcl* state = (pntr_tcl*)userdata;
    if (argc == 2 && strcmp(argv[1], "none") == 0) {
        state->ignoredCount = 0;
        return TCL_OK;
    }
    int v[4];
    if (_pntr_tcl_args(tcl, argc, 4, 4, "ignore x y width height, or ignore none") != TCL_OK || _pntr_tcl_ints(tcl, argv, 1, 4, v) != TCL_OK) {
        return TCL_ERROR;
    }
    if (v[2] <= 0 || v[3] <= 0) {
        return TCL_Error(tcl, "width and height must be positive");
    }
    if (state->ignoredCount >= PNTR_TCL_MAX_IGNORED) {
        return TCL_Error(tcl, "can only ignore %d areas", PNTR_TCL_MAX_IGNORED);
    }
    pntr_rectangle area = {v[0], v[1], v[2], v[3]};
    state->ignored[state->ignoredCount++] = area;
    return TCL_OK;
}

/**
 * Parses how far each color channel may be from the expected one, from 0 to 255.
 */
static TCL_Result _pntr_tcl_tolerance(TCL* tcl, const char* text, int* tolerance) {
    if (pntr_tcl_get_int(tcl, text, tolerance) != TCL_OK) {
        return TCL_ERROR;
    }
    if (*tolerance < 0 || *tolerance > 255) {
        return TCL_Error(tcl, "tolerance must be from 0 to 255");
    }
    return TCL_OK;
}

/**
 * Compares the image with the file, saving a diff to diffFileName unless it's NULL.
 */
static TCL_Result _pntr_tcl_compare_image(TCL* tcl, pntr_tcl* state, const char* fileName, int tolerance, const char* diffFileName) {
    if (state->update) {
        return pntr_save_image(state->image, fileName) ? TCL_OK : TCL_Error(tcl, "couldn't save \"%s\"", fileName);
    }

    pntr_image* expected = pntr_load_image(fileName);
    if (expected == NULL) {
        return TCL_Error(tcl, "couldn't load \"%s\"", fileName);
    }
    if (expected->width != state->image->width || expected->height != state->image->height) {
        TCL_Error(tcl, "\"%s\" is %dx%d, not %dx%d", fileName, expected->width, expected->height, state->image->width, state->image->height);
        pntr_unload_image(expected);
        return TCL_ERROR;
    }

    pntr_image* diff = (diffFileName != NULL) ? pntr_gen_image_color(expected->width, expected->height, PNTR_BLACK) : NULL;
    int different = 0;
    for (int y = 0; y < expected->height; y++) {
        for (int x = 0; x < expected->width; x++) {
            pntr_color actual = pntr_image_get_color(state->image, x, y);
            if (_pntr_tcl_is_ignored(state, x, y)) {
                if (diff != NULL) {
                    pntr_draw_point(diff, x, y, pntr_new_color(0, 0, 96, 255));
                }
            }
            else if (!_pntr_tcl_colors_match(actual, pntr_image_get_color(expected, x, y), tolerance)) {
                different++;
                if (diff != NULL) {
                    pntr_draw_point(diff, x, y, PNTR_MAGENTA);
                }
            }
            else if (diff != NULL) {
                // Matching pixels are dimmed, so the differences stand out.
                pntr_draw_point(diff, x, y, pntr_new_color((unsigned char)(actual.rgba.r / 3), (unsigned char)(actual.rgba.g / 3), (unsigned char)(actual.rgba.b / 3), 255));
            }
        }
    }
    pntr_unload_image(expected);
    if (diff != NULL) {
        if (different > 0) {
            pntr_save_image(diff, diffFileName);
        }
        pntr_unload_image(diff);
    }
    return (different > 0) ? TCL_Error(tcl, "%d pixels differ from \"%s\"", different, fileName) : TCL_OK;
}

/**
 * assert image file ?tolerance? ?diff?
 */
static TCL_Result _pntr_tcl_assert_image(TCL* tcl, int argc, const char* argv[], pntr_tcl* state) {
    int tolerance = 0;
    if (_pntr_tcl_args(tcl, argc, 2, 4, "assert image file ?tolerance? ?diff?") != TCL_OK || (argc > 3 && _pntr_tcl_tolerance(tcl, argv[3], &tolerance) != TCL_OK)) {
        return TCL_ERROR;
    }
    char* fileName = _pntr_tcl_path(state, argv[2]);
    char* diffFileName = (argc > 4) ? _pntr_tcl_path(state, argv[4]) : NULL;
    TCL_Result result = (fileName == NULL || (argc > 4 && diffFileName == NULL)) ? TCL_Error(tcl, "out of memory")
        : _pntr_tcl_compare_image(tcl, state, fileName, tolerance, diffFileName);
    pntr_unload_memory(fileName);
    pntr_unload_memory(diffFileName);
    return result;
}

/**
 * assert pixel x y color ?tolerance?
 */
static TCL_Result _pntr_tcl_assert_pixel(TCL* tcl, int argc, const char* argv[], pntr_tcl* state) {
    int v[2];
    int tolerance = 0;
    pntr_color expected;
    if (_pntr_tcl_args(tcl, argc, 4, 5, "assert pixel x y color ?tolerance?") != TCL_OK || _pntr_tcl_ints(tcl, argv, 2, 2, v) != TCL_OK ||
        pntr_tcl_get_color(tcl, argv[4], &expected) != TCL_OK || (argc > 5 && _pntr_tcl_tolerance(tcl, argv[5], &tolerance) != TCL_OK)) {
        return TCL_ERROR;
    }
    if (_pntr_tcl_inside(tcl, state->image, v[0], v[1]) != TCL_OK) {
        return TCL_ERROR;
    }
    pntr_color actual = pntr_image_get_color(state->image, v[0], v[1]);
    if (!_pntr_tcl_colors_match(actual, expected, tolerance)) {
        return TCL_Error(tcl, "pixel %d %d is #%02x%02x%02x%02x, not %s", v[0], v[1], actual.rgba.r, actual.rgba.g, actual.rgba.b, actual.rgba.a, argv[4]);
    }
    return TCL_OK;
}

static TCL_Result _pntr_tcl_assert(TCL* tcl, int argc, const char* argv[], void* userdata) {
    pntr_tcl* state = (pntr_tcl*)userdata;
    if (argc > 1 && strcmp(argv[1], "image") == 0) {
        return _pntr_tcl_assert_image(tcl, argc, argv, state);
    }
    if (argc > 1 && strcmp(argv[1], "pixel") == 0) {
        return _pntr_tcl_assert_pixel(tcl, argc, argv, state);
    }
    if (_pntr_tcl_args(tcl, argc, 1, 2, "assert expression ?message?, assert image file ?tolerance? ?diff?, or assert pixel x y color ?tolerance?") != TCL_OK) {
        return TCL_ERROR;
    }
    int truth = 0;
    if (TCL_EvalExpr(tcl, argv[1]) != TCL_OK || TCL_GetResultBoolean(tcl, &truth) != TCL_OK) {
        return TCL_ERROR;
    }
    if (!truth) {
        return (argc > 2) ? TCL_Error(tcl, "%s", argv[2]) : TCL_Error(tcl, "assertion failed: %s", argv[1]);
    }
    return TCL_SetResult(tcl, "");
}

// Scripts

/**
 * Sets the error to say which file and line it's on, unless it already does, from a `source`.
 *
 * @param fileName The file, or NULL for a script that isn't in a file.
 */
static void _pntr_tcl_locate(pntr_tcl* state, const char* fileName) {
    const char* error = TCL_GetResult(state->tcl);
    if (state->located != NULL && strcmp(error, state->located) == 0) {
        return;
    }
    size_t length = strlen(error);
    char* message = (char*)pntr_load_memory(length + 1);
    if (message == NULL) {
        return;
    }
    memcpy(message, error, length + 1);
    if (fileName != NULL) {
        TCL_SetResultf(state->tcl, "%s:%d: %s", fileName, TCL_GetErrorLine(state->tcl), message);
    }
    else {
        TCL_SetResultf(state->tcl, "line %d: %s", TCL_GetErrorLine(state->tcl), message);
    }
    pntr_unload_memory(message);

    pntr_unload_memory(state->located);
    length = strlen(TCL_GetResult(state->tcl));
    state->located = (char*)pntr_load_memory(length + 1);
    if (state->located != NULL) {
        memcpy(state->located, TCL_GetResult(state->tcl), length + 1);
    }
}

/**
 * Runs a script as if it were the file, with sources within it relative to it.
 */
static TCL_Result _pntr_tcl_run(pntr_tcl* state, const char* script, const char* fileName) {
    const char* previous = state->fileName;
    state->fileName = fileName;
    TCL_Result result = TCL_Eval(state->tcl, script);
    if (result == TCL_RETURN) {
        result = TCL_OK;
    }
    // An error without a line, like nesting too deeply, is located by the source it's from.
    if (result == TCL_ERROR && (TCL_GetErrorLine(state->tcl) > 0 || previous == NULL)) {
        _pntr_tcl_locate(state, fileName);
    }
    state->fileName = previous;
    return result;
}

/**
 * Runs a file, with sources within it relative to it.
 */
static TCL_Result _pntr_tcl_run_file(pntr_tcl* state, const char* fileName) {
    const char* text = pntr_load_file_text(fileName);
    if (text == NULL) {
        return TCL_Error(state->tcl, "couldn't read file \"%s\"", fileName);
    }
    TCL_Result result = _pntr_tcl_run(state, text, fileName);
    pntr_unload_file_text(text);
    return result;
}

static TCL_Result _pntr_tcl_source(TCL* tcl, int argc, const char* argv[], void* userdata) {
    pntr_tcl* state = (pntr_tcl*)userdata;
    if (_pntr_tcl_args(tcl, argc, 1, 1, "source fileName") != TCL_OK) {
        return TCL_ERROR;
    }
    char* path = _pntr_tcl_path(state, argv[1]);
    if (path == NULL) {
        return TCL_Error(tcl, "out of memory");
    }
    TCL_Result result = _pntr_tcl_run_file(state, path);
    pntr_unload_memory(path);
    return result;
}

PNTR_API pntr_tcl* pntr_load_tcl(pntr_image* image) {
    if (image == NULL) {
        return NULL;
    }
    pntr_tcl* state = (pntr_tcl*)pntr_load_memory(sizeof(pntr_tcl));
    if (state == NULL) {
        return NULL;
    }
    memset(state, 0, sizeof(pntr_tcl));
    state->image = image;
    state->tcl = TCL_Init();
    if (state->tcl == NULL) {
        pntr_unload_memory(state);
        return NULL;
    }
    TCL_SetUserData(state->tcl, state);
    TCL_SetOutput(state->tcl, _pntr_tcl_puts, state);

    static const struct {
        const char* name;
        TCL_CommandFunc func;
    } commands[] = {
        {"clear", _pntr_tcl_clear},
        {"pixel", _pntr_tcl_pixel},
        {"rect", _pntr_tcl_rect},
        {"fillrect", _pntr_tcl_fillrect},
        {"roundrect", _pntr_tcl_roundrect},
        {"fillroundrect", _pntr_tcl_fillroundrect},
        {"line", _pntr_tcl_line},
        {"polyline", _pntr_tcl_polyline},
        {"triangle", _pntr_tcl_triangle},
        {"filltriangle", _pntr_tcl_filltriangle},
        {"polygon", _pntr_tcl_polygon},
        {"fillpolygon", _pntr_tcl_fillpolygon},
        {"circle", _pntr_tcl_circle},
        {"fillcircle", _pntr_tcl_fillcircle},
        {"ellipse", _pntr_tcl_ellipse},
        {"fillellipse", _pntr_tcl_fillellipse},
        {"arc", _pntr_tcl_arc},
        {"gradient", _pntr_tcl_gradient},
        {"text", _pntr_tcl_text},
        {"textsize", _pntr_tcl_textsize},
        {"font", _pntr_tcl_font},
        {"image", _pntr_tcl_image},
        {"size", _pntr_tcl_size},
        {"flip", _pntr_tcl_flip},
        {"rotate", _pntr_tcl_rotate},
        {"scale", _pntr_tcl_scale},
        {"crop", _pntr_tcl_crop},
        {"screenshot", _pntr_tcl_screenshot},
        {"ascii", _pntr_tcl_ascii},
        {"assert", _pntr_tcl_assert},
        {"ignore", _pntr_tcl_ignore},
        {"source", _pntr_tcl_source},
    };
    for (size_t i = 0; i < sizeof(commands) / sizeof(commands[0]); i++) {
        if (TCL_CreateCommand(state->tcl, commands[i].name, commands[i].func, state, NULL) != TCL_OK) {
            pntr_unload_tcl(state);
            return NULL;
        }
    }
    return state;
}

PNTR_API void pntr_unload_tcl(pntr_tcl* tcl) {
    if (tcl == NULL) {
        return;
    }
    TCL_Quit(tcl->tcl);
    pntr_unload_font(tcl->defaultFont);
    pntr_unload_font(tcl->loadedFont);
    pntr_unload_memory(tcl->error);
    pntr_unload_memory(tcl->located);
    pntr_unload_memory(tcl);
}

/**
 * Keeps a copy of the result as the error, for pntr_tcl_error().
 */
static bool _pntr_tcl_finish(pntr_tcl* tcl, TCL_Result result) {
    pntr_unload_memory(tcl->error);
    size_t length = strlen(TCL_GetResult(tcl->tcl));
    tcl->error = (char*)pntr_load_memory(length + 1);
    if (tcl->error != NULL) {
        memcpy(tcl->error, TCL_GetResult(tcl->tcl), length + 1);
    }
    return result == TCL_OK;
}

PNTR_API bool pntr_tcl_eval(pntr_tcl* tcl, const char* script) {
    if (tcl == NULL || script == NULL) {
        return false;
    }
    TCL_Result result = TCL_Eval(tcl->tcl, script);
    if (result == TCL_ERROR) {
        // The line, when there's more than one.
        bool lines = false;
        for (const char* c = script; *c != '\0' && !lines; c++) {
            lines = *c == '\n';
        }
        if (lines) {
            _pntr_tcl_locate(tcl, NULL);
        }
    }
    return _pntr_tcl_finish(tcl, result);
}

PNTR_API bool pntr_tcl_eval_named(pntr_tcl* tcl, const char* script, const char* fileName) {
    if (fileName == NULL) {
        return pntr_tcl_eval(tcl, script);
    }
    if (tcl == NULL || script == NULL) {
        return false;
    }
    return _pntr_tcl_finish(tcl, _pntr_tcl_run(tcl, script, fileName));
}

PNTR_API bool pntr_tcl_eval_file(pntr_tcl* tcl, const char* fileName) {
    if (tcl == NULL || fileName == NULL) {
        return false;
    }
    return _pntr_tcl_finish(tcl, _pntr_tcl_run_file(tcl, fileName));
}

// Completeness, which follows Tcl's parsing rules without evaluating anything, from tclsh in MicroTCL.

static int _pntr_tcl_scan_script(const char** text, int nested);

static int _pntr_tcl_is_space(char c) {
    return c == ' ' || c == '\t' || c == '\r' || c == '\v' || c == '\f';
}

static int _pntr_tcl_is_word_end(char c, int nested) {
    return c == '\0' || _pntr_tcl_is_space(c) || c == '\n' || c == ';' || (nested && c == ']');
}

/**
 * Skips a word, returning 0 if the script ends before the word does.
 */
static int _pntr_tcl_scan_word(const char** text, int nested) {
    const char* p = *text;
    if (*p == '{') {
        int depth = 1;
        for (p++; depth > 0; p++) {
            if (*p == '\0') {
                return 0;
            }
            if (*p == '\\') {
                if (*++p == '\0') {
                    return 0;
                }
            }
            else if (*p == '{') {
                depth++;
            }
            else if (*p == '}') {
                depth--;
            }
        }
        *text = p;
        return 1;
    }

    int quoted = *p == '"';
    if (quoted) {
        p++;
    }
    for (;;) {
        if (quoted ? *p == '"' : _pntr_tcl_is_word_end(*p, nested)) {
            break;
        }
        if (*p == '\0') {
            return 0;
        }
        if (*p == '\\') {
            if (*++p == '\0') {
                return 0;
            }
            p++;
        }
        else if (*p == '[') {
            p++;
            if (!_pntr_tcl_scan_script(&p, 1)) {
                return 0;
            }
        }
        else {
            p++;
        }
    }
    *text = quoted ? p + 1 : p;
    return 1;
}

/**
 * Skips the commands of a script, or of a [command substitution] up to its ].
 */
static int _pntr_tcl_scan_script(const char** text, int nested) {
    const char* p = *text;
    for (;;) {
        while (_pntr_tcl_is_space(*p) || *p == '\n' || *p == ';') {
            p++;
        }
        if (*p == '\\') {
            if (p[1] == '\0') {
                return 0;
            }
            if (p[1] == '\n') {
                p += 2;
                continue;
            }
        }
        if (*p == '\0') {
            return !nested;
        }
        if (nested && *p == ']') {
            *text = p + 1;
            return 1;
        }
        if (*p == '#') {
            while (*p != '\0' && *p != '\n') {
                if (*p == '\\' && *++p == '\0') {
                    return 0;
                }
                p++;
            }
            continue;
        }
        for (;;) {
            while (_pntr_tcl_is_space(*p)) {
                p++;
            }
            if (*p == '\\' && p[1] == '\n') {
                p += 2;
                continue;
            }
            if (*p == '\\' && p[1] == '\0') {
                return 0;
            }
            if (*p == '\0' || *p == '\n' || *p == ';' || (nested && *p == ']')) {
                break;
            }
            if (!_pntr_tcl_scan_word(&p, nested)) {
                return 0;
            }
        }
    }
}


PNTR_API bool pntr_tcl_is_complete(const char* script) {
    return script != NULL && _pntr_tcl_scan_script(&script, 0) != 0;
}

PNTR_API const char* pntr_tcl_error(pntr_tcl* tcl) {
    if (tcl == NULL) {
        return "";
    }
    return (tcl->error != NULL) ? tcl->error : TCL_GetResult(tcl->tcl);
}

#ifdef __cplusplus
}
#endif

#endif  // PNTR_TCL_IMPLEMENTATION_ONCE
#endif  // PNTR_TCL_IMPLEMENTATION
