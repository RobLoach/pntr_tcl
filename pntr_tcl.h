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
 * | `roundrect x y width height radius color ?thickness?` | Draw a rounded rectangle outline, with one corner radius, or four like `{topLeft topRight bottomRight bottomLeft}`. |
 * | `fillroundrect x y width height radius color` | Draw a filled rounded rectangle, with one corner radius or four. |
 * | `line x1 y1 x2 y2 color ?thickness?` | Draw a line. |
 * | `polyline color ?thickness? x1 y1 x2 y2 ...` | Draw connected lines. |
 * | `curve x1 y1 cx1 cy1 cx2 cy2 x2 y2 color ?thickness?` | Draw a curve from x1 y1 to x2 y2, bending toward the two control points between them. |
 * | `triangle x1 y1 x2 y2 x3 y3 color ?thickness?` | Draw a triangle outline. |
 * | `filltriangle x1 y1 x2 y2 x3 y3 color` | Draw a filled triangle. |
 * | `polygon color ?thickness? x1 y1 x2 y2 x3 y3 ...` | Draw a polygon outline. |
 * | `fillpolygon color x1 y1 x2 y2 x3 y3 ...` | Draw a filled polygon. |
 * | `spline color ?thickness? x1 y1 x2 y2 ...` | Draw a smooth curve through points. Repeat the first point at the end to close it. |
 * | `fillspline color x1 y1 x2 y2 x3 y3 ...` | Draw a filled shape with a smooth outline through points. |
 * | `circle x y radius color ?thickness?` | Draw a circle outline. |
 * | `fillcircle x y radius color` | Draw a filled circle. |
 * | `ellipse x y radiusX radiusY color ?thickness?` | Draw an ellipse outline. |
 * | `fillellipse x y radiusX radiusY color` | Draw a filled ellipse. |
 * | `arc x y radius start end color ?thickness?` | Draw an arc, in degrees clockwise from the right. |
 * | `fillarc x y radius start end color` | Draw a filled pie slice, with the same angles as `arc`. |
 * | `gradient x y width height topLeft topRight bottomLeft bottomRight` | Draw a rectangle blending between its corner colors. |
 * | `text x y color text ?-align alignment?` | Draw text with pntr_tcl::font, or the default font. `-align` puts x at the `left`, `center` or `right` of each line. |
 * | `textsize text` | Get how big text is when drawn, as "width height". |
 * | `font file ?size?`, `font file characters`, `font file width height characters`, `font default` | Use a TTF font, a BMFont image with its characters, a TTY font image with its characters in a grid of the width and height, or the default font. |
 * | `image file x y ?options?` | Draw an image file. Options change it first, in order: `-rect x y width height` cuts out an area, `-flip direction` mirrors it like `flip`, `-scale factor` and `-rotate degrees` stretch and turn it like `scale` and `rotate`, and `-tint color` tints it, with the last one when there's more than one. `-smooth` blends the pixels when scaling and rotating. |
 * | `image load file ?options?` | Load an image file to draw more than once, and get a name for it, like `image1`. Takes the same options as `image`, applied once. |
 * | `image name x y ?options?` | Draw a loaded image. |
 * | `image size name` | Get a loaded image's size as "width height". |
 * | `image unload name` | Unload a loaded image, which otherwise happens with the interpreter. |
 * | `size ?width height ?color??` | Get the image's size as "width height", resizing the canvas first when given one, keeping the image at the top left. |
 * | `flip ?direction?` | Mirror the image, `horizontal` by default, `vertical` or `both`. |
 * | `rotate degrees ?smooth?` | Rotate the image clockwise, growing the canvas to fit it with blank corners, or swapping its width and height for a quarter turn. |
 * | `scale factor ?smooth?`, `scale width height ?smooth?` | Stretch the image by a factor, like `2` or `0.5`, or to a size. |
 * | `crop x y width height` | Cut the image down to an area within it. |
 * | `filter grayscale`, `filter invert`, `filter tint color`, `filter brightness amount`, `filter contrast amount`, `filter fade amount`, `filter replace color with` | Change the colors of the image, or the area that `clip` set. Amounts are from -1 to 1, where brightness brightens or darkens, contrast adds or takes away contrast, and fade makes it more or less transparent. |
 * | `clip ?x y width height?`, `clip none` | Keep drawing, and `filter`, inside an area of the image, or anywhere again, getting the area as "x y width height". `clear` and `flip` still change the whole image, and `crop` resets it. |
 * | `screenshot file ?scale?` | Save the image as a `.png`, `.jpg` or `.bmp`, optionally scaled up. |
 * | `ascii ?columns?` | Get the image as ASCII art. |
 * | `assert expression ?message?` | Fail unless the expression is true. |
 * | `assert image file ?tolerance? ?diff?` | Fail unless the image matches the file, optionally saving a diff. |
 * | `assert pixel x y color ?tolerance?` | Fail unless the pixel is the color. |
 * | `ignore x y width height`, `ignore none` | Have `assert image` ignore an area, like a clock, or stop ignoring them. |
 * | `source file` | Run another script, relative to the one running. |
 * | `puts ?-nonewline? ?channel? text` | Print text, through PNTR_TCL_PUTS, or PNTR_TCL_PUTS_ERROR for `stderr`. |
 *
 * Files that `image`, `font`, `screenshot` and `assert image` use are relative to the script running,
 * like with `source`, or to the current directory when no script file is running.
 *
 * Commands that take any number of points, like `polyline` and `spline`, also take them as lists, like
 * `spline red $points`.
 *
 * Keep a loaded image's name in a variable, like `set ship [image load ship.png]`, then draw it with
 * `image $ship 10 10`. Up to 256 can be loaded at once. A file that's named like a loaded image, or
 * `load`, `size` or `unload`, needs its directory, like `./load`.
 *
 * `rotate` and `scale` keep pixels sharp, for pixel art, unless they're `smooth`. The commands that change
 * the image's size, `size`, `rotate`, `scale` and `crop`, change it in place, so pntr_tcl::image stays the same pointer.
 *
 * Colors are names like `red`, in any case, or hex like `#ff0000`, `#ff000080`, `#f00` and
 * `#f008`. The names are pntr's: black, white, raywhite, gray, lightgray, darkgray, red, maroon, orange, yellow,
 * gold, green, lime, darkgreen, skyblue, blue, darkblue, purple, violet, darkpurple, pink,
 * magenta, beige, brown, darkbrown and blank. The tolerance is how far each color channel may be
 * from the expected one, from 0 to 255. The `assert image` diff shows differing pixels in
 * magenta, ignored ones in dark blue and matching ones dimmed; when the sizes differ, it covers
 * both images and pixels only one of them covers differ. With pntr_tcl::update set,
 * `assert image` saves the image to the file rather than comparing with it, which updates
 * reference images.
 *
 * Numbers are from -1000000 to 1000000, which is far beyond any image, while keeping drawing fast.
 * Thicknesses are from 1 to 64, ellipse radii and rounded corners are from 0 to 30000, and font
 * sizes are from 1 to 256.
 *
 * For a script that isn't in a file, pntr_tcl_eval() runs it, and pntr_tcl_eval_named() runs it
 * as if it were a file, so errors say where they are in it, and the files it uses are relative to it.
 *
 * A command that returns TCL_Stop() ends the script successfully, along with any script that sourced it.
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
 * - PNTR_TCL_MAX_IMAGES: The most images that `image load` can have loaded at once. Defaults to 256.
 * - PNTR_TCL_MAX_INT: The largest whole number that a command takes. Defaults to 1000000.
 * - PNTR_TCL_MAX_SIZE: The widest and tallest that `size`, `scale`, `rotate`, a scaled
 *   `screenshot`, and the `-scale` and `-rotate` options of `image` can make an image. Defaults to 16384.
 * - PNTR_TCL_MAX_THICKNESS: The thickest that lines can be. Defaults to 64.
 * - PNTR_TCL_MAX_ELLIPSE: The largest radius of an ellipse or a rounded corner. Defaults to 30000.
 * - PNTR_TCL_MAX_FONT_SIZE: The largest size of a TTF font. Defaults to 256.
 * - PNTR_TCL_PUTS(tcl, text, length): Where `puts` writes, given the pntr_tcl. Defaults to stdout,
 *   or nowhere with PNTR_NO_STDIO.
 * - PNTR_TCL_PUTS_ERROR(tcl, text, length): Where `puts stderr` writes, given the pntr_tcl.
 *   Defaults to stderr, or nowhere with PNTR_NO_STDIO.
 * - PNTR_TCL_GETS(tcl, buffer, size): Where pntr_tcl_eval_stdin() reads from, like fgets(). Defaults to
 *   stdin, or nowhere with PNTR_NO_STDIO.
 * - PNTR_TCL_REPLY(tcl, text, length): Where pntr_tcl_eval_stdin() writes its replies. Defaults to
 *   stdout, or nowhere with PNTR_NO_STDIO.
 * - PNTR_TCL_STRCMP(a, b), PNTR_TCL_STRNCMP(a, b, size): Compare strings. Default to strcmp() and
 *   strncmp(). Other string and memory functions are pntr's, like PNTR_MEMCPY and PNTR_STRSIZE.
 * - MicroTCL's switches, like MICROTCL_NO_FORMAT or MICROTCL_NO_MATH, leave out Tcl commands that
 *   aren't needed, for a smaller build.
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

#ifndef PNTR_TCL_MAX_SIZE
    /**
     * The widest and tallest that `size`, `scale`, `rotate`, a scaled `screenshot`, and the `-scale` and
     * `-rotate` options of `image` can make an image, which is checked before anything is allocated. 16384x16384 is
     * 1 GiB of pixels, the most that fits in pntr's limit of INT_MAX bytes as a power of two. Define it
     * smaller where memory is tight, like in the browser.
     */
    #define PNTR_TCL_MAX_SIZE 16384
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

