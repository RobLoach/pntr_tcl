# pntr_tcl

Draw on, check and save [pntr](https://github.com/robloach/pntr) images with [Tcl](https://www.tcl-lang.org/) scripts, through [MicroTCL](https://github.com/RobLoach/MicroTCL). It's useful for tests with reference images, and for generating images without writing C.

```tcl
# face.tcl: pntr_tcl --size=200x200 face.tcl
clear #87ceeb
fillcircle 100 105 70 #ffd93b
foreach x {75 125} {
    fillcircle $x 85 9 black
}
arc 100 105 38 25 155 black 3
text 76 12 black "Hello!"
assert pixel 100 105 #ffd93b
screenshot face.png
```

![face.png](examples/face.png)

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

For a script that isn't in a file, `pntr_tcl_eval(tcl, script)` runs it, and `pntr_tcl_eval_named(tcl, script, "sandbox.tcl")` runs it as if it were that file, so errors say `sandbox.tcl:3: ...`, and the files it uses are relative to it.

Add your own commands with MicroTCL's `TCL_CreateCommand()`, and get the `pntr_tcl` back in them with `pntr_tcl_get()`. Define `PNTR_TCL_PUTS(tcl, text, length)` to send what `puts` prints somewhere other than stdout. MicroTCL's memory goes through pntr's, so `PNTR_MALLOC`, `PNTR_FREE` and `PNTR_MEMCPY` apply to it.

## Commands

Along with the Tcl commands of MicroTCL, like `set`, `proc`, `foreach` and `expr`:

| Command | Description |
| --- | --- |
| `clear color` | Fill the image with a color. |
| `pixel x y ?color?` | Draw a pixel, or get its color, like `#e62937ff`. |
| `rect x y width height color ?thickness?` | Draw a rectangle outline. |
| `fillrect x y width height color` | Draw a filled rectangle. |
| `roundrect x y width height radius color ?thickness?` | Draw a rounded rectangle outline. |
| `fillroundrect x y width height radius color` | Draw a filled rounded rectangle. |
| `line x1 y1 x2 y2 color ?thickness?` | Draw a line. |
| `polyline color ?thickness? x1 y1 x2 y2 ...` | Draw connected lines. |
| `triangle x1 y1 x2 y2 x3 y3 color ?thickness?` | Draw a triangle outline. |
| `filltriangle x1 y1 x2 y2 x3 y3 color` | Draw a filled triangle. |
| `polygon color ?thickness? x1 y1 x2 y2 x3 y3 ...` | Draw a polygon outline. |
| `fillpolygon color x1 y1 x2 y2 x3 y3 ...` | Draw a filled polygon. |
| `circle x y radius color ?thickness?` | Draw a circle outline. |
| `fillcircle x y radius color` | Draw a filled circle. |
| `ellipse x y radiusX radiusY color ?thickness?` | Draw an ellipse outline. |
| `fillellipse x y radiusX radiusY color` | Draw a filled ellipse. |
| `arc x y radius start end color ?thickness?` | Draw an arc, in degrees clockwise from the right. |
| `gradient x y width height topLeft topRight bottomLeft bottomRight` | Draw a rectangle blending between its corner colors. |
| `text x y color text` | Draw text with pntr_tcl::font, or the default font. |
| `textsize text` | Get how big text is when drawn, as "width height". |
| `font file ?size?`, `font file characters`, `font default` | Use a TTF font, a BMFont image with its characters, or the default font. |
| `image file x y` | Draw an image file. |
| `size ?width height ?color??` | Get the image's size as "width height", or resize the canvas, keeping the image at the top left. |
| `screenshot file ?scale?` | Save the image, optionally scaled up. |
| `ascii ?columns?` | Get the image as ASCII art. |
| `assert expression ?message?` | Fail unless the expression is true. |
| `assert image file ?tolerance? ?diff?` | Fail unless the image matches the file, optionally saving a diff. |
| `assert pixel x y color ?tolerance?` | Fail unless the pixel is the color. |
| `ignore x y width height`, `ignore none` | Have `assert image` ignore an area, like a clock, or stop ignoring them. |
| `source file` | Run another script, relative to the one running. |
| `puts ?-nonewline? text` | Print text, through PNTR_TCL_PUTS. |

Files that `image`, `font`, `screenshot` and `assert image` use are relative to the script running, like with `source`, or to the current directory when no script file is running.

Colors are names like `red`, or hex like `#ff0000`, `#ff000080`, `#f00` and `#f008`. The names are pntr's: black, white, raywhite, gray, lightgray, darkgray, red, maroon, orange, yellow, gold, green, lime, darkgreen, skyblue, blue, darkblue, purple, violet, darkpurple, pink, magenta, beige, brown, darkbrown and blank. The tolerance is how far each color channel may be from the expected one, from 0 to 255. With `pntr_tcl::update` set, `assert image` saves the image to the file rather than comparing with it, which updates reference images.

Numbers are from -1000000 to 1000000, which is far beyond any image, while keeping drawing fast. Thicknesses are from 1 to 64, ellipse radii and rounded corners are from 0 to 30000, and font sizes are from 1 to 256. Define `PNTR_TCL_MAX_INT`, `PNTR_TCL_MAX_THICKNESS`, `PNTR_TCL_MAX_ELLIPSE` or `PNTR_TCL_MAX_FONT_SIZE` to change them.

## pntr_tcl

[bin/pntr_tcl.c](bin/pntr_tcl.c) runs scripts without writing C, from files or stdin, against a blank image, 256x256 unless `--size` says otherwise:

```bash
pntr_tcl --size=200x200 face.tcl
printf 'clear red\nscreenshot red.png\n' | pntr_tcl
```

A file stops at its first error, saying where it is. From stdin, each command runs as soon as it's complete, and replies with a line, which is its result, or `error: stdin:3: ...` without stopping, so another program can drive it. Each script, or command from stdin, can run at most `--limit` commands, 1000000 unless it says otherwise, or 0 for no limit, so that one that never ends, like `while 1 {}`, fails rather than running forever. With `--update`, `assert image` saves the image as the reference.

To read a script a line at a time yourself, `pntr_tcl_is_complete()` says when it's complete, with its braces, brackets and quotes closed.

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
