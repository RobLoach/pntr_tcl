# pntr_tcl Documentation

The commands are in the [README](../README.md#commands).

## C API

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

## Your Own Commands

Add your own commands to `pntr_tcl::tcl` with MicroTCL's `TCL_CreateCommand()`, keeping their data in `pntr_tcl::userData`. The commands that change the image's size, `size`, `rotate`, `scale` and `crop`, change it in place, so `pntr_tcl::image` stays the same pointer, and then call `pntr_tcl::resized` when it's set. Change `pntr_tcl::image` to draw on another image, `pntr_tcl::font` to change the font of `text`, and set `pntr_tcl::update` to have `assert image` update reference images.

## Output and Memory

Define `PNTR_TCL_PUTS(tcl, text, length)` to send what `puts` prints somewhere other than stdout, and `PNTR_TCL_PUTS_ERROR(tcl, text, length)` for what `puts stderr` prints. `pntr_tcl_eval_stdin()` reads commands with `PNTR_TCL_GETS(tcl, buffer, size)`, which is like `fgets()`, and replies with `PNTR_TCL_REPLY(tcl, text, length)`, so it can work over a socket instead. MicroTCL's memory goes through pntr's, so `PNTR_MALLOC`, `PNTR_FREE` and `PNTR_MEMCPY` apply to it.

## Smaller Builds

For a smaller build, [MicroTCL's switches](https://github.com/RobLoach/MicroTCL#c-standard-library) leave out the Tcl commands a project doesn't need, when defined before the implementation. Like `MICROTCL_NO_FORMAT`, `MICROTCL_NO_SCAN`, `MICROTCL_NO_LIST_EXTRAS`, `MICROTCL_NO_STRING_IS` and `MICROTCL_NO_UPLEVEL`, or `MICROTCL_NO_MATH` to leave out `expr`'s math functions, like `sqrt()`, along with math.h and `-lm`, as long as pntr uses its own sine and cosine rather than math.h's through `PNTR_ENABLE_MATH`. The `pntr_tcl` CMake target links `m` for them, outside of MSVC.

## Loaded Images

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

## Comparing Images

The tolerance is how far each color channel may be from the expected one, from 0 to 255. The `assert image` diff shows differing pixels in magenta, ignored ones in dark blue and matching ones dimmed; when the sizes differ, it covers both images and pixels only one of them covers differ. With `pntr_tcl::update` set, `assert image` saves the image to the file rather than comparing with it, which updates reference images.

## Limits

Numbers are from -1000000 to 1000000, which is far beyond any image, while keeping drawing fast. Thicknesses are from 1 to 64, ellipse radii and rounded corners are from 0 to 30000, font sizes are from 1 to 256, up to 256 images can be loaded at once, and `size`, `scale`, `rotate` and `screenshot`, along with `-scale` and `-rotate`, can make an image up to 16384x16384, which is 1 GiB of pixels, failing before they allocate it. Define `PNTR_TCL_MAX_INT`, `PNTR_TCL_MAX_THICKNESS`, `PNTR_TCL_MAX_ELLIPSE`, `PNTR_TCL_MAX_FONT_SIZE`, `PNTR_TCL_MAX_IMAGES` or `PNTR_TCL_MAX_SIZE` to change them, like the sandbox does, which defines `PNTR_TCL_MAX_SIZE` as 4096.

## Command Line

The [pntr_tcl](../bin/pntr_tcl.c) tool runs files, or commands from stdin when there are none.

A file stops at its first error, saying where it is. From stdin, each command runs as soon as it's complete, and replies with one line, which is its result, with newlines and backslashes escaped, or `error: stdin:3: ...` without stopping, so another program can drive it. One that's unfinished when the input ends fails, like in a file. Each script, or command from stdin, can run at most `--limit` commands, 1000000 unless it says otherwise, or 0 for no limit, so that one that never ends, like `while 1 {}`, fails rather than running forever. With `--update`, `assert image` saves the image as the reference. The arguments after `--` are the scripts' `$argv`, with `$argc` of them, like with Tcl's tclsh, so one script can draw many images, and `$argv0` is the first file. `exit ?code?` stops there, without running any more files or commands.