#ifndef PNTR_TCL_MAX_IMAGES
    /**
     * The most images that `image load` can have loaded at once, so a script that loads them in a
     * loop fails rather than running out of memory.
     */
    #define PNTR_TCL_MAX_IMAGES 256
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
    void (*resized)(struct pntr_tcl* tcl); /**< Called after `size`, `scale`, `rotate` or `crop` resizes the image, for the application to keep up, or NULL. */
    const char* fileName; /**< The file being run, which the files it uses are relative to, or NULL. */
    pntr_font* defaultFont; /**< The default font, once loaded for the text command. */
    pntr_font* loadedFont; /**< The font loaded by the font command, which is unloaded with the interpreter. */
    pntr_rectangle ignored[PNTR_TCL_MAX_IGNORED]; /**< The areas that `assert image` ignores. */
    int ignoredCount; /**< How many areas `assert image` ignores. */
    char* error; /**< The last error, with where it is, from pntr_tcl_error(). */
    pntr_image* images[PNTR_TCL_MAX_IMAGES]; /**< The images loaded by `image load`, which are unloaded with the interpreter. */
    int imageIds[PNTR_TCL_MAX_IMAGES]; /**< The number in each loaded image's name, like 1 for `image1`. */
    int lastImageId; /**< The number of the last image loaded. They aren't used again, so an unloaded name never draws another image. */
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
 * @return True on success. On failure, pntr_tcl_error() says what failed, and where. A command that
 *         returns TCL_Stop() ends the script successfully.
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
 * @return True on success. On failure, pntr_tcl_error() says what failed, and where. A command that
 *         returns TCL_Stop() ends the script successfully.
 */
PNTR_API bool pntr_tcl_eval_named(pntr_tcl* tcl, const char* script, const char* fileName);

/**
 * Loads and evaluates a script file. Files that it uses, like with `source` or `image`, are relative to it.
 *
 * @param tcl The interpreter.
 * @param fileName The file to run.
 *
 * @return True on success. On failure, pntr_tcl_error() says what failed, and where. A command that
 *         returns TCL_Stop() ends the script successfully.
 */
PNTR_API bool pntr_tcl_eval_file(pntr_tcl* tcl, const char* fileName);

/**
 * Calls a command or procedure with its words already split, so they aren't parsed, like for a script's own
 * callbacks. Files that it uses are relative to the script running, or to the current directory when none is.
 *
 * @code
 * const char* argv[] = {"on_drop", fileName};
 * if (!pntr_tcl_call(tcl, 2, argv)) {
 *     printf("%s\n", pntr_tcl_error(tcl));
 * }
 * @endcode
 *
 * @param tcl The interpreter.
 * @param argc How many words there are, including the name.
 * @param argv The words, starting with the name.
 *
 * @return True on success, with its result in pntr_tcl_error(). On failure, pntr_tcl_error() says what failed,
 *         and where, when it's within a procedure. A command that returns TCL_Stop() ends it successfully.
 */
PNTR_API bool pntr_tcl_call(pntr_tcl* tcl, int argc, const char* argv[]);

/**
 * Evaluates commands from stdin until it ends, each once it's complete, so that another program can drive
 * the script. Each replies with one line on stdout: its result, which can be empty, or `error: stdin:3: ...`
 * without stopping. Backslashes, newlines and carriage returns in a reply are escaped, like `\n`.
 *
 * `puts` writes to stdout too, unless PNTR_TCL_PUTS or TCL_SetOutput() sends it elsewhere. Define
 * PNTR_TCL_GETS and PNTR_TCL_REPLY to read commands and write replies somewhere else.
 *
 * @param tcl The interpreter.
 *
 * @return True when every command succeeded. A command that returns TCL_Stop() ends it, without a reply or
 *         failing.
 */
PNTR_API bool pntr_tcl_eval_stdin(pntr_tcl* tcl);

/**
 * Sets the scripts' arguments, `$argv0`, `$argv` and `$argc`, like Tcl's tclsh.
 *
 * @param tcl The interpreter.
 * @param argv0 The name of the script, or of the program when there isn't one.
 * @param argc How many arguments there are, without argv0.
 * @param argv The arguments, which can be NULL when there are none.
 *
 * @return True on success, or false when out of memory.
 */
PNTR_API bool pntr_tcl_set_args(pntr_tcl* tcl, const char* argv0, int argc, const char* const* argv);

/**
 * Gets the path of a file that a command was given, relative to the script running, like the files that
 * `image` and `source` use, or to the current directory when no script file is running.
 *
 * @param tcl The interpreter.
 * @param fileName The file, as given to the command.
 *
 * @return The path, to unload with pntr_unload_memory(), or NULL when out of memory.
 */
PNTR_API char* pntr_tcl_path(pntr_tcl* tcl, const char* fileName);

/**
 * Whether a file name ends with an extension, ignoring ASCII case.
 *
 * @param fileName The file name.
 * @param extension The extension, with its dot, like ".png".
 *
 * @return True when it does.
 */
PNTR_API bool pntr_tcl_has_extension(const char* fileName, const char* extension);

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

#ifndef PNTR_TCL_STRCMP
    #include <string.h> // strcmp()
    /**
     * Compares two strings, like strcmp().
     */
    #define PNTR_TCL_STRCMP(a, b) strcmp((a), (b))
#endif

#ifndef PNTR_TCL_STRNCMP
    #include <string.h> // strncmp()
    /**
     * Compares the start of two strings, like strncmp().
     */
    #define PNTR_TCL_STRNCMP(a, b, size) strncmp((a), (b), (size))
#endif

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

#ifndef PNTR_TCL_PUTS_ERROR
    #ifdef PNTR_NO_STDIO
        #define PNTR_TCL_PUTS_ERROR(tcl, text, length) ((void)(tcl), (void)(text), (void)(length))
    #else
        #include <stdio.h> // fwrite()
        /**
         * Where `puts stderr` writes, given the pntr_tcl, the text and its length. Defaults to stderr.
         */
        #define PNTR_TCL_PUTS_ERROR(tcl, text, length) ((void)(tcl), fwrite((text), 1, (length), stderr))
    #endif
#endif

#ifndef PNTR_TCL_GETS
    #ifdef PNTR_NO_STDIO
        #define PNTR_TCL_GETS(tcl, buffer, size) ((void)(tcl), (void)(buffer), (void)(size), (char*)NULL)
    #else
        #include <stdio.h> // fgets()
        /**
         * Where pntr_tcl_eval_stdin() reads from, given the pntr_tcl, and a buffer and its size to fill
         * like fgets(), returning NULL when the input ends. Defaults to stdin.
         */
        #define PNTR_TCL_GETS(tcl, buffer, size) ((void)(tcl), fgets((buffer), (size), stdin))
    #endif
#endif

#ifndef PNTR_TCL_REPLY
    #ifdef PNTR_NO_STDIO
        #define PNTR_TCL_REPLY(tcl, text, length) ((void)(tcl), (void)(text), (void)(length))
    #else
        #include <stdio.h> // fwrite(), fflush()
        /**
         * Where pntr_tcl_eval_stdin() writes each reply, given the pntr_tcl, the line and its length.
         * Defaults to stdout, flushed so that the program reading it isn't left waiting.
         */
        #define PNTR_TCL_REPLY(tcl, text, length) ((void)(tcl), fwrite((text), 1, (length), stdout), fflush(stdout))
    #endif
#endif

/**
 * The most points a polygon can have, and one more than the most segments an arc is drawn with.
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
 * Writes the output of `puts stderr` through PNTR_TCL_PUTS_ERROR.
 */
