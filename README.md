# pntr_tcl

Draw on, check and save [pntr](https://github.com/robloach/pntr) images with [Tcl](https://www.tcl-lang.org/) scripts, through [MicroTCL](https://github.com/RobLoach/MicroTCL). It's useful for tests with reference images, and for generating images without writing C.

```tcl
# hello.tcl: pntr_tcl --size=160x80 hello.tcl
clear skyblue
fillcircle 40 40 24 gold
fillcircle 32 34 3 black
fillcircle 48 34 3 black
arc 40 40 13 25 155 black 2
text 76 36 black "Hello!"
screenshot hello.png
```

![hello.png](examples/hello.png)

There's a longer one in [examples/face.tcl](examples/face.tcl), which checks what it draws.

Try it in the [sandbox](https://robloach.github.io/pntr_tcl/), which runs scripts in the browser, from [examples/pntr_tcl_web](examples/pntr_tcl_web).

## Usage

Include [pntr.h](https://github.com/robloach/pntr) first, then [pntr_tcl.h](pntr_tcl.h). In one source file, define `PNTR_TCL_IMPLEMENTATION` before including it, which also adds MicroTCL's implementation from [external/MicroTCL.h](external/MicroTCL.h).

```c
#define PNTR_IMPLEMENTATION
#include "pntr.h"

#define PNTR_TCL_IMPLEMENTATION
#include "pntr_tcl.h"

pntr_image* image = pntr_gen_image_color(200, 200, PNTR_BLACK);
pntr_tcl* tcl = pntr_load_tcl(image);
if (!pntr_tcl_eval_file(tcl, "face.tcl")) {
    printf("%s\n", pntr_tcl_error(tcl)); // Like "face.tcl:3: invalid command name "nope""
}
pntr_unload_tcl(tcl);
```

### C API

| Function | Description |
| --- | --- |
| `pntr_tcl* pntr_load_tcl(pntr_image* image)` | Create an interpreter with the commands that draw on and check the image. |
| `void pntr_unload_tcl(pntr_tcl* tcl)` | Unload an interpreter. The image is not unloaded. |
| `bool pntr_tcl_eval(pntr_tcl* tcl, const char* script)` | Run a script. |
| `bool pntr_tcl_eval_named(pntr_tcl* tcl, const char* script, const char* fileName)` | Run a script as if it were the file, so errors say where they are in it. |
| `bool pntr_tcl_eval_file(pntr_tcl* tcl, const char* fileName)` | Run a script file. Files that it uses are relative to it. |
| `bool pntr_tcl_call(pntr_tcl* tcl, int argc, const char* argv[])` | Call a command or procedure with its words already split, like a script's own callbacks. |
| `bool pntr_tcl_eval_stdin(pntr_tcl* tcl)` | Run commands from stdin, each once it's complete, replying to each with a line. |
| `bool pntr_tcl_set_args(pntr_tcl* tcl, const char* argv0, int argc, const char* const* argv)` | Set the scripts' `$argv0`, `$argv` and `$argc`. |
| `const char* pntr_tcl_error(pntr_tcl* tcl)` | Get the last error, with where it is. |
| `pntr_tcl* pntr_tcl_get(TCL* tcl)` | Get the `pntr_tcl` from within your own command. |
| `TCL_Result pntr_tcl_get_color(TCL* tcl, const char* text, pntr_color* color)` | Parse a color, like `red` or `#ff0000`, in your own command. |
| `TCL_Result pntr_tcl_get_int(TCL* tcl, const char* text, int* value)` | Parse a whole number in your own command. |
| `char* pntr_tcl_path(pntr_tcl* tcl, const char* fileName)` | Get the path of a file given to your own command, relative to the script. Unload it with `pntr_unload_memory()`. |
| `bool pntr_tcl_has_extension(const char* fileName, const char* extension)` | Whether a file name ends with an extension, like `.png`, ignoring case. |
| `bool pntr_tcl_is_complete(const char* script)` | Whether a script is complete, with its braces, brackets and quotes closed, to read one a line at a time. |

Add your own commands to `pntr_tcl::tcl` with MicroTCL's `TCL_CreateCommand()`, keeping their data in `pntr_tcl::userData`. The commands that change the image's size, `size`, `rotate`, `scale` and `crop`, change it in place, so `pntr_tcl::image` stays the same pointer, and then call `pntr_tcl::resized` when it's set. Change `pntr_tcl::image` to draw on another image, `pntr_tcl::font` to change the font of `text`, and set `pntr_tcl::update` to have `assert image` update reference images.

Define `PNTR_TCL_PUTS(tcl, text, length)` to send what `puts` prints somewhere other than stdout, and `PNTR_TCL_PUTS_ERROR(tcl, text, length)` for what `puts stderr` prints. `pntr_tcl_eval_stdin()` reads commands with `PNTR_TCL_GETS(tcl, buffer, size)`, which is like `fgets()`, and replies with `PNTR_TCL_REPLY(tcl, text, length)`, so it can work over a socket instead. MicroTCL's memory goes through pntr's, so `PNTR_MALLOC`, `PNTR_FREE` and `PNTR_MEMCPY` apply to it.

For a smaller build, [MicroTCL's switches](https://github.com/RobLoach/MicroTCL#c-standard-library) leave out the Tcl commands a project doesn't need, when defined before the implementation. Like `MICROTCL_NO_FORMAT`, `MICROTCL_NO_SCAN`, `MICROTCL_NO_LIST_EXTRAS`, `MICROTCL_NO_STRING_IS` and `MICROTCL_NO_UPLEVEL`, or `MICROTCL_NO_MATH` to leave out `expr`'s math functions, like `sqrt()`, along with math.h and `-lm`, as long as pntr uses its own sine and cosine rather than math.h's through `PNTR_ENABLE_MATH`. The `pntr_tcl` CMake target links `m` for them, outside of MSVC.

## Commands

Along with the Tcl commands of MicroTCL, like `set`, `proc`, `foreach` and `expr`:

| Command | Description |
| --- | --- |
| `clear color` | Fill the image with a color. |
| `pixel x y ?color?` | Draw a pixel, or get the color of one in the image, like `#e62937ff`. |
| `rect x y width height color ?thickness?` | Draw a rectangle outline. |
| `fillrect x y width height color` | Draw a filled rectangle. |
| `roundrect x y width height radius color ?thickness?` | Draw a rounded rectangle outline, with one corner radius, or four like `{topLeft topRight bottomRight bottomLeft}`. |
| `fillroundrect x y width height radius color` | Draw a filled rounded rectangle, with one corner radius or four. |
| `line x1 y1 x2 y2 color ?thickness?` | Draw a line. |
| `polyline color ?thickness? x1 y1 x2 y2 ...` | Draw connected lines. |
| `curve x1 y1 cx1 cy1 cx2 cy2 x2 y2 color ?thickness?` | Draw a curve from x1 y1 to x2 y2, bending toward the two control points between them. |
| `triangle x1 y1 x2 y2 x3 y3 color ?thickness?` | Draw a triangle outline. |
| `filltriangle x1 y1 x2 y2 x3 y3 color` | Draw a filled triangle. |
| `polygon color ?thickness? x1 y1 x2 y2 x3 y3 ...` | Draw a polygon outline. |
| `fillpolygon color x1 y1 x2 y2 x3 y3 ...` | Draw a filled polygon. |
| `spline color ?thickness? x1 y1 x2 y2 ...` | Draw a smooth curve through points. Repeat the first point at the end to close it. |
| `fillspline color x1 y1 x2 y2 x3 y3 ...` | Draw a filled shape with a smooth outline through points. |
| `circle x y radius color ?thickness?` | Draw a circle outline. |
| `fillcircle x y radius color` | Draw a filled circle. |
| `ellipse x y radiusX radiusY color ?thickness?` | Draw an ellipse outline. |
| `fillellipse x y radiusX radiusY color` | Draw a filled ellipse. |
| `arc x y radius start end color ?thickness?` | Draw an arc, in degrees clockwise from the right. |
| `fillarc x y radius start end color` | Draw a filled pie slice, with the same angles as `arc`. |
| `gradient x y width height topLeft topRight bottomLeft bottomRight` | Draw a rectangle blending between its corner colors. |
| `text x y color text ?-align alignment?` | Draw text with pntr_tcl::font, or the default font. `-align` puts x at the `left`, `center` or `right` of each line. |
| `textsize text` | Get how big text is when drawn, as "width height". |
| `font file ?size?`, `font file characters`, `font file width height characters`, `font default` | Use a TTF font, a BMFont image with its characters, a TTY font image with its characters in a grid of the width and height, or the default font. |
| `image file x y ?options?` | Draw an image file. Options change it first, in order: `-rect x y width height` cuts out an area, `-flip direction` mirrors it like `flip`, `-scale factor` and `-rotate degrees` stretch and turn it like `scale` and `rotate`, and `-tint color` tints it, with the last one when there's more than one. `-smooth` blends the pixels when scaling and rotating. |
| `image load file ?options?` | Load an image file to draw more than once, and get a name for it, like `image1`. Takes the same options as `image`, applied once. |
| `image name x y ?options?` | Draw a loaded image. |
| `image size name` | Get a loaded image's size as "width height". |
| `image unload name` | Unload a loaded image, which otherwise happens with the interpreter. |
| `size ?width height ?color??` | Get the image's size as "width height", resizing the canvas first when given one, keeping the image at the top left. |
| `flip ?direction?` | Mirror the image, `horizontal` by default, `vertical` or `both`. |
| `rotate degrees ?smooth?` | Rotate the image clockwise, growing the canvas to fit it with blank corners, or swapping its width and height for a quarter turn. |
| `scale factor ?smooth?`, `scale width height ?smooth?` | Stretch the image by a factor, like `2` or `0.5`, or to a size. |
| `crop x y width height` | Cut the image down to an area within it. |
| `filter grayscale`, `filter invert`, `filter tint color`, `filter brightness amount`, `filter contrast amount`, `filter fade amount`, `filter replace color with` | Change the colors of the image, or the area that `clip` set. Amounts are from -1 to 1, where brightness brightens or darkens, contrast adds or takes away contrast, and fade makes it more or less transparent. |
| `clip ?x y width height?`, `clip none` | Keep drawing, and `filter`, inside an area of the image, or anywhere again, getting the area as "x y width height". `clear` and `flip` still change the whole image, and `crop` resets it. |
| `screenshot file ?scale?` | Save the image as a `.png`, `.jpg` or `.bmp`, optionally scaled up. |
| `ascii ?columns?` | Get the image as ASCII art. |
| `assert expression ?message?` | Fail unless the expression is true. |
| `assert image file ?tolerance? ?diff?` | Fail unless the image matches the file, optionally saving a diff. |
| `assert pixel x y color ?tolerance?` | Fail unless the pixel is the color. |
| `ignore x y width height`, `ignore none` | Have `assert image` ignore an area, like a clock, or stop ignoring them. |
| `source file` | Run another script, relative to the one running. |
| `puts ?-nonewline? ?channel? text` | Print text, through PNTR_TCL_PUTS, or PNTR_TCL_PUTS_ERROR for `stderr`. |

Files that `image`, `font`, `screenshot` and `assert image` use are relative to the script running, like with `source`, or to the current directory when no script file is running.

Commands that take any number of points, like `polyline` and `spline`, also take them as lists, like `spline red $points`.

Keep a loaded image's name in a variable, then draw it as many times as you like, without loading it each time:

```tcl
set ship [image load ship.png -scale 2]
for {set x 0} {$x < 200} {incr x 40} {
    image $ship $x 10
}

# Center it along the bottom.
lassign [image size $ship] width height
image $ship [expr {(200 - $width) / 2}] [expr {200 - $height}]
```

A file that's named like a loaded image, or `load`, `size` or `unload`, needs its directory, like `./load`.

`rotate` and `scale` keep pixels sharp, for pixel art, unless they're `smooth`.

Colors are names like `red`, in any case, or hex like `#ff0000`, `#ff000080`, `#f00` and `#f008`. The names are pntr's: black, white, raywhite, gray, lightgray, darkgray, red, maroon, orange, yellow, gold, green, lime, darkgreen, skyblue, blue, darkblue, purple, violet, darkpurple, pink, magenta, beige, brown, darkbrown and blank. The tolerance is how far each color channel may be from the expected one, from 0 to 255. The `assert image` diff shows differing pixels in magenta, ignored ones in dark blue and matching ones dimmed; when the sizes differ, it covers both images and pixels only one of them covers differ. With `pntr_tcl::update` set, `assert image` saves the image to the file rather than comparing with it, which updates reference images.

Numbers are from -1000000 to 1000000, which is far beyond any image, while keeping drawing fast. Thicknesses are from 1 to 64, ellipse radii and rounded corners are from 0 to 30000, font sizes are from 1 to 256, up to 256 images can be loaded at once, and `size`, `scale`, `rotate` and `screenshot`, along with `-scale` and `-rotate`, can make an image up to 16384x16384, which is 1 GiB of pixels, failing before they allocate it. Define `PNTR_TCL_MAX_INT`, `PNTR_TCL_MAX_THICKNESS`, `PNTR_TCL_MAX_ELLIPSE`, `PNTR_TCL_MAX_FONT_SIZE`, `PNTR_TCL_MAX_IMAGES` or `PNTR_TCL_MAX_SIZE` to change them, like the sandbox does, which defines `PNTR_TCL_MAX_SIZE` as 4096.

## pntr_tcl

[bin/pntr_tcl.c](bin/pntr_tcl.c) runs scripts without writing C, from files or stdin, against a blank image, 256x256 unless `--size` says otherwise:

```bash
pntr_tcl --size=200x200 face.tcl
printf 'clear red\nscreenshot red.png\n' | pntr_tcl
pntr_tcl badge.tcl -- "Rob Loach" gold
```

A file stops at its first error, saying where it is. From stdin, each command runs as soon as it's complete, and replies with one line, which is its result, with newlines and backslashes escaped, or `error: stdin:3: ...` without stopping, so another program can drive it. One that's unfinished when the input ends fails, like in a file. Each script, or command from stdin, can run at most `--limit` commands, 1000000 unless it says otherwise, or 0 for no limit, so that one that never ends, like `while 1 {}`, fails rather than running forever. With `--update`, `assert image` saves the image as the reference. The arguments after `--` are the scripts' `$argv`, with `$argc` of them, like with Tcl's tclsh, so one script can draw many images, and `$argv0` is the first file. `exit ?code?` stops there, without running any more files or commands.

## Build

Builds the `pntr_tcl` command line tool and runs the tests, fetching pntr:

```bash
cmake -B build
cmake --build build
ctest --test-dir build
```

## License

Unless stated otherwise, all works are:

- Copyright (c) 2026 [Rob Loach](https://robloach.net)

... and licensed under:

- [zlib License](LICENSE)

[external/MicroTCL.h](external/MicroTCL.h) is [MicroTCL](https://github.com/RobLoach/MicroTCL), also zlib licensed. [test/resources/tuffy.ttf](test/resources/tuffy.ttf) is the public domain Tuffy font.