static void _pntr_tcl_puts_error(TCL* tcl, const char* text, size_t length, void* userdata) {
    (void)tcl;
    PNTR_TCL_PUTS_ERROR((pntr_tcl*)userdata, text, length);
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
        size_t length = PNTR_STRSIZE(text + 1) - 1;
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
    if (TCL_CheckArgs(tcl, argc, 1, 1, "clear color") != TCL_OK || pntr_tcl_get_color(tcl, argv[1], &color) != TCL_OK) {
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
    if (TCL_CheckArgs(tcl, argc, 2, 3, "pixel x y ?color?") != TCL_OK || _pntr_tcl_ints(tcl, argv, 1, 2, v) != TCL_OK) {
        return TCL_ERROR;
    }

    // Without a color, get it, as hex with the alpha. Drawing outside of the image does nothing.
    if (argc == 3) {
        if (_pntr_tcl_inside(tcl, ((pntr_tcl*)userdata)->image, v[0], v[1]) != TCL_OK) {
            return TCL_ERROR;
        }
        color = pntr_image_get_color(((pntr_tcl*)userdata)->image, v[0], v[1]);
        return TCL_SetResultFormat(tcl, "#%02x%02x%02x%02x", color.rgba.r, color.rgba.g, color.rgba.b, color.rgba.a);
    }
    if (pntr_tcl_get_color(tcl, argv[3], &color) != TCL_OK) {
        return TCL_ERROR;
    }
    pntr_draw_point(((pntr_tcl*)userdata)->image, v[0], v[1], color);
    return TCL_OK;
}

/**
 * Checks that a line thickness is from 1 to PNTR_TCL_MAX_THICKNESS.
 */
static TCL_Result _pntr_tcl_check_thickness(TCL* tcl, int thickness) {
    if (thickness < 1 || thickness > PNTR_TCL_MAX_THICKNESS) {
        return TCL_Error(tcl, "thickness must be from 1 to %d", PNTR_TCL_MAX_THICKNESS);
    }
    return TCL_OK;
}

/**
 * Parses a line thickness, from 1 to PNTR_TCL_MAX_THICKNESS.
 */
static TCL_Result _pntr_tcl_thickness(TCL* tcl, const char* text, int* thickness) {
    if (pntr_tcl_get_int(tcl, text, thickness) != TCL_OK) {
        return TCL_ERROR;
    }
    return _pntr_tcl_check_thickness(tcl, *thickness);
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
    if (TCL_CheckArgs(tcl, argc, ints + 1, thick ? ints + 2 : ints + 1, usage) != TCL_OK || _pntr_tcl_ints(tcl, argv, 1, ints, v) != TCL_OK || pntr_tcl_get_color(tcl, argv[ints + 1], color) != TCL_OK) {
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

/**
 * Parses "name x y width height radius color ?thickness?", for roundrect and fillroundrect. The
 * radius is one for every corner, or a list of four, like CSS: {topLeft topRight bottomRight bottomLeft}.
 */
static TCL_Result _pntr_tcl_roundrect_args(TCL* tcl, int argc, const char* argv[], bool thick, const char* usage, int* v, int* radii, pntr_color* color, int* thickness) {
    *thickness = 1;
    if (TCL_CheckArgs(tcl, argc, 6, thick ? 7 : 6, usage) != TCL_OK || _pntr_tcl_ints(tcl, argv, 1, 4, v) != TCL_OK) {
        return TCL_ERROR;
    }
    int count = 0;
    char** items = TCL_SplitList(tcl, argv[5], &count);
    if (items == NULL) {
        return TCL_ERROR;
    }
    TCL_Result result = TCL_OK;
    if (count != 1 && count != 4) {
        result = TCL_Error(tcl, "radius must be one radius or four, like {topLeft topRight bottomRight bottomLeft}, but got \"%s\"", argv[5]);
    }
    for (int i = 0; i < 4 && result == TCL_OK; i++) {
        result = pntr_tcl_get_int(tcl, items[count == 4 ? i : 0], &radii[i]);
        if (result == TCL_OK) {
            result = _pntr_tcl_corner_radius(tcl, radii[i]);
        }
    }
    TCL_Free(items);
    if (result != TCL_OK || pntr_tcl_get_color(tcl, argv[6], color) != TCL_OK) {
        return TCL_ERROR;
    }
    if (argc > 7) {
        return _pntr_tcl_thickness(tcl, argv[7], thickness);
    }
    return TCL_OK;
}

static TCL_Result _pntr_tcl_roundrect(TCL* tcl, int argc, const char* argv[], void* userdata) {
    int v[4], radii[4], thickness;
    pntr_color color;
    if (_pntr_tcl_roundrect_args(tcl, argc, argv, true, "roundrect x y width height radius color ?thickness?", v, radii, &color, &thickness) != TCL_OK) {
        return TCL_ERROR;
    }

    // pntr's corners go top left, top right, bottom left, then bottom right.
    pntr_draw_rectangle_thick_rounded(((pntr_tcl*)userdata)->image, v[0], v[1], v[2], v[3], radii[0], radii[1], radii[3], radii[2], thickness, color);
    return TCL_OK;
}

static TCL_Result _pntr_tcl_fillroundrect(TCL* tcl, int argc, const char* argv[], void* userdata) {
    int v[4], radii[4], thickness;
    pntr_color color;
    if (_pntr_tcl_roundrect_args(tcl, argc, argv, false, "fillroundrect x y width height radius color", v, radii, &color, &thickness) != TCL_OK) {
        return TCL_ERROR;
    }
    pntr_image* image = ((pntr_tcl*)userdata)->image;
    if (radii[0] == radii[1] && radii[1] == radii[2] && radii[2] == radii[3]) {
        pntr_draw_rectangle_rounded_fill(image, v[0], v[1], v[2], v[3], radii[0], color);
        return TCL_OK;
    }

    // pntr_draw_rectangle_rounded_fill() takes one radius, so each quarter of the rectangle is
    // filled on its own, clipped to it, with its corner's radius. pntr keeps a corner within the
    // half of the rectangle it's in, so each corner is the same as roundrect's outline of it.
    pntr_rectangle clip = image->clip;
    int halfWidth = (v[2] + 1) / 2;
    int halfHeight = (v[3] + 1) / 2;
    int quarters[4][4] = {
        {v[0], v[1], halfWidth, halfHeight}, // Top left
        {v[0] + halfWidth, v[1], v[2] - halfWidth, halfHeight}, // Top right
        {v[0] + halfWidth, v[1] + halfHeight, v[2] - halfWidth, v[3] - halfHeight}, // Bottom right
        {v[0], v[1] + halfHeight, halfWidth, v[3] - halfHeight}, // Bottom left
    };
    for (int i = 0; i < 4; i++) {
        // The quarter's part of the clip. An empty one is skipped, as pntr ignores an empty clip.
        int left = PNTR_MAX(quarters[i][0], clip.x);
        int top = PNTR_MAX(quarters[i][1], clip.y);
        int right = PNTR_MIN(quarters[i][0] + quarters[i][2], clip.x + clip.width);
        int bottom = PNTR_MIN(quarters[i][1] + quarters[i][3], clip.y + clip.height);
        if (left < right && top < bottom) {
            pntr_image_set_clip(image, left, top, right - left, bottom - top);
            pntr_draw_rectangle_rounded_fill(image, v[0], v[1], v[2], v[3], radii[i], color);
        }
    }
    image->clip = clip;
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

static TCL_Result _pntr_tcl_curve(TCL* tcl, int argc, const char* argv[], void* userdata) {
    int v[8], thickness;
    pntr_color color;
    if (_pntr_tcl_shape(tcl, argc, argv, 8, true, "curve x1 y1 cx1 cy1 cx2 cy2 x2 y2 color ?thickness?", v, &color, &thickness) != TCL_OK) {
        return TCL_ERROR;
    }

    // A segment for about every 4 pixels along the control points, so it's smooth at any size.
    double length = 0.0;
    for (int i = 0; i < 6; i += 2) {
        double dx = (double)v[i + 2] - (double)v[i];
        double dy = (double)v[i + 3] - (double)v[i + 1];
        length += (dx < 0.0 ? -dx : dx) + (dy < 0.0 ? -dy : dy);
    }
    double segments = length / 4.0;
    int count = (int)PNTR_MIN(PNTR_MAX(segments, 1.0), (double)(PNTR_TCL_MAX_POINTS - 1));

    pntr_vector points[4];
    for (int i = 0; i < 4; i++) {
        points[i].x = v[i * 2];
        points[i].y = v[i * 2 + 1];
    }
    pntr_draw_line_curve_thick(((pntr_tcl*)userdata)->image, points[0], points[1], points[2], points[3], count, thickness, color);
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
 * The segments to draw between each two points of a spline: one for about every 4 pixels of the longest
 * gap, so it's smooth at any size, up to 8 * PNTR_TCL_MAX_POINTS in all.
 */
static int _pntr_tcl_spline_segments(const pntr_vector* points, int count) {
    double longest = 0.0;
    for (int i = 0; i < count; i++) {
        // From the last point back to the first too, as fillspline closes its outline.
        pntr_vector next = points[(i + 1) % count];
        double dx = (double)next.x - (double)points[i].x;
        double dy = (double)next.y - (double)points[i].y;
        double length = (dx < 0.0 ? -dx : dx) + (dy < 0.0 ? -dy : dy);
        longest = PNTR_MAX(length, longest);
    }
    int most = 8 * PNTR_TCL_MAX_POINTS / count;
    double segments = longest / 4.0;
    return (int)PNTR_MIN(PNTR_MAX(segments, 1.0), (double)most);
}

/**
 * Runs polyline, polygon, fillpolygon, spline and fillspline: a color, an optional thickness, then pairs of points.
 * Each argument after the color is a number or a list of them, and an odd one out is the thickness.
 */
static TCL_Result _pntr_tcl_points(TCL* tcl, int argc, const char* argv[], pntr_tcl* state, int minimum, bool thick, int kind, const char* usage) {
    pntr_color color;
    if (argc < 2 || pntr_tcl_get_color(tcl, argv[1], &color) != TCL_OK) {
        return (argc < 2) ? TCL_WrongArgs(tcl, usage) : TCL_ERROR;
    }

    // Every number, with room for the thickness.
    int values[PNTR_TCL_MAX_POINTS * 2 + 1];
    int total = 0;
    for (int i = 2; i < argc; i++) {
        int count = 0;
        char** items = TCL_SplitList(tcl, argv[i], &count);
        if (items == NULL) {
            return TCL_ERROR;
        }
        TCL_Result result = (count > PNTR_TCL_MAX_POINTS * 2 + 1 - total) ? TCL_WrongArgs(tcl, usage) : TCL_OK;
        for (int j = 0; j < count && result == TCL_OK; j++) {
            result = pntr_tcl_get_int(tcl, items[j], &values[total++]);
        }
        TCL_Free(items);
        if (result != TCL_OK) {
            return TCL_ERROR;
        }
    }

    int first = total % 2;
    int count = total / 2;
    if (count < minimum || (first == 1 && !thick)) {
        return TCL_WrongArgs(tcl, usage);
    }
    int thickness = (first == 1) ? values[0] : 1;
    if (_pntr_tcl_check_thickness(tcl, thickness) != TCL_OK) {
        return TCL_ERROR;
    }

    pntr_vector points[PNTR_TCL_MAX_POINTS];
    for (int i = 0; i < count; i++) {
        points[i].x = values[first + i * 2];
        points[i].y = values[first + i * 2 + 1];
    }
    if (kind == 0) {
        pntr_draw_polyline_thick(state->image, points, count, thickness, color);
    }
    else if (kind == 1) {
        pntr_draw_polygon_thick(state->image, points, count, thickness, color);
    }
    else if (kind == 2) {
        pntr_draw_polygon_fill(state->image, points, count, color);
    }
    else if (kind == 3) {
        pntr_draw_spline_thick(state->image, points, count, _pntr_tcl_spline_segments(points, count), thickness, color);
    }
    else {
        pntr_draw_spline_fill(state->image, points, count, _pntr_tcl_spline_segments(points, count), color);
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

static TCL_Result _pntr_tcl_spline(TCL* tcl, int argc, const char* argv[], void* userdata) {
    return _pntr_tcl_points(tcl, argc, argv, (pntr_tcl*)userdata, 2, true, 3, "spline color ?thickness? x1 y1 x2 y2 ...");
}

static TCL_Result _pntr_tcl_fillspline(TCL* tcl, int argc, const char* argv[], void* userdata) {
    return _pntr_tcl_points(tcl, argc, argv, (pntr_tcl*)userdata, 3, false, 4, "fillspline color x1 y1 x2 y2 x3 y3 ...");
}

/**
 * Parses "name x y radius start end color ?thickness?", for arc and fillarc. A sweep past a whole
 * turn is cut to one, since the rest would only draw over it again. The segments are about two
 * pixels of the arc apart, since pntr picks at most PNTR_MAX_ARC_SEGMENTS, which a big arc shows.
 */
static TCL_Result _pntr_tcl_arc_args(TCL* tcl, int argc, const char* argv[], bool thick, const char* usage, int* v, float* radius, float* start, float* end, int* segments, pntr_color* color, int* thickness) {
    *thickness = 1;
    if (TCL_CheckArgs(tcl, argc, 6, thick ? 7 : 6, usage) != TCL_OK || _pntr_tcl_ints(tcl, argv, 1, 2, v) != TCL_OK ||
        TCL_ParseFloat(tcl, argv[3], radius) != TCL_OK || TCL_ParseFloat(tcl, argv[4], start) != TCL_OK || TCL_ParseFloat(tcl, argv[5], end) != TCL_OK ||
        pntr_tcl_get_color(tcl, argv[6], color) != TCL_OK || (argc > 7 && _pntr_tcl_thickness(tcl, argv[7], thickness) != TCL_OK)) {
        return TCL_ERROR;
    }
    if (!(*radius >= 0.0f && *radius <= (float)PNTR_TCL_MAX_INT)) {
        return TCL_Error(tcl, "radius must be from 0 to %d", PNTR_TCL_MAX_INT);
    }

    // Larger angles would overflow pntr's conversion to radians.
    float limit = (float)PNTR_TCL_MAX_INT;
    if (*start < -limit || *start > limit || *end < -limit || *end > limit) {
        return TCL_Error(tcl, "angles must be from -%d to %d", PNTR_TCL_MAX_INT, PNTR_TCL_MAX_INT);
    }
    *end = (*end - *start > 360.0f) ? *start + 360.0f : (*start - *end > 360.0f) ? *start - 360.0f : *end;

    float sweep = (*end > *start) ? *end - *start : *start - *end;
    float halfLength = *radius * sweep * PNTR_DEG2RAD / 2.0f;
    *segments = (halfLength < (float)(PNTR_TCL_MAX_POINTS - 2)) ? (int)halfLength + 1 : PNTR_TCL_MAX_POINTS - 1;
    return TCL_OK;
}

static TCL_Result _pntr_tcl_arc(TCL* tcl, int argc, const char* argv[], void* userdata) {
    int v[2], segments, thickness;
    float radius, start, end;
    pntr_color color;
    if (_pntr_tcl_arc_args(tcl, argc, argv, true, "arc x y radius start end color ?thickness?", v, &radius, &start, &end, &segments, &color, &thickness) != TCL_OK) {
        return TCL_ERROR;
    }

    // pntr_draw_arc() only paints points along the arc, so even a thin one is drawn as lines.
    pntr_draw_arc_thick(((pntr_tcl*)userdata)->image, v[0], v[1], radius, start, end, segments, thickness, color);
    return TCL_OK;
}

static TCL_Result _pntr_tcl_fillarc(TCL* tcl, int argc, const char* argv[], void* userdata) {
    int v[2], segments, thickness;
    float radius, start, end;
    pntr_color color;
    if (_pntr_tcl_arc_args(tcl, argc, argv, false, "fillarc x y radius start end color", v, &radius, &start, &end, &segments, &color, &thickness) != TCL_OK) {
        return TCL_ERROR;
    }
    pntr_draw_arc_fill(((pntr_tcl*)userdata)->image, v[0], v[1], radius, start, end, segments, color);
    return TCL_OK;
}

static TCL_Result _pntr_tcl_gradient(TCL* tcl, int argc, const char* argv[], void* userdata) {
    int v[4];
    pntr_color corners[4];
    if (TCL_CheckArgs(tcl, argc, 8, 8, "gradient x y width height topLeft topRight bottomLeft bottomRight") != TCL_OK || _pntr_tcl_ints(tcl, argv, 1, 4, v) != TCL_OK) {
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
    if (argc != 5 && (argc != 7 || PNTR_TCL_STRCMP(argv[5], "-align") != 0)) {
        return TCL_WrongArgs(tcl, "text x y color text ?-align left|center|right?");
    }
    if (_pntr_tcl_ints(tcl, argv, 1, 2, v) != TCL_OK || pntr_tcl_get_color(tcl, argv[3], &color) != TCL_OK) {
        return TCL_ERROR;
    }
    const char* name = (argc == 7) ? argv[6] : "left";
    bool center = PNTR_TCL_STRCMP(name, "center") == 0;
    bool right = PNTR_TCL_STRCMP(name, "right") == 0;
    if (!center && !right && PNTR_TCL_STRCMP(name, "left") != 0) {
        return TCL_Error(tcl, "expected left, center or right but got \"%s\"", name);
    }
    pntr_font* font = _pntr_tcl_font_for_text(tcl, state);
    if (font == NULL) {
        return TCL_ERROR;
    }
    pntr_text_align align = center ? PNTR_TEXT_ALIGN_CENTER : right ? PNTR_TEXT_ALIGN_RIGHT : PNTR_TEXT_ALIGN_LEFT;
    pntr_draw_text_aligned(state->image, font, argv[4], v[0], v[1], align, color);
    return TCL_OK;
}

static TCL_Result _pntr_tcl_textsize(TCL* tcl, int argc, const char* argv[], void* userdata) {
    if (TCL_CheckArgs(tcl, argc, 1, 1, "textsize text") != TCL_OK) {
        return TCL_ERROR;
    }
    pntr_font* font = _pntr_tcl_font_for_text(tcl, (pntr_tcl*)userdata);
    if (font == NULL) {
        return TCL_ERROR;
    }
    pntr_vector size = pntr_measure_text_ex(font, argv[1], 0);
    return TCL_SetResultFormat(tcl, "%d %d", size.x, size.y);
}

PNTR_API char* pntr_tcl_path(pntr_tcl* tcl, const char* fileName) {
    if (tcl == NULL || fileName == NULL) {
        return NULL;
    }
    bool absolute = fileName[0] == '/' || fileName[0] == '\\' || (fileName[0] != '\0' && fileName[1] == ':');
    size_t directory = 0;
    if (tcl->fileName != NULL && !absolute) {
        for (size_t i = 0; tcl->fileName[i] != '\0'; i++) {
            if (tcl->fileName[i] == '/' || tcl->fileName[i] == '\\') {
                directory = i + 1;
            }
        }
    }
    size_t size = PNTR_STRSIZE(fileName);
    char* path = (char*)pntr_load_memory(directory + size);
    if (path != NULL) {
        if (directory > 0) {
            PNTR_MEMCPY(path, tcl->fileName, directory);
        }
        PNTR_MEMCPY(path + directory, fileName, size);
    }
    return path;
}

PNTR_API bool pntr_tcl_has_extension(const char* fileName, const char* extension) {
    if (fileName == NULL || extension == NULL) {
        return false;
    }
    size_t length = PNTR_STRSIZE(fileName);
    size_t extensionLength = PNTR_STRSIZE(extension);
    return length >= extensionLength && _pntr_tcl_equals_nocase(fileName + length - extensionLength, extension);
}

static TCL_Result _pntr_tcl_font(TCL* tcl, int argc, const char* argv[], void* userdata) {
    pntr_tcl* state = (pntr_tcl*)userdata;
    bool isDefault = argc > 1 && PNTR_TCL_STRCMP(argv[1], "default") == 0;
    bool ttf = argc > 1 && pntr_tcl_has_extension(argv[1], ".ttf");
    bool tty = argc == 5 && !ttf;
    if (isDefault ? argc != 2 : ttf ? argc > 3 : (argc != 3 && !tty)) {
        return TCL_WrongArgs(tcl, "font file ?size?, font file characters, font file width height characters, or font default");
    }

    pntr_font* font = NULL;
    if (!isDefault) {
        // The size of a TTF font, or the width and height of a TTY font's characters.
        int size[2] = {16, 16};
        if ((tty || (ttf && argc > 2)) && _pntr_tcl_ints(tcl, argv, 2, tty ? 2 : 1, size) != TCL_OK) {
            return TCL_ERROR;
        }
        if (ttf && (size[0] < 1 || size[0] > PNTR_TCL_MAX_FONT_SIZE)) {
            return TCL_Error(tcl, "font size must be from 1 to %d", PNTR_TCL_MAX_FONT_SIZE);
        }
        char* path = pntr_tcl_path(state, argv[1]);
        if (path == NULL) {
            return TCL_Error(tcl, "out of memory");
        }
        font = ttf ? pntr_load_font_ttf(path, size[0]) : tty ? pntr_load_font_tty(path, size[0], size[1], argv[4]) : pntr_load_font_bmf(path, argv[2]);
        if (font == NULL) {
            // Say when the image loaded, but doesn't have the characters, or that TTF fonts never load
            // without PNTR_ENABLE_TTF.
            const char* reason = (pntr_get_error_code() == PNTR_ERROR_INVALID_ARGS && !ttf) ? ", which doesn't fit the characters" : "";
#ifndef PNTR_ENABLE_TTF
            reason = ttf ? ", which needs PNTR_ENABLE_TTF" : reason;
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

/**
 * The smooth filter for resizing an image: averaging every pixel when scaling down, or blending neighbors when scaling up.
 */
static pntr_filter _pntr_tcl_smooth_filter(pntr_image* image, int width, int height) {
    return (width <= image->width && height <= image->height) ? PNTR_FILTER_BOX : PNTR_FILTER_BILINEAR;
}

/**
 * Parses which way to flip.
 */
static TCL_Result _pntr_tcl_direction(TCL* tcl, const char* text, bool* horizontal, bool* vertical) {
    bool both = PNTR_TCL_STRCMP(text, "both") == 0;
    *horizontal = both || PNTR_TCL_STRCMP(text, "horizontal") == 0;
    *vertical = both || PNTR_TCL_STRCMP(text, "vertical") == 0;
    return (*horizontal || *vertical) ? TCL_OK : TCL_Error(tcl, "expected horizontal, vertical or both but got \"%s\"", text);
}

/**
 * Fails unless the image can be the given size, up to PNTR_TCL_MAX_SIZE on each side.
 */
static TCL_Result _pntr_tcl_check_size(TCL* tcl, int width, int height) {
    if (width < 1 || height < 1 || width > PNTR_TCL_MAX_SIZE || height > PNTR_TCL_MAX_SIZE) {
        return TCL_Error(tcl, "the size must be from 1x1 to %dx%d, not %dx%d", PNTR_TCL_MAX_SIZE, PNTR_TCL_MAX_SIZE, width, height);
    }
    return TCL_OK;
}

/**
 * Fails when rotating the image would make it bigger than PNTR_TCL_MAX_SIZE, before pntr_image_rotate() allocates it,
 * which this works out the size like. Right angles only swap the width and height.
 */
static TCL_Result _pntr_tcl_check_rotation(TCL* tcl, const pntr_image* image, float degrees) {
    degrees = PNTR_FMODF(degrees, 360.0f);
    degrees += (degrees < 0.0f) ? 360.0f : 0.0f;
    if (PNTR_FMODF(degrees, 90.0f) == 0.0f) {
        return TCL_OK;
    }
    float cosine = PNTR_FABSF(PNTR_COSF(degrees * PNTR_DEG2RAD));
    float sine = PNTR_FABSF(PNTR_SINF(degrees * PNTR_DEG2RAD));
    float width = (float)image->width * cosine + (float)image->height * sine;
    float height = (float)image->width * sine + (float)image->height * cosine;
    return _pntr_tcl_check_size(tcl, (int)PNTR_CEILF(width), (int)PNTR_CEILF(height));
}

/**
 * Parses how far to rotate the image, in degrees, failing when it would be too big.
 */
static TCL_Result _pntr_tcl_degrees(TCL* tcl, const char* text, const pntr_image* image, float* degrees) {
    if (TCL_ParseFloat(tcl, text, degrees) != TCL_OK) {
        return TCL_ERROR;
    }
    if (!(*degrees >= -(float)PNTR_TCL_MAX_INT && *degrees <= (float)PNTR_TCL_MAX_INT)) {
        return TCL_Error(tcl, "degrees must be from -%d to %d", PNTR_TCL_MAX_INT, PNTR_TCL_MAX_INT);
    }
    return _pntr_tcl_check_rotation(tcl, image, *degrees);
}

/**
 * Parses a factor to scale the image by, giving its new width and height, rounded down like pntr_image_scale().
 */
static TCL_Result _pntr_tcl_scaled_size(TCL* tcl, const char* text, const pntr_image* image, int size[]) {
    float factor = 0.0f;
    if (TCL_ParseFloat(tcl, text, &factor) != TCL_OK) {
        return TCL_ERROR;
    }
    double width = (double)image->width * (double)factor;
    double height = (double)image->height * (double)factor;
    if (!(width >= 1.0 && height >= 1.0 && width < (double)PNTR_TCL_MAX_SIZE + 1.0 && height < (double)PNTR_TCL_MAX_SIZE + 1.0)) {
        return TCL_Error(tcl, "the scaled width and height must be from 1 to %d", PNTR_TCL_MAX_SIZE);
    }
    size[0] = (int)width;
    size[1] = (int)height;
    return TCL_OK;
}

/**
 * Parses an area, as x y width height, which must be within the image.
 */
static TCL_Result _pntr_tcl_area(TCL* tcl, const char* argv[], int first, const pntr_image* image, int v[]) {
    if (_pntr_tcl_ints(tcl, argv, first, 4, v) != TCL_OK) {
        return TCL_ERROR;
    }
    if (v[2] <= 0 || v[3] <= 0) {
        return TCL_Error(tcl, "width and height must be positive");
    }
    if (v[0] < 0 || v[1] < 0 || v[0] + v[2] > image->width || v[1] + v[3] > image->height) {
        return TCL_Error(tcl, "%d %d %d %d is outside of the %dx%d image", v[0], v[1], v[2], v[3], image->width, image->height);
    }
    return TCL_OK;
}

/**
 * Replaces an image with a transformed copy of it, unloading the original. Fails when there's no copy.
 */
static TCL_Result _pntr_tcl_transformed(TCL* tcl, pntr_image** image, pntr_image* transformed) {
    pntr_unload_image(*image);
    *image = transformed;
    return (transformed != NULL) ? TCL_OK : TCL_Error(tcl, "couldn't transform the image");
}

/**
 * Applies one of image's options to the image, consuming its arguments from argv[*i]. The image's pixels may be
 * shared with a loaded image, so they're replaced rather than changed.
 */
static TCL_Result _pntr_tcl_image_option(TCL* tcl, int argc, const char* argv[], int* i, pntr_image** image, pntr_color* tint, bool smooth) {
    const char* option = argv[*i];
    if (PNTR_TCL_STRCMP(option, "-rect") != 0 && PNTR_TCL_STRCMP(option, "-flip") != 0 && PNTR_TCL_STRCMP(option, "-scale") != 0 && PNTR_TCL_STRCMP(option, "-rotate") != 0 && PNTR_TCL_STRCMP(option, "-tint") != 0) {
        return TCL_Error(tcl, "unknown option \"%s\", use -rect, -flip, -scale, -rotate, -tint or -smooth", option);
    }
    int needed = (PNTR_TCL_STRCMP(option, "-rect") == 0) ? 4 : 1;
    if (*i + needed >= argc) {
        return TCL_Error(tcl, "%s needs %s", option, (needed == 4) ? "x y width height" : "a value");
    }
    const char** values = argv + *i + 1;
    *i += needed;

    if (PNTR_TCL_STRCMP(option, "-rect") == 0) {
        int v[4];
        return (_pntr_tcl_area(tcl, values, 0, *image, v) != TCL_OK) ? TCL_ERROR :
            _pntr_tcl_transformed(tcl, image, pntr_image_from_image(*image, v[0], v[1], v[2], v[3]));
    }
    if (PNTR_TCL_STRCMP(option, "-flip") == 0) {
        bool horizontal, vertical;
        if (_pntr_tcl_direction(tcl, values[0], &horizontal, &vertical) != TCL_OK || _pntr_tcl_transformed(tcl, image, pntr_image_copy(*image)) != TCL_OK) {
            return TCL_ERROR;
        }
        pntr_image_flip(*image, horizontal, vertical);
        return TCL_OK;
    }
    if (PNTR_TCL_STRCMP(option, "-scale") == 0) {
        int v[2];
        return (_pntr_tcl_scaled_size(tcl, values[0], *image, v) != TCL_OK) ? TCL_ERROR :
            _pntr_tcl_transformed(tcl, image, pntr_image_resize(*image, v[0], v[1], smooth ? _pntr_tcl_smooth_filter(*image, v[0], v[1]) : PNTR_FILTER_NEARESTNEIGHBOR));
    }
    if (PNTR_TCL_STRCMP(option, "-rotate") == 0) {
        float degrees;
        return (_pntr_tcl_degrees(tcl, values[0], *image, &degrees) != TCL_OK) ? TCL_ERROR :
            _pntr_tcl_transformed(tcl, image, pntr_image_rotate(*image, degrees, smooth ? PNTR_FILTER_BILINEAR : PNTR_FILTER_NEARESTNEIGHBOR));
    }
    return pntr_tcl_get_color(tcl, values[0], tint);
}

/**
 * Applies image's options, from argv[first], in the order they're given, like cutting out an area, then scaling it.
 * On failure, the image is unloaded.
 *
 * @param tint Set to the color to tint the image with.
 */
static TCL_Result _pntr_tcl_image_options(TCL* tcl, int argc, const char* argv[], int first, pntr_image** image, pntr_color* tint) {
    // -smooth applies to -scale and -rotate wherever it is.
    bool smooth = false;
    for (int i = first; i < argc; i++) {
        smooth = smooth || PNTR_TCL_STRCMP(argv[i], "-smooth") == 0;
    }

    *tint = PNTR_WHITE;
    for (int i = first; i < argc; i++) {
        if (PNTR_TCL_STRCMP(argv[i], "-smooth") != 0 && _pntr_tcl_image_option(tcl, argc, argv, &i, image, tint, smooth) != TCL_OK) {
            pntr_unload_image(*image);
            return TCL_ERROR;
        }
    }
    return TCL_OK;
}

/**
 * Loads an image file, relative to the script running, or fails and returns NULL.
 */
static pntr_image* _pntr_tcl_load_image(TCL* tcl, pntr_tcl* state, const char* fileName) {
    char* path = pntr_tcl_path(state, fileName);
    if (path == NULL) {
        TCL_Error(tcl, "out of memory");
        return NULL;
    }
    pntr_image* image = pntr_load_image(path);
    if (image == NULL) {
        TCL_Error(tcl, "couldn't load \"%s\"", path);
    }
    pntr_unload_memory(path);
    return image;
}

/**
 * Finds a loaded image by its name, like `image1`.
 *
 * @return Where it is in pntr_tcl::images, or -1 when there isn't one.
 */
static int _pntr_tcl_find_image(const pntr_tcl* state, const char* name) {
    if (PNTR_TCL_STRNCMP(name, "image", 5) != 0 || name[5] < '1' || name[5] > '9') {
        return -1;
    }
    int id = 0;
    for (const char* c = name + 5; *c != '\0'; c++) {
        // Stopping past the last one keeps the number from overflowing.
        if (*c < '0' || *c > '9' || id > state->lastImageId / 10) {
            return -1;
        }
        id = id * 10 + (*c - '0');
    }
    for (int i = 0; i < PNTR_TCL_MAX_IMAGES; i++) {
        if (state->images[i] != NULL && state->imageIds[i] == id) {
            return i;
        }
    }
    return -1;
}

static TCL_Result _pntr_tcl_image_load(TCL* tcl, int argc, const char* argv[], pntr_tcl* state) {
    if (argc < 3) {
        return TCL_WrongArgs(tcl, "image load file ?options?");
    }
    int slot = 0;
    while (slot < PNTR_TCL_MAX_IMAGES && state->images[slot] != NULL) {
        slot++;
    }
    if (slot == PNTR_TCL_MAX_IMAGES) {
        return TCL_Error(tcl, "can only load %d images, use image unload", PNTR_TCL_MAX_IMAGES);
    }

    pntr_color tint;
    pntr_image* image = _pntr_tcl_load_image(tcl, state, argv[2]);
    if (image == NULL || _pntr_tcl_image_options(tcl, argc, argv, 3, &image, &tint) != TCL_OK) {
        return TCL_ERROR;
    }
    pntr_image_color_tint(image, tint);
    state->images[slot] = image;
    state->imageIds[slot] = ++state->lastImageId;
    return TCL_SetResultFormat(tcl, "image%d", state->lastImageId);
}

static TCL_Result _pntr_tcl_image_size(TCL* tcl, int argc, const char* argv[], pntr_tcl* state) {
    if (argc != 3) {
        return TCL_WrongArgs(tcl, "image size name");
    }
    int slot = _pntr_tcl_find_image(state, argv[2]);
    if (slot < 0) {
        return TCL_Error(tcl, "no loaded image \"%s\"", argv[2]);
    }
    return TCL_SetResultFormat(tcl, "%d %d", state->images[slot]->width, state->images[slot]->height);
}

static TCL_Result _pntr_tcl_image_unload(TCL* tcl, int argc, const char* argv[], pntr_tcl* state) {
    if (argc != 3) {
        return TCL_WrongArgs(tcl, "image unload name");
    }
    int slot = _pntr_tcl_find_image(state, argv[2]);
    if (slot < 0) {
        return TCL_Error(tcl, "no loaded image \"%s\"", argv[2]);
    }
    pntr_unload_image(state->images[slot]);
    state->images[slot] = NULL;
    return TCL_OK;
}

static TCL_Result _pntr_tcl_image(TCL* tcl, int argc, const char* argv[], void* userdata) {
    pntr_tcl* state = (pntr_tcl*)userdata;
    if (argc > 1 && PNTR_TCL_STRCMP(argv[1], "load") == 0) {
        return _pntr_tcl_image_load(tcl, argc, argv, state);
    }
    if (argc > 1 && PNTR_TCL_STRCMP(argv[1], "size") == 0) {
        return _pntr_tcl_image_size(tcl, argc, argv, state);
    }
    if (argc > 1 && PNTR_TCL_STRCMP(argv[1], "unload") == 0) {
        return _pntr_tcl_image_unload(tcl, argc, argv, state);
    }

    int v[2];
    if (TCL_CheckArgs(tcl, argc, 3, -1, "image file x y ?options?, image name x y ?options?, image load file ?options?, image size name, or image unload name") != TCL_OK || _pntr_tcl_ints(tcl, argv, 2, 2, v) != TCL_OK) {
        return TCL_ERROR;
    }

    // A loaded image's pixels are shared rather than copied, as the options replace them.
    int slot = _pntr_tcl_find_image(state, argv[1]);
    pntr_image* loaded = (slot >= 0) ? state->images[slot] : NULL;
    pntr_image* image = (loaded != NULL) ? pntr_image_subimage(loaded, 0, 0, loaded->width, loaded->height) : _pntr_tcl_load_image(tcl, state, argv[1]);
    if (image == NULL) {
        return (loaded != NULL) ? TCL_Error(tcl, "out of memory") : TCL_ERROR;
    }
    pntr_color tint;
    if (_pntr_tcl_image_options(tcl, argc, argv, 4, &image, &tint) != TCL_OK) {
        return TCL_ERROR;
    }
    pntr_draw_image_tint(state->image, image, v[0], v[1], tint);
    pntr_unload_image(image);
    return TCL_OK;
}

// Image

/**
 * Tells the application that a command resized the image.
 */
static void _pntr_tcl_resized(pntr_tcl* state) {
    if (state->resized != NULL) {
        state->resized(state);
    }
}

static TCL_Result _pntr_tcl_size(TCL* tcl, int argc, const char* argv[], void* userdata) {
    pntr_tcl* state = (pntr_tcl*)userdata;
    if (argc == 1) {
        return TCL_SetResultFormat(tcl, "%d %d", state->image->width, state->image->height);
    }
    int v[2];
    pntr_color fill = PNTR_BLANK;
    if (TCL_CheckArgs(tcl, argc, 2, 3, "size ?width height ?color??") != TCL_OK || _pntr_tcl_ints(tcl, argv, 1, 2, v) != TCL_OK ||
        (argc > 3 && pntr_tcl_get_color(tcl, argv[3], &fill) != TCL_OK)) {
        return TCL_ERROR;
    }
    if (v[0] <= 0 || v[1] <= 0) {
        return TCL_Error(tcl, "width and height must be positive");
    }
    if (_pntr_tcl_check_size(tcl, v[0], v[1]) != TCL_OK) {
        return TCL_ERROR;
    }

    // The canvas is resized in place, so the image stays the same pointer.
    if (!pntr_image_resize_canvas(state->image, v[0], v[1], 0, 0, fill)) {
        return TCL_Error(tcl, "couldn't resize to %dx%d", v[0], v[1]);
    }
    _pntr_tcl_resized(state);
    return TCL_SetResultFormat(tcl, "%d %d", state->image->width, state->image->height);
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
        PNTR_MEMCPY(&PNTR_PIXEL(state->image, 0, y), &PNTR_PIXEL(transformed, 0, y), (size_t)transformed->width * sizeof(pntr_color));
    }
    pntr_unload_image(transformed);
    _pntr_tcl_resized(state);
    return TCL_OK;
}

/**
 * Parses the optional filter of `rotate` and `scale`: nearest neighbor, which keeps pixel art crisp, unless it's smooth.
 */
static TCL_Result _pntr_tcl_filter(TCL* tcl, const char* text, pntr_filter* filter) {
    if (PNTR_TCL_STRCMP(text, "smooth") != 0) {
        return TCL_Error(tcl, "expected smooth but got \"%s\"", text);
    }
    *filter = PNTR_FILTER_BILINEAR;
    return TCL_OK;
}

static TCL_Result _pntr_tcl_flip(TCL* tcl, int argc, const char* argv[], void* userdata) {
    if (TCL_CheckArgs(tcl, argc, 0, 1, "flip ?horizontal|vertical|both?") != TCL_OK) {
        return TCL_ERROR;
    }
    const char* direction = (argc > 1) ? argv[1] : "horizontal";
    bool horizontal, vertical;
    if (_pntr_tcl_direction(tcl, direction, &horizontal, &vertical) != TCL_OK) {
        return TCL_ERROR;
    }
    pntr_image_flip(((pntr_tcl*)userdata)->image, horizontal, vertical);
    return TCL_OK;
}

static TCL_Result _pntr_tcl_rotate(TCL* tcl, int argc, const char* argv[], void* userdata) {
    pntr_tcl* state = (pntr_tcl*)userdata;
    float degrees = 0.0f;
    pntr_filter filter = PNTR_FILTER_NEARESTNEIGHBOR;
    if (TCL_CheckArgs(tcl, argc, 1, 2, "rotate degrees ?smooth?") != TCL_OK || _pntr_tcl_degrees(tcl, argv[1], state->image, &degrees) != TCL_OK ||
        (argc > 2 && _pntr_tcl_filter(tcl, argv[2], &filter) != TCL_OK)) {
        return TCL_ERROR;
    }
    // Clockwise, like `arc`.
    return _pntr_tcl_adopt(tcl, state, pntr_image_rotate(state->image, degrees, filter));
}

static TCL_Result _pntr_tcl_scale(TCL* tcl, int argc, const char* argv[], void* userdata) {
    pntr_tcl* state = (pntr_tcl*)userdata;
    bool smooth = argc > 2 && PNTR_TCL_STRCMP(argv[argc - 1], "smooth") == 0;
    if (smooth) {
        argc--;
    }
    if (TCL_CheckArgs(tcl, argc, 1, 2, "scale factor ?smooth?, or scale width height ?smooth?") != TCL_OK) {
        return TCL_ERROR;
    }

    // A factor scales both sides.
    int v[2];
    if ((argc == 2 ? _pntr_tcl_scaled_size(tcl, argv[1], state->image, v) : _pntr_tcl_ints(tcl, argv, 1, 2, v)) != TCL_OK) {
        return TCL_ERROR;
    }
    if (v[0] <= 0 || v[1] <= 0) {
        return TCL_Error(tcl, "width and height must be positive");
    }
    if (_pntr_tcl_check_size(tcl, v[0], v[1]) != TCL_OK) {
        return TCL_ERROR;
    }
    pntr_filter filter = smooth ? _pntr_tcl_smooth_filter(state->image, v[0], v[1]) : PNTR_FILTER_NEARESTNEIGHBOR;
    return _pntr_tcl_adopt(tcl, state, pntr_image_resize(state->image, v[0], v[1], filter));
}

static TCL_Result _pntr_tcl_crop(TCL* tcl, int argc, const char* argv[], void* userdata) {
    pntr_tcl* state = (pntr_tcl*)userdata;
    int v[4];
    if (TCL_CheckArgs(tcl, argc, 4, 4, "crop x y width height") != TCL_OK || _pntr_tcl_area(tcl, argv, 1, state->image, v) != TCL_OK) {
        return TCL_ERROR;
    }

    // Cropped in place, so the image stays the same pointer.
    if (!pntr_image_crop(state->image, v[0], v[1], v[2], v[3])) {
        return TCL_Error(tcl, "couldn't crop to %dx%d", v[2], v[3]);
    }
    _pntr_tcl_resized(state);
    return TCL_OK;
}

static TCL_Result _pntr_tcl_filter_command(TCL* tcl, int argc, const char* argv[], void* userdata) {
    pntr_image* image = ((pntr_tcl*)userdata)->image;
    static const char* usage = "filter grayscale|invert, filter tint color, filter brightness|contrast|fade amount, or filter replace color with";
    if (TCL_CheckArgs(tcl, argc, 1, 3, usage) != TCL_OK) {
        return TCL_ERROR;
    }
    const char* name = argv[1];
    if (PNTR_TCL_STRCMP(name, "grayscale") == 0 || PNTR_TCL_STRCMP(name, "invert") == 0) {
        if (argc != 2) {
            return TCL_WrongArgs(tcl, usage);
        }
        if (name[0] == 'g') {
            pntr_image_color_grayscale(image);
        }
        else {
            pntr_image_color_invert(image);
        }
        return TCL_OK;
    }

    // tint and replace take colors.
    pntr_color colors[2];
    if (PNTR_TCL_STRCMP(name, "tint") == 0 || PNTR_TCL_STRCMP(name, "replace") == 0) {
        int count = (name[0] == 't') ? 1 : 2;
        if (argc != 2 + count) {
            return TCL_WrongArgs(tcl, usage);
        }
        for (int i = 0; i < count; i++) {
            if (pntr_tcl_get_color(tcl, argv[2 + i], &colors[i]) != TCL_OK) {
                return TCL_ERROR;
            }
        }
        if (count == 1) {
            pntr_image_color_tint(image, colors[0]);
        }
        else {
            pntr_image_color_replace(image, colors[0], colors[1]);
        }
        return TCL_OK;
    }

    // The others take an amount, from -1 to 1.
    bool brightness = PNTR_TCL_STRCMP(name, "brightness") == 0;
    bool contrast = PNTR_TCL_STRCMP(name, "contrast") == 0;
    if (!brightness && !contrast && PNTR_TCL_STRCMP(name, "fade") != 0) {
        return TCL_Error(tcl, "unknown filter \"%s\", use grayscale, invert, tint, brightness, contrast, fade or replace", name);
    }
    float amount = 0.0f;
    if (argc != 3) {
        return TCL_WrongArgs(tcl, usage);
    }
    if (TCL_ParseFloat(tcl, argv[2], &amount) != TCL_OK) {
        return TCL_ERROR;
    }
    if (!(amount >= -1.0f && amount <= 1.0f)) {
        return TCL_Error(tcl, "amount must be from -1 to 1");
    }
    if (brightness) {
        pntr_image_color_brightness(image, amount);
    }
    else if (contrast) {
        pntr_image_color_contrast(image, amount);
    }
    else {
        pntr_image_color_fade(image, amount);
    }
    return TCL_OK;
}

/**
 * Refuses to save an image with an extension like .gif, which pntr would save a PNG in. Without an
 * extension, it's a PNG.
 */
static TCL_Result _pntr_tcl_check_image_type(TCL* tcl, const char* fileName) {
    if (pntr_get_file_image_type(fileName) != PNTR_IMAGE_TYPE_UNKNOWN) {
        return TCL_OK;
    }
    bool extension = false;
    for (const char* c = fileName; *c != '\0'; c++) {
        // A dot in a directory's name isn't an extension.
        extension = *c == '.' || (extension && *c != '/' && *c != '\\');
    }
    return !extension ? TCL_OK : TCL_Error(tcl, "can't save \"%s\", use .png, .jpg or .bmp", fileName);
}

static TCL_Result _pntr_tcl_clip(TCL* tcl, int argc, const char* argv[], void* userdata) {
    pntr_image* image = ((pntr_tcl*)userdata)->image;
    if (argc == 2 && PNTR_TCL_STRCMP(argv[1], "none") == 0) {
        pntr_image_reset_clip(image);
    }
    else if (argc != 1) {
        int v[4];
        if (TCL_CheckArgs(tcl, argc, 4, 4, "clip ?x y width height?, or clip none") != TCL_OK || _pntr_tcl_ints(tcl, argv, 1, 4, v) != TCL_OK) {
            return TCL_ERROR;
        }
        if (v[2] <= 0 || v[3] <= 0) {
            return TCL_Error(tcl, "width and height must be positive");
        }
        // pntr would keep the clip from before, which would draw outside of this one.
        if (v[0] >= image->width || v[1] >= image->height || v[0] + v[2] <= 0 || v[1] + v[3] <= 0) {
            return TCL_Error(tcl, "%d %d %d %d is outside of the %dx%d image", v[0], v[1], v[2], v[3], image->width, image->height);
        }
        // Cut down to the part that's within the image.
        pntr_image_set_clip(image, v[0], v[1], v[2], v[3]);
    }
    pntr_rectangle clip = pntr_image_get_clip(image);
    return TCL_SetResultFormat(tcl, "%d %d %d %d", clip.x, clip.y, clip.width, clip.height);
}

static TCL_Result _pntr_tcl_screenshot(TCL* tcl, int argc, const char* argv[], void* userdata) {
    pntr_tcl* state = (pntr_tcl*)userdata;
    int scale = 1;
    if (TCL_CheckArgs(tcl, argc, 1, 2, "screenshot file ?scale?") != TCL_OK || (argc > 2 && pntr_tcl_get_int(tcl, argv[2], &scale) != TCL_OK) ||
        _pntr_tcl_check_image_type(tcl, argv[1]) != TCL_OK) {
        return TCL_ERROR;
    }
    if (scale <= 0) {
        return TCL_Error(tcl, "scale must be positive");
    }
    pntr_image* image = state->image;
    if (scale > 1) {
        // Checked by dividing, as the scaled size could be too big for an int.
        if (scale > PNTR_TCL_MAX_SIZE / image->width || scale > PNTR_TCL_MAX_SIZE / image->height) {
            return TCL_Error(tcl, "the scaled width and height must be from 1 to %d", PNTR_TCL_MAX_SIZE);
        }
        image = pntr_image_scale(state->image, (float)scale, (float)scale, PNTR_FILTER_NEARESTNEIGHBOR);
        if (image == NULL) {
            return TCL_Error(tcl, "couldn't scale the image");
        }
    }
    char* path = pntr_tcl_path(state, argv[1]);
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
    if (TCL_CheckArgs(tcl, argc, 0, 1, "ascii ?columns?") != TCL_OK || (argc > 1 && pntr_tcl_get_int(tcl, argv[1], &columns) != TCL_OK)) {
        return TCL_ERROR;
    }
    if (columns <= 0 || columns > 1000) {
        return TCL_Error(tcl, "columns must be from 1 to 1000");
    }

    // Characters are about twice as tall as they are wide.
    int rows = columns * state->image->height / state->image->width / 2;
    rows = PNTR_MAX(rows, 1);
    pntr_image* scaled = pntr_image_resize(state->image, columns, rows, _pntr_tcl_smooth_filter(state->image, columns, rows));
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
    if (argc == 2 && PNTR_TCL_STRCMP(argv[1], "none") == 0) {
        state->ignoredCount = 0;
        return TCL_OK;
    }
    int v[4];
    if (TCL_CheckArgs(tcl, argc, 4, 4, "ignore x y width height, or ignore none") != TCL_OK || _pntr_tcl_ints(tcl, argv, 1, 4, v) != TCL_OK) {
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

    // The diff covers both images, and pixels only one of them covers differ.
    int width = PNTR_MAX(expected->width, state->image->width);
    int height = PNTR_MAX(expected->height, state->image->height);
    pntr_image* diff = (diffFileName != NULL) ? pntr_gen_image_color(width, height, PNTR_BLACK) : NULL;
    bool sizeDiffers = expected->width != state->image->width || expected->height != state->image->height;
    if (sizeDiffers) {
        TCL_Error(tcl, "\"%s\" is %dx%d, not %dx%d", fileName, expected->width, expected->height, state->image->width, state->image->height);
        if (diff == NULL) {
            // Without a diff, there's no need to compare the pixels.
            pntr_unload_image(expected);
            return TCL_ERROR;
        }
    }
    int different = 0;
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            bool overlaps = x < expected->width && y < expected->height && x < state->image->width && y < state->image->height;
            pntr_color actual = overlaps ? pntr_image_get_color(state->image, x, y) : PNTR_BLANK;
            if (_pntr_tcl_is_ignored(state, x, y)) {
                if (diff != NULL) {
                    pntr_draw_point(diff, x, y, pntr_new_color(0, 0, 96, 255));
                }
            }
            else if (!overlaps || !_pntr_tcl_colors_match(actual, pntr_image_get_color(expected, x, y), tolerance)) {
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
    if (diff != NULL) {
        if (different > 0 || sizeDiffers) {
            pntr_save_image(diff, diffFileName);
        }
        pntr_unload_image(diff);
    }
    pntr_unload_image(expected);
    if (sizeDiffers) {
        return TCL_ERROR;
    }
    return (different > 0) ? TCL_Error(tcl, "%d pixels differ from \"%s\"", different, fileName) : TCL_OK;
}

/**
 * assert image file ?tolerance? ?diff?
 */
static TCL_Result _pntr_tcl_assert_image(TCL* tcl, int argc, const char* argv[], pntr_tcl* state) {
    int tolerance = 0;
    if (TCL_CheckArgs(tcl, argc, 2, 4, "assert image file ?tolerance? ?diff?") != TCL_OK || (argc > 3 && _pntr_tcl_tolerance(tcl, argv[3], &tolerance) != TCL_OK) ||
        (state->update && _pntr_tcl_check_image_type(tcl, argv[2]) != TCL_OK) || (argc > 4 && _pntr_tcl_check_image_type(tcl, argv[4]) != TCL_OK)) {
        return TCL_ERROR;
    }
    char* fileName = pntr_tcl_path(state, argv[2]);
    char* diffFileName = (argc > 4) ? pntr_tcl_path(state, argv[4]) : NULL;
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
    if (TCL_CheckArgs(tcl, argc, 4, 5, "assert pixel x y color ?tolerance?") != TCL_OK || _pntr_tcl_ints(tcl, argv, 2, 2, v) != TCL_OK ||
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
    if (argc > 1 && PNTR_TCL_STRCMP(argv[1], "image") == 0) {
        return _pntr_tcl_assert_image(tcl, argc, argv, state);
    }
    if (argc > 1 && PNTR_TCL_STRCMP(argv[1], "pixel") == 0) {
        return _pntr_tcl_assert_pixel(tcl, argc, argv, state);
    }
    if (TCL_CheckArgs(tcl, argc, 1, 2, "assert expression ?message?, assert image file ?tolerance? ?diff?, or assert pixel x y color ?tolerance?") != TCL_OK) {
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
 * Runs a script as if it were the file, with sources within it relative to it.
 */
static TCL_Result _pntr_tcl_run(pntr_tcl* state, const char* script, const char* fileName) {
    const char* previous = state->fileName;
    state->fileName = fileName;
    TCL_Result result = TCL_EvalNamed(state->tcl, script, fileName);
    if (result == TCL_RETURN) {
        result = TCL_OK;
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
    if (TCL_CheckArgs(tcl, argc, 1, 1, "source fileName") != TCL_OK) {
        return TCL_ERROR;
    }
    char* path = pntr_tcl_path(state, argv[1]);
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
    PNTR_MEMSET(state, 0, sizeof(pntr_tcl));
    state->image = image;
    state->tcl = TCL_Init();
    if (state->tcl == NULL) {
        pntr_unload_memory(state);
        return NULL;
    }
    TCL_SetUserData(state->tcl, state);
    TCL_SetOutput(state->tcl, _pntr_tcl_puts, state);
    TCL_SetErrorOutput(state->tcl, _pntr_tcl_puts_error, state);

    // Not static, as each command is given this pntr_tcl.
    const TCL_CommandDef commands[] = {
        {"clear", _pntr_tcl_clear, state},
        {"pixel", _pntr_tcl_pixel, state},
        {"rect", _pntr_tcl_rect, state},
        {"fillrect", _pntr_tcl_fillrect, state},
        {"roundrect", _pntr_tcl_roundrect, state},
        {"fillroundrect", _pntr_tcl_fillroundrect, state},
        {"line", _pntr_tcl_line, state},
        {"curve", _pntr_tcl_curve, state},
        {"polyline", _pntr_tcl_polyline, state},
        {"triangle", _pntr_tcl_triangle, state},
        {"filltriangle", _pntr_tcl_filltriangle, state},
        {"polygon", _pntr_tcl_polygon, state},
        {"fillpolygon", _pntr_tcl_fillpolygon, state},
        {"spline", _pntr_tcl_spline, state},
        {"fillspline", _pntr_tcl_fillspline, state},
        {"circle", _pntr_tcl_circle, state},
        {"fillcircle", _pntr_tcl_fillcircle, state},
        {"ellipse", _pntr_tcl_ellipse, state},
        {"fillellipse", _pntr_tcl_fillellipse, state},
        {"arc", _pntr_tcl_arc, state},
        {"fillarc", _pntr_tcl_fillarc, state},
        {"gradient", _pntr_tcl_gradient, state},
        {"text", _pntr_tcl_text, state},
        {"textsize", _pntr_tcl_textsize, state},
        {"font", _pntr_tcl_font, state},
        {"image", _pntr_tcl_image, state},
        {"size", _pntr_tcl_size, state},
        {"flip", _pntr_tcl_flip, state},
        {"rotate", _pntr_tcl_rotate, state},
        {"scale", _pntr_tcl_scale, state},
        {"crop", _pntr_tcl_crop, state},
        {"filter", _pntr_tcl_filter_command, state},
        {"clip", _pntr_tcl_clip, state},
        {"screenshot", _pntr_tcl_screenshot, state},
        {"ascii", _pntr_tcl_ascii, state},
        {"assert", _pntr_tcl_assert, state},
        {"ignore", _pntr_tcl_ignore, state},
        {"source", _pntr_tcl_source, state},
    };
    if (TCL_CreateCommands(state->tcl, commands, (int)(sizeof(commands) / sizeof(commands[0]))) != TCL_OK) {
        pntr_unload_tcl(state);
        return NULL;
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
    for (int i = 0; i < PNTR_TCL_MAX_IMAGES; i++) {
        pntr_unload_image(tcl->images[i]);
    }
    pntr_unload_memory(tcl->error);
    pntr_unload_memory(tcl);
}

/**
 * Keeps a copy of the result as the error, for pntr_tcl_error(). An error says where it is, like
 * "face.tcl:3: ...", by the file it's in, even when that's a file that `source` ran, or by its line
 * when it's in a script of more than one line that isn't a file.
 */
static bool _pntr_tcl_finish(pntr_tcl* tcl, TCL_Result result, bool lines) {
    int line = TCL_GetErrorLine(tcl->tcl);
    const char* fileName = TCL_GetErrorName(tcl->tcl);
    if (result == TCL_ERROR && line > 0 && fileName[0] != '\0') {
        TCL_SetResultFormat(tcl->tcl, "%s:%d: %s", fileName, line, TCL_GetResult(tcl->tcl));
    }
    else if (result == TCL_ERROR && line > 0 && lines) {
        TCL_SetResultFormat(tcl->tcl, "line %d: %s", line, TCL_GetResult(tcl->tcl));
    }
    // A command that returns TCL_Stop() ends the script on purpose, which isn't an error.
    const char* error = (result == TCL_STOP) ? "" : TCL_GetResult(tcl->tcl);
    pntr_unload_memory(tcl->error);
    size_t size = PNTR_STRSIZE(error);
    tcl->error = (char*)pntr_load_memory(size);
    if (tcl->error != NULL) {
        PNTR_MEMCPY(tcl->error, error, size);
    }
    return result == TCL_OK || result == TCL_STOP;
}

PNTR_API bool pntr_tcl_eval(pntr_tcl* tcl, const char* script) {
    if (tcl == NULL || script == NULL) {
        return false;
    }
    TCL_Result result = _pntr_tcl_run(tcl, script, NULL);
    return _pntr_tcl_finish(tcl, result, PNTR_STRCHR(script, '\n') != NULL);
}

PNTR_API bool pntr_tcl_eval_named(pntr_tcl* tcl, const char* script, const char* fileName) {
    if (fileName == NULL) {
        return pntr_tcl_eval(tcl, script);
    }
    if (tcl == NULL || script == NULL) {
        return false;
    }
    return _pntr_tcl_finish(tcl, _pntr_tcl_run(tcl, script, fileName), true);
}

PNTR_API bool pntr_tcl_eval_file(pntr_tcl* tcl, const char* fileName) {
    if (tcl == NULL || fileName == NULL) {
        return false;
    }
    return _pntr_tcl_finish(tcl, _pntr_tcl_run_file(tcl, fileName), true);
}

PNTR_API bool pntr_tcl_call(pntr_tcl* tcl, int argc, const char* argv[]) {
    if (tcl == NULL || argc < 1 || argv == NULL) {
        return false;
    }
    TCL_Result result = TCL_Call(tcl->tcl, argc, argv);
    return _pntr_tcl_finish(tcl, (result == TCL_RETURN) ? TCL_OK : result, true);
}

/**
 * Replies with the interpreter's result, escaped so that it's only one line.
 *
 * @return False when out of memory.
 */
static bool _pntr_tcl_reply(pntr_tcl* tcl) {
    const char* result = TCL_GetResult(tcl->tcl);
    char* reply = (char*)pntr_load_memory(PNTR_STRSIZE(result) * 2);
    if (reply == NULL) {
        return false;
    }
    size_t length = 0;
    for (const char* c = result; *c != '\0'; c++) {
        bool escaped = *c == '\\' || *c == '\n' || *c == '\r';
        if (escaped) {
            reply[length++] = '\\';
        }
        reply[length++] = (*c == '\n') ? 'n' : (*c == '\r') ? 'r' : *c;
    }
    reply[length++] = '\n';
    PNTR_TCL_REPLY(tcl, reply, length);
    pntr_unload_memory(reply);
    return true;
}

/**
 * Evaluates a command from stdin, which starts on the line, and replies to it.
 */
static TCL_Result _pntr_tcl_run_command(pntr_tcl* tcl, const char* command, int line) {
    // Named by the line it starts on, so an error says where it is in stdin, even from a procedure
    // defined by an earlier command. One in a sourced file says where it is in that.
    char name[32];
    TCL_SetResultFormat(tcl->tcl, "stdin:%d", line);
    PNTR_MEMCPY(name, TCL_GetResult(tcl->tcl), PNTR_STRSIZE(TCL_GetResult(tcl->tcl)));
    TCL_Result result = TCL_EvalNamed(tcl->tcl, command, name);
    if (result == TCL_STOP) {
        return result;
    }
    if (result != TCL_OK && result != TCL_RETURN) {
        int errorLine = TCL_GetErrorLine(tcl->tcl);
        const char* errorName = TCL_GetErrorName(tcl->tcl);
        int start = line;
        if (errorLine <= 0 || errorName[0] == '\0') {
            TCL_SetResultFormat(tcl->tcl, "error: %s: %s", name, TCL_GetResult(tcl->tcl));
        }
        else if (PNTR_TCL_STRNCMP(errorName, "stdin:", 6) == 0 && TCL_ParseInt(tcl->tcl, errorName + 6, &start) == TCL_OK) {
            TCL_SetResultFormat(tcl->tcl, "error: stdin:%d: %s", start + errorLine - 1, TCL_GetResult(tcl->tcl));
        }
        else {
            TCL_SetResultFormat(tcl->tcl, "error: %s:%d: %s", errorName, errorLine, TCL_GetResult(tcl->tcl));
        }
        result = TCL_ERROR;
    }
    return _pntr_tcl_reply(tcl) ? result : TCL_ERROR;
}

PNTR_API bool pntr_tcl_eval_stdin(pntr_tcl* tcl) {
    size_t length = 0;
    size_t capacity = 4096;
    char* command = (tcl != NULL) ? (char*)pntr_load_memory(capacity) : NULL;
    if (command == NULL) {
        return false;
    }
    command[0] = '\0';
    bool succeeded = true;
    char line[4096];
    int lines = 0;
    int start = 1;
    TCL_Result result = TCL_OK;
    for (bool ended = false; !ended && result != TCL_STOP;) {
        // A command that's unfinished when the input ends still runs, to fail with what it's missing.
        ended = PNTR_TCL_GETS(tcl, line, (int)sizeof(line)) == NULL;
        if (ended && length == 0) {
            break;
        }
        size_t lineLength = ended ? 0 : PNTR_STRSIZE(line) - 1;
        if (length + lineLength + 1 > capacity) {
            capacity = (length + lineLength + 1) * 2;
            char* grown = (char*)pntr_load_memory(capacity);
            if (grown == NULL) {
                succeeded = false;
                break;
            }
            PNTR_MEMCPY(grown, command, length);
            pntr_unload_memory(command);
            command = grown;
        }
        PNTR_MEMCPY(command + length, line, lineLength);
        length += lineLength;
        command[length] = '\0';

        // A line longer than the buffer comes in pieces, so it's only counted, and run, once it ends.
        if (lineLength == sizeof(line) - 1 && line[lineLength - 1] != '\n') {
            continue;
        }
        lines++;
        if (!ended && !pntr_tcl_is_complete(command)) {
            continue;
        }

        result = _pntr_tcl_run_command(tcl, command, start);
        succeeded = succeeded && result != TCL_ERROR;
        length = 0;
        command[0] = '\0';
        start = lines + 1;
    }
    pntr_unload_memory(command);
    return succeeded;
}

PNTR_API bool pntr_tcl_set_args(pntr_tcl* tcl, const char* argv0, int argc, const char* const* argv) {
    if (tcl == NULL || argv0 == NULL || argc < 0 || (argc > 0 && argv == NULL)) {
        return false;
    }
    char* list = TCL_MergeList(argc, argv);
    bool set = list != NULL && TCL_SetVar(tcl->tcl, "argv0", argv0) == TCL_OK && TCL_SetVar(tcl->tcl, "argv", list) == TCL_OK &&
        TCL_SetVarInt(tcl->tcl, "argc", argc) == TCL_OK;
    TCL_Free(list);
    return set;
}

PNTR_API bool pntr_tcl_is_complete(const char* script) {
    return TCL_IsComplete(script) != 0;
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
