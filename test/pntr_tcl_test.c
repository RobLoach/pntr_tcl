#define UNIT_TEST_PREFIX ""
#define UNIT_STATIC
#include "unit.h"

#include <stdio.h> // remove()
#include <stdlib.h> // malloc()

// Count what pntr allocates, which includes MicroTCL's memory, through pntr_load_memory().
// The largest one is kept too, to check that sizes over the limit fail before the image is allocated.
static int test_allocations = 0;
static size_t test_largest_allocation = 0;
static void* test_malloc(size_t size) {
    test_allocations++;
    test_largest_allocation = (size > test_largest_allocation) ? size : test_largest_allocation;
    return malloc(size);
}
#define PNTR_MALLOC(size) test_malloc(size)

#define PNTR_ENABLE_DEFAULT_FONT
#define PNTR_ENABLE_TTF
#define PNTR_IMPLEMENTATION
#include "pntr.h"

// Small, so that images near the limit are quick to make.
#define PNTR_TCL_MAX_SIZE 1024
#include "../pntr_tcl.h"

// Capture what `puts` writes, with `puts stderr` marked with a !.
static char test_output[64];
static size_t test_output_length = 0;
static void test_puts(pntr_tcl* tcl, const char* text, size_t length) {
    (void)tcl;
    for (size_t i = 0; i < length && test_output_length + 1 < sizeof(test_output); i++) {
        test_output[test_output_length++] = text[i];
    }
    test_output[test_output_length] = '\0';
}
static void test_puts_error(pntr_tcl* tcl, const char* text, size_t length) {
    test_puts(tcl, "!", 1);
    test_puts(tcl, text, length);
}

#define PNTR_TCL_PUTS(tcl, text, length) test_puts((tcl), (text), (length))
#define PNTR_TCL_PUTS_ERROR(tcl, text, length) test_puts_error((tcl), (text), (length))

// Have pntr_tcl_eval_stdin() read from a string, and keep its replies.
static const char* test_input = "";
static char test_replies[256];
static char* test_gets(char* buffer, int size) {
    int length = 0;
    while (length < size - 1 && test_input[0] != '\0') {
        buffer[length++] = *test_input++;
        if (buffer[length - 1] == '\n') {
            break;
        }
    }
    buffer[length] = '\0';
    return (length > 0) ? buffer : NULL;
}
static void test_reply(const char* text, size_t length) {
    size_t used = strlen(test_replies);
    if (used + length < sizeof(test_replies)) {
        memcpy(test_replies + used, text, length);
        test_replies[used + length] = '\0';
    }
}

#define PNTR_TCL_GETS(tcl, buffer, size) ((void)(tcl), test_gets((buffer), (size)))
#define PNTR_TCL_REPLY(tcl, text, length) ((void)(tcl), test_reply((text), (length)))
#define PNTR_TCL_IMPLEMENTATION
#include "../pntr_tcl.h"

/**
 * Creates an interpreter for a test, with a fresh 32x16 black image.
 */
static pntr_tcl* test_tcl(void) {
    pntr_tcl* tcl = pntr_load_tcl(pntr_gen_image_color(32, 16, PNTR_BLACK));
    TCL_SetOutput(tcl->tcl, NULL, NULL);
    return tcl;
}

static void test_unload(pntr_tcl* tcl) {
    pntr_unload_image(tcl->image);
    pntr_unload_tcl(tcl);
}

/**
 * A command added by the application, which gets the pntr_tcl back.
 */
static TCL_Result test_width(TCL* tcl, int argc, const char* argv[], void* userdata) {
    (void)argc;
    (void)argv;
    (void)userdata;
    return TCL_SetResultInt(tcl, pntr_tcl_get(tcl)->image->width);
}

/**
 * Stops the script, like an exit command.
 */
static TCL_Result test_exit(TCL* tcl, int argc, const char* argv[], void* userdata) {
    (void)argc;
    (void)argv;
    (void)userdata;
    return TCL_Stop(tcl);
}

/**
 * Counts the times that the image is resized, checking that it already has its new size.
 */
static int test_resizes = 0;
static int test_resized_width = 0;
static void test_resized(pntr_tcl* tcl) {
    test_resizes++;
    test_resized_width = tcl->image->width;
}

MODULE(pntr_tcl, {
    IT("pntr_load_tcl(), pntr_unload_tcl()", {
        EQUALS(pntr_load_tcl(NULL), NULL);
        pntr_tcl* tcl = test_tcl();
        NEQUALS(tcl, NULL);
        NEQUALS(tcl->tcl, NULL);
        EQUALS(pntr_tcl_get(tcl->tcl), tcl);
        test_unload(tcl);
        pntr_unload_tcl(NULL);
    });

    IT("pntr_tcl_eval(), pntr_tcl_error()", {
        pntr_tcl* tcl = test_tcl();
        EQUALS(pntr_tcl_eval(tcl, "set x [expr {6 * 7}]"), true);
        STREQUALS(pntr_tcl_error(tcl), "42");
        EQUALS(pntr_tcl_eval(tcl, "nope"), false);
        STREQUALS(pntr_tcl_error(tcl), "invalid command name \"nope\"");
        EQUALS(pntr_tcl_eval(tcl, "set a 1\nrect 1 2 x 4 red"), false);
        STREQUALS(pntr_tcl_error(tcl), "line 2: expected integer but got \"x\"");
        EQUALS(pntr_tcl_eval(tcl, "rect 1 2"), false);
        STREQUALS(pntr_tcl_error(tcl), "wrong # args: should be \"rect x y width height color ?thickness?\"");
        EQUALS(pntr_tcl_eval(tcl, "pixel 0 0 nocolor"), false);
        STREQUALS(pntr_tcl_error(tcl), "expected a color like red or #ff0000 but got \"nocolor\"");
        EQUALS(pntr_tcl_eval(tcl, "fillrect 0 0 4 4 #12345"), false);
        EQUALS(pntr_tcl_eval(tcl, "clear RED; assert pixel 0 0 red; pixel 1 1 DarkBlue; assert pixel 1 1 darkblue"), true);
        EQUALS(pntr_tcl_eval(tcl, "pixel 0 0 REDS"), false);
        STREQUALS(pntr_tcl_error(tcl), "expected a color like red or #ff0000 but got \"REDS\"");
        EQUALS(pntr_tcl_eval(tcl, "pixel 0 0 Re"), false);
        test_unload(tcl);
    });

    IT("drawing commands", {
        pntr_tcl* tcl = test_tcl();
        EQUALS(pntr_tcl_eval(tcl,
            "clear #102030\n"
            "pixel 1 1 red\n"
            "fillrect 4 4 2 2 #00ff0080\n"
            "rect 10 0 6 6 white 2\n"
            "line 0 15 31 15 blue 1\n"
            "circle 24 8 3 yellow\n"
            "fillcircle 24 8 1 orange\n"
            "polyline pink 20 1 30 1 30 4\n"
            "arc 8 8 4 0 180 purple\n"), true);
        EQUALS(pntr_image_get_color(tcl->image, 0, 2).value, pntr_new_color(0x10, 0x20, 0x30, 255).value);
        EQUALS(pntr_image_get_color(tcl->image, 1, 1).value, PNTR_RED.value);
        EQUALS(pntr_image_get_color(tcl->image, 11, 1).value, PNTR_WHITE.value);
        EQUALS(pntr_image_get_color(tcl->image, 5, 15).value, PNTR_BLUE.value);
        EQUALS(pntr_image_get_color(tcl->image, 24, 8).value, PNTR_ORANGE.value);
        EQUALS(pntr_image_get_color(tcl->image, 30, 3).value, PNTR_PINK.value);

        // The arc goes from its start, through the bottom, to its end.
        EQUALS(pntr_image_get_color(tcl->image, 12, 8).value, PNTR_PURPLE.value);
        EQUALS(pntr_image_get_color(tcl->image, 8, 12).value, PNTR_PURPLE.value);
        EQUALS(pntr_image_get_color(tcl->image, 4, 8).value, PNTR_PURPLE.value);

        // The green rectangle is blended, as it's half transparent.
        pntr_color blended = pntr_image_get_color(tcl->image, 4, 4);
        GREATER(blended.rgba.g, 0x20);
        LESSER(blended.rgba.g, 0xff);

        // The largest values draw without overflowing, and larger ones are errors.
        EQUALS(pntr_tcl_eval(tcl, "arc 0 0 1000000 0 90 purple; arc 1000000 -1000000 100 0 360 purple 3"), true);
        EQUALS(pntr_tcl_eval(tcl, "arc 0 0 1e30 0 90 purple"), false);
        EQUALS(pntr_tcl_eval(tcl, "arc 1000000000 -1000000000 100 0 360 purple 3"), false);
        test_unload(tcl);
    });

    IT("shapes", {
        pntr_tcl* tcl = test_tcl();
        EQUALS(pntr_tcl_eval(tcl,
            "size 64 32\n"
            "filltriangle 0 0 10 0 0 10 red\n"
            "triangle 12 0 22 0 12 10 white 1\n"
            "fillpolygon green 24 0 34 0 34 10 24 10\n"
            "polygon blue 2 36 0 46 0 46 10\n"
            "fillellipse 8 20 6 4 yellow\n"
            "ellipse 24 20 6 4 orange\n"
            "fillroundrect 34 14 12 12 3 purple\n"
            "roundrect 48 14 12 12 3 pink\n"
            "circle 4 29 2 skyblue\n"
            "circle 14 29 2 skyblue 3\n"
            "gradient 48 0 16 12 black white black white\n"), true);
        EQUALS(pntr_image_get_color(tcl->image, 2, 2).value, PNTR_RED.value);
        EQUALS(pntr_image_get_color(tcl->image, 16, 0).value, PNTR_WHITE.value);
        EQUALS(pntr_image_get_color(tcl->image, 29, 5).value, PNTR_GREEN.value);
        EQUALS(pntr_image_get_color(tcl->image, 8, 20).value, PNTR_YELLOW.value);
        EQUALS(pntr_image_get_color(tcl->image, 30, 20).value, PNTR_ORANGE.value);
        EQUALS(pntr_image_get_color(tcl->image, 40, 20).value, PNTR_PURPLE.value);
        EQUALS(pntr_image_get_color(tcl->image, 54, 14).value, PNTR_PINK.value);
        LESSER(pntr_image_get_color(tcl->image, 48, 6).rgba.r, 40);
        GREATER(pntr_image_get_color(tcl->image, 63, 6).rgba.r, 200);

        // A thick circle reaches inside its ring, where a thin one doesn't.
        EQUALS(pntr_image_get_color(tcl->image, 6, 29).value, PNTR_SKYBLUE.value);
        NEQUALS(pntr_image_get_color(tcl->image, 5, 29).value, PNTR_SKYBLUE.value);
        EQUALS(pntr_image_get_color(tcl->image, 15, 29).value, PNTR_SKYBLUE.value);

        EQUALS(pntr_tcl_eval(tcl, "polygon blue 0 0 1 1"), false);
        STREQUALS(pntr_tcl_error(tcl), "wrong # args: should be \"polygon color ?thickness? x1 y1 x2 y2 x3 y3 ...\"");
        EQUALS(pntr_tcl_eval(tcl, "fillpolygon red 0 0 1 1 2 2 3"), false);
        test_unload(tcl);
    });

    IT("curve", {
        pntr_tcl* tcl = test_tcl();

        // An arch, through both ends, and halfway up toward its control points in the middle.
        EQUALS(pntr_tcl_eval(tcl, "size 40 20; clear black; curve 0 19 0 0 39 0 39 19 white; assert pixel 0 19 white; assert pixel 39 19 white; assert pixel 20 4 white; assert pixel 20 10 black"), true);
        EQUALS(pntr_tcl_eval(tcl, "clear black; curve 2 10 2 10 30 10 30 10 red 3; assert pixel 16 10 red; assert pixel 16 9 red; assert pixel 16 13 black"), true);

        // Huge curves are drawn with at most PNTR_TCL_MAX_POINTS segments.
        EQUALS(pntr_tcl_eval(tcl, "curve -1000000 -1000000 1000000 -1000000 -1000000 1000000 1000000 1000000 red"), true);

        EQUALS(pntr_tcl_eval(tcl, "curve 0 0 1 1 2 2 3 red"), false);
        STREQUALS(pntr_tcl_error(tcl), "wrong # args: should be \"curve x1 y1 cx1 cy1 cx2 cy2 x2 y2 color ?thickness?\"");
        EQUALS(pntr_tcl_eval(tcl, "curve 0 0 1 1 2 2 3 3 red 0"), false);
        STREQUALS(pntr_tcl_error(tcl), "thickness must be from 1 to 64 but got \"0\"");
        test_unload(tcl);
    });

    IT("spline, fillspline", {
        pntr_tcl* tcl = test_tcl();

        // It passes through every point, bulging past a straight line between them.
        EQUALS(pntr_tcl_eval(tcl, "size 40 40; clear black; spline white 4 30 14 10 26 10 36 30; assert pixel 4 30 white; assert pixel 14 10 white; assert pixel 26 10 white; assert pixel 36 30 white; assert pixel 20 10 black; assert pixel 20 20 black"), true);
        EQUALS(pntr_tcl_eval(tcl, "clear black; spline red 3 2 20 38 20; assert pixel 20 19 red; assert pixel 20 21 red; assert pixel 20 23 black"), true);

        // Repeating the first point closes it, without filling it.
        EQUALS(pntr_tcl_eval(tcl, "clear black; spline white 20 4 36 20 20 36 4 20 20 4; assert pixel 4 20 white; assert pixel 20 20 black"), true);

        // Filled, it's rounder than the polygon through the same points.
        EQUALS(pntr_tcl_eval(tcl, "clear black; fillspline white 20 4 36 20 20 36 4 20; assert pixel 20 20 white; assert pixel 11 11 white; assert pixel 1 1 black; clear black; fillpolygon white 20 4 36 20 20 36 4 20; assert pixel 11 11 black"), true);

        // Huge splines are drawn with a limited number of segments.
        EQUALS(pntr_tcl_eval(tcl, "spline red 64 -1000000 -1000000 1000000 -1000000 -1000000 1000000 1000000 1000000; fillspline red -1000000 -1000000 1000000 -1000000 1000000 1000000"), true);

        EQUALS(pntr_tcl_eval(tcl, "spline red 0 0"), false);
        STREQUALS(pntr_tcl_error(tcl), "wrong # args: should be \"spline color ?thickness? x1 y1 x2 y2 ...\"");
        EQUALS(pntr_tcl_eval(tcl, "spline red 65 0 0 1 1"), false);
        STREQUALS(pntr_tcl_error(tcl), "thickness must be from 1 to 64 but got \"65\"");
        EQUALS(pntr_tcl_eval(tcl, "fillspline red 0 0 1 1"), false);
        STREQUALS(pntr_tcl_error(tcl), "wrong # args: should be \"fillspline color x1 y1 x2 y2 x3 y3 ...\"");
        test_unload(tcl);
    });

    IT("points as lists", {
        pntr_tcl* tcl = test_tcl();

        // Numbers, lists and both together draw the same, with or without a thickness.
        const char* scripts[] = {
            "polyline red 3 4 4 30 8 20 30",
            "polyline red 3 {4 4 30 8 20 30}",
            "polyline red {3 4 4 30 8 20 30}",
            "polyline red 3 {4 4} {30 8} {} 20 30",
            "set p {4 4 30 8}; lappend p 20 30; polyline red 3 $p"
        };
        pntr_image* expected = NULL;
        for (int i = 0; i < 5; i++) {
            EQUALS(pntr_tcl_eval(tcl, "size 40 40; clear black"), true);
            EQUALS(pntr_tcl_eval(tcl, scripts[i]), true);
            if (expected == NULL) {
                expected = pntr_image_copy(tcl->image);
            }
            EQUALS(memcmp(expected->data, tcl->image->data, 40 * 40 * sizeof(pntr_color)), 0);
        }
        pntr_unload_image(expected);
        EQUALS(pntr_tcl_eval(tcl, "assert pixel 4 4 red; clear black; fillpolygon red {10 10 30 10 20 30}; assert pixel 20 15 red; set p {20 4 36 20 20 36 4 20}; fillspline blue $p; spline white $p [lrange $p 0 1]; assert pixel 20 20 blue; assert pixel 4 20 white"), true);

        EQUALS(pntr_tcl_eval(tcl, "polyline red {0 0 1 x}"), false);
        STREQUALS(pntr_tcl_error(tcl), "expected integer but got \"x\"");
        EQUALS(pntr_tcl_eval(tcl, "polyline red {65 0 0 1 1}"), false);
        STREQUALS(pntr_tcl_error(tcl), "thickness must be from 1 to 64 but got \"65\"");
        EQUALS(pntr_tcl_eval(tcl, "polyline red \"{0 0\""), false);
        EQUALS(pntr_tcl_eval(tcl, "fillpolygon red {0 0 1 1 2 2 3}"), false);
        STREQUALS(pntr_tcl_error(tcl), "wrong # args: should be \"fillpolygon color x1 y1 x2 y2 x3 y3 ...\"");

        // As many points as fit, with a thickness, and one number too many.
        EQUALS(pntr_tcl_eval(tcl, "set p 2; for {set i 0} {$i < 512} {incr i} {lappend p $i $i}; polyline red $p"), true);
        EQUALS(pntr_tcl_eval(tcl, "polyline red $p 1"), false);
        STREQUALS(pntr_tcl_error(tcl), "wrong # args: should be \"polyline color ?thickness? x1 y1 x2 y2 ...\"");
        test_unload(tcl);
    });

    IT("arcs", {
        pntr_tcl* tcl = test_tcl();

        // Three quarters of a circle, thin then thick, has no gaps, from the right, through the bottom, to the top.
        for (int thickness = 1; thickness <= 3; thickness += 2) {
            char script[64];
            snprintf(script, sizeof(script), "size 32 32; clear black; arc 16 16 10 0 270 white %d", thickness);
            EQUALS(pntr_tcl_eval(tcl, script), true);
            EQUALS(pntr_image_get_color(tcl->image, 26, 16).value, PNTR_WHITE.value);
            EQUALS(pntr_image_get_color(tcl->image, 16, 26).value, PNTR_WHITE.value);
            EQUALS(pntr_image_get_color(tcl->image, 6, 16).value, PNTR_WHITE.value);
            EQUALS(pntr_image_get_color(tcl->image, 16, 6).value, PNTR_WHITE.value);
            EQUALS(pntr_image_get_color(tcl->image, 23, 9).value, PNTR_BLACK.value);

            // Every pixel of the arc is reached from its start, through its neighbors.
            static bool seen[32][32];
            int stack[32 * 32][2];
            int painted = 0, reached = 0, top = 0;
            memset(seen, 0, sizeof(seen));
            for (int y = 0; y < 32; y++) {
                for (int x = 0; x < 32; x++) {
                    painted += pntr_image_get_color(tcl->image, x, y).value == PNTR_WHITE.value;
                }
            }
            stack[top][0] = 26;
            stack[top++][1] = 16;
            seen[16][26] = true;
            while (top > 0) {
                int x = stack[--top][0], y = stack[top][1];
                reached++;
                for (int dy = -1; dy <= 1; dy++) {
                    for (int dx = -1; dx <= 1; dx++) {
                        int nx = x + dx, ny = y + dy;
                        if (nx >= 0 && ny >= 0 && nx < 32 && ny < 32 && !seen[ny][nx] && pntr_image_get_color(tcl->image, nx, ny).value == PNTR_WHITE.value) {
                            seen[ny][nx] = true;
                            stack[top][0] = nx;
                            stack[top++][1] = ny;
                        }
                    }
                }
            }
            EQUALS(reached, painted);
            GREATER(painted, 40 * thickness);
        }

        // A big arc gets more segments than pntr would pick, so it stays round between them.
        // With pntr's 64, the chord around 0 degrees would cut a pixel inside the circle.
        EQUALS(pntr_tcl_eval(tcl, "clear black; arc -990 16 1000 -2.8125 357.1875 white"), true);
        EQUALS(pntr_image_get_color(tcl->image, 10, 16).value, PNTR_WHITE.value);

        // A pie slice fills from its center out, between its angles.
        EQUALS(pntr_tcl_eval(tcl, "clear black; fillarc 16 16 10 0 90 red"), true);
        EQUALS(pntr_image_get_color(tcl->image, 16, 16).value, PNTR_RED.value);
        EQUALS(pntr_image_get_color(tcl->image, 20, 20).value, PNTR_RED.value);
        EQUALS(pntr_image_get_color(tcl->image, 25, 17).value, PNTR_RED.value);
        EQUALS(pntr_image_get_color(tcl->image, 17, 25).value, PNTR_RED.value);
        EQUALS(pntr_image_get_color(tcl->image, 12, 20).value, PNTR_BLACK.value);
        EQUALS(pntr_image_get_color(tcl->image, 20, 12).value, PNTR_BLACK.value);
        EQUALS(pntr_image_get_color(tcl->image, 12, 12).value, PNTR_BLACK.value);
        EQUALS(pntr_image_get_color(tcl->image, 24, 24).value, PNTR_BLACK.value);

        // A sweep past a whole turn is a whole turn, and huge arcs and angles stay quick.
        EQUALS(pntr_tcl_eval(tcl, "clear black; fillarc 16 16 10 0 1000000 red; fillarc 0 0 1000000 0 90 red; arc 0 0 1000000 -1000000 1000000 red 64"), true);
        EQUALS(pntr_image_get_color(tcl->image, 12, 12).value, PNTR_RED.value);
        EQUALS(pntr_tcl_eval(tcl, "arc 5 5 5 0 1000001 red"), false);
        STREQUALS(pntr_tcl_error(tcl), "angles must be from -1000000 to 1000000");
        EQUALS(pntr_tcl_eval(tcl, "fillarc 5 5 5 -1e30 0 red"), false);
        EQUALS(pntr_tcl_eval(tcl, "fillarc 5 5 -1 0 90 red"), false);
        EQUALS(pntr_tcl_eval(tcl, "fillarc 5 5 5 0 90 red 2"), false);
        STREQUALS(pntr_tcl_error(tcl), "wrong # args: should be \"fillarc x y radius start end color\"");
        test_unload(tcl);
    });

    IT("rounded corners", {
        pntr_tcl* tcl = test_tcl();

        // Four radii go top left, top right, bottom right, then bottom left, like CSS.
        EQUALS(pntr_tcl_eval(tcl, "roundrect 0 0 16 16 {0 6 0 6} white; fillroundrect 16 0 16 16 {6 0 0 3} red"), true);
        EQUALS(pntr_image_get_color(tcl->image, 0, 0).value, PNTR_WHITE.value);
        EQUALS(pntr_image_get_color(tcl->image, 15, 0).value, PNTR_BLACK.value);
        EQUALS(pntr_image_get_color(tcl->image, 15, 15).value, PNTR_WHITE.value);
        EQUALS(pntr_image_get_color(tcl->image, 0, 15).value, PNTR_BLACK.value);
        EQUALS(pntr_image_get_color(tcl->image, 16, 0).value, PNTR_BLACK.value);
        EQUALS(pntr_image_get_color(tcl->image, 31, 0).value, PNTR_RED.value);
        EQUALS(pntr_image_get_color(tcl->image, 31, 15).value, PNTR_RED.value);
        EQUALS(pntr_image_get_color(tcl->image, 16, 15).value, PNTR_BLACK.value);
        EQUALS(pntr_image_get_color(tcl->image, 17, 14).value, PNTR_RED.value);

        // A fill covers the same pixels as its outline does on each row, and a clip stays.
        const char* radii[] = {"{0 6 2 9}", "{7 7 7 7}", "{30 0 1 3}", "5"};
        for (int i = 0; i < 4; i++) {
            for (int width = 13; width <= 14; width++) {
                char script[96];
                pntr_image_set_clip(tcl->image, 1, 1, 30, 14);
                snprintf(script, sizeof(script), "clear black; fillroundrect 2 1 %d 15 %s red", width, radii[i]);
                EQUALS(pntr_tcl_eval(tcl, script), true);
                pntr_rectangle clip = pntr_image_get_clip(tcl->image);
                EQUALS(clip.x + clip.y + clip.width + clip.height, 1 + 1 + 30 + 14);
                pntr_image* fill = pntr_image_copy(tcl->image);
                snprintf(script, sizeof(script), "clear black; roundrect 2 1 %d 15 %s white", width, radii[i]);
                EQUALS(pntr_tcl_eval(tcl, script), true);
                for (int y = 0; y < 16; y++) {
                    int fillLeft = -1, fillRight = -1, outlineLeft = -1, outlineRight = -1;
                    for (int x = 0; x < 32; x++) {
                        if (pntr_image_get_color(fill, x, y).value == PNTR_RED.value) {
                            fillLeft = (fillLeft < 0) ? x : fillLeft;
                            fillRight = x;
                        }
                        if (pntr_image_get_color(tcl->image, x, y).value == PNTR_WHITE.value) {
                            outlineLeft = (outlineLeft < 0) ? x : outlineLeft;
                            outlineRight = x;
                        }
                    }
                    EQUALS(fillLeft, outlineLeft);
                    EQUALS(fillRight, outlineRight);
                }
                pntr_unload_image(fill);
            }
        }
        pntr_image_reset_clip(tcl->image);

        EQUALS(pntr_tcl_eval(tcl, "roundrect 0 0 10 10 {1 2 3} red"), false);
        STREQUALS(pntr_tcl_error(tcl), "radius must be one radius or four, like {topLeft topRight bottomRight bottomLeft}, but got \"1 2 3\"");
        EQUALS(pntr_tcl_eval(tcl, "fillroundrect 0 0 10 10 {1 2 3 30001} red"), false);
        STREQUALS(pntr_tcl_error(tcl), "radius must be from 0 to 30000");
        EQUALS(pntr_tcl_eval(tcl, "fillroundrect 0 0 10 10 {1 2 x 3} red"), false);
        EQUALS(pntr_tcl_eval(tcl, "roundrect 0 0 10 10 {1 2 -1 3} red"), false);
        EQUALS(pntr_tcl_eval(tcl, "roundrect 0 0 10 10 \"{1 2\" red"), false);
        EQUALS(pntr_tcl_eval(tcl, "fillroundrect 0 0 10 10 {1 2 3 4} red 2"), false);
        STREQUALS(pntr_tcl_error(tcl), "wrong # args: should be \"fillroundrect x y width height radius color\"");
        EQUALS(pntr_tcl_eval(tcl, "fillroundrect -1000000 -1000000 1000000 1000000 {30000 0 1 2} red; fillroundrect 5 5 -3 4 {1 2 3 4} red"), true);
        test_unload(tcl);
    });

    IT("textsize", {
        pntr_tcl* tcl = test_tcl();
        EQUALS(pntr_tcl_eval(tcl, "textsize Hi"), true);
        STREQUALS(pntr_tcl_error(tcl), "16 8");
        EQUALS(pntr_tcl_eval(tcl, "textsize {}"), true);
        STREQUALS(pntr_tcl_error(tcl), "0 0");
        EQUALS(pntr_tcl_eval(tcl, "textsize"), false);
        test_unload(tcl);
    });

    IT("text -align", {
        pntr_tcl* tcl = test_tcl();

        // Each is drawn the same as the text placed by hand, with the default font's 8x8 characters.
        EQUALS(pntr_tcl_eval(tcl, "text 0 0 white Hi -align left; screenshot pntr_tcl_test_text.png; clear black; text 0 0 white Hi; assert image pntr_tcl_test_text.png"), true);
        EQUALS(pntr_tcl_eval(tcl, "clear black; text 16 0 white Hi -align center; screenshot pntr_tcl_test_text.png; clear black; text 8 0 white Hi; assert image pntr_tcl_test_text.png"), true);
        EQUALS(pntr_tcl_eval(tcl, "clear black; text 32 0 white \"Hi\\na\" -align right; screenshot pntr_tcl_test_text.png; clear black; text 16 0 white Hi; text 24 8 white a; assert image pntr_tcl_test_text.png"), true);

        EQUALS(pntr_tcl_eval(tcl, "text 0 0 white Hi -align middle"), false);
        STREQUALS(pntr_tcl_error(tcl), "bad alignment \"middle\": must be left, center, or right");
        EQUALS(pntr_tcl_eval(tcl, "text 0 0 white Hi -size 2"), false);
        STREQUALS(pntr_tcl_error(tcl), "wrong # args: should be \"text x y color text ?-align left|center|right?\"");
        EQUALS(pntr_tcl_eval(tcl, "text 0 0 white Hi -align"), false);
        test_unload(tcl);
    });

    IT("text, font", {
        pntr_tcl* tcl = test_tcl();
        EQUALS(pntr_tcl_eval(tcl, "text 2 2 white Hi"), true);
        int white = 0;
        for (int y = 0; y < tcl->image->height; y++) {
            for (int x = 0; x < tcl->image->width; x++) {
                white += (pntr_image_get_color(tcl->image, x, y).value == PNTR_WHITE.value) ? 1 : 0;
            }
        }
        GREATER(white, 10);

        EQUALS(pntr_tcl_eval(tcl, "font resources/tuffy.ttf 20; text 0 0 white Hi"), true);
        NEQUALS(tcl->font, NULL);
        EQUALS(tcl->font, tcl->loadedFont);
        EQUALS(pntr_tcl_eval(tcl, "font resources/font.png { abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.,!?-+/}"), true);
        NEQUALS(tcl->font, NULL);
        EQUALS(pntr_tcl_eval(tcl, "font default"), true);
        EQUALS(tcl->font, NULL);
        EQUALS(pntr_tcl_eval(tcl, "font default extra"), false);
        STREQUALS(pntr_tcl_error(tcl), "wrong # args: should be \"font file ?size?, font file characters, font file width height characters, or font default\"");
        EQUALS(pntr_tcl_eval(tcl, "font missing.ttf"), false);
        STREQUALS(pntr_tcl_error(tcl), "couldn't load \"missing.ttf\"");
        EQUALS(pntr_tcl_eval(tcl, "font resources/tuffy.ttf 0"), false);
        STREQUALS(pntr_tcl_error(tcl), "font size must be from 1 to 256 but got \"0\"");
        EQUALS(pntr_tcl_eval(tcl, "font resources/tuffy.ttf 257"), false);
        STREQUALS(pntr_tcl_error(tcl), "font size must be from 1 to 256 but got \"257\"");
        EQUALS(pntr_tcl_eval(tcl, "font resources/font.png"), false);
        test_unload(tcl);
    });

    IT("font, with a TTY font", {
        pntr_tcl* tcl = test_tcl();

        // A font of two 4x4 characters: A is a filled square, and B is its left half.
        EQUALS(pntr_tcl_eval(tcl, "size 8 4; clear blank; fillrect 0 0 4 4 white; fillrect 4 0 2 4 white; screenshot pntr_tcl_test_tty.png; size 32 16"), true);
        EQUALS(pntr_tcl_eval(tcl, "clear black; font pntr_tcl_test_tty.png 4 4 AB; text 0 0 red BA; assert pixel 1 3 red; assert pixel 2 0 black; assert pixel 4 0 red; assert pixel 7 3 red; assert pixel 8 0 black"), true);
        EQUALS(pntr_tcl_eval(tcl, "textsize AAB"), true);
        STREQUALS(pntr_tcl_error(tcl), "12 4");

        EQUALS(pntr_tcl_eval(tcl, "font pntr_tcl_test_tty.png 0 4 AB"), false);
        STREQUALS(pntr_tcl_error(tcl), "couldn't load \"pntr_tcl_test_tty.png\", which doesn't fit the characters");
        EQUALS(pntr_tcl_eval(tcl, "font pntr_tcl_test_tty.png 4 AB"), false);
        STREQUALS(pntr_tcl_error(tcl), "wrong # args: should be \"font file ?size?, font file characters, font file width height characters, or font default\"");
        EQUALS(pntr_tcl_eval(tcl, "font pntr_tcl_test_tty.png 4 4 ABC"), false);
        STREQUALS(pntr_tcl_error(tcl), "couldn't load \"pntr_tcl_test_tty.png\", which doesn't fit the characters");
        EQUALS(pntr_tcl_eval(tcl, "font pntr_tcl_test_tty.png 9 4 A"), false);
        STREQUALS(pntr_tcl_error(tcl), "couldn't load \"pntr_tcl_test_tty.png\", which doesn't fit the characters");
        EQUALS(pntr_tcl_eval(tcl, "font pntr_tcl_test_tty.png 4 4 {}"), false);
        STREQUALS(pntr_tcl_error(tcl), "couldn't load \"pntr_tcl_test_tty.png\", which doesn't fit the characters");
        EQUALS(pntr_tcl_eval(tcl, "font default 4 4 AB"), false);
        EQUALS(pntr_tcl_eval(tcl, "font resources/tuffy.ttf 4 4 AB"), false);
        EQUALS(pntr_tcl_eval(tcl, "font"), false);

        // The font from before is still there.
        EQUALS(pntr_tcl_eval(tcl, "textsize AAB"), true);
        STREQUALS(pntr_tcl_error(tcl), "12 4");
        EQUALS(pntr_tcl_eval(tcl, "font pntr_tcl_test_missing.png 4 4 AB"), false);
        STREQUALS(pntr_tcl_error(tcl), "couldn't load \"pntr_tcl_test_missing.png\"");
        test_unload(tcl);
    });

    IT("image", {
        pntr_tcl* tcl = test_tcl();

        // A 4x2 image: red, blue and white along the top, on black.
        EQUALS(pntr_tcl_eval(tcl, "size 4 2; clear black; pixel 0 0 red; pixel 1 0 blue; pixel 2 0 white; screenshot pntr_tcl_test_image.png; size 32 16; clear black"), true);
        EQUALS(pntr_tcl_eval(tcl, "image pntr_tcl_test_image.png 1 1; assert pixel 1 1 red; assert pixel 3 1 white; assert pixel 0 0 black"), true);

        // The options apply in order: cut out the red and blue, then double it.
        EQUALS(pntr_tcl_eval(tcl, "clear black; image pntr_tcl_test_image.png 0 0 -rect 0 0 2 1 -scale 2; assert pixel 1 1 red; assert pixel 2 0 blue; assert pixel 3 1 blue; assert pixel 4 0 black"), true);
        EQUALS(pntr_tcl_eval(tcl, "clear black; image pntr_tcl_test_image.png 0 0 -flip horizontal; assert pixel 3 0 red; assert pixel 2 0 blue"), true);

        // A quarter turn clockwise takes the top left to the top right.
        EQUALS(pntr_tcl_eval(tcl, "clear black; image pntr_tcl_test_image.png 0 0 -rotate 90; assert pixel 1 0 red; assert pixel 1 1 blue; assert pixel 0 3 black"), true);
        EQUALS(pntr_tcl_eval(tcl, "clear black; image pntr_tcl_test_image.png 0 0 -tint blue; assert pixel 2 0 blue; assert pixel 0 1 black"), true);
        EQUALS(pntr_tcl_eval(tcl, "clear black; image pntr_tcl_test_image.png 0 0 -scale 4 -smooth; assert pixel 0 0 red; assert pixel 15 7 black"), true);

        // The start of an option works too, when it's the only one.
        EQUALS(pntr_tcl_eval(tcl, "clear black; image pntr_tcl_test_image.png 0 0 -scale 4 -smooth; set expected [pixel 3 0]"), true);
        EQUALS(pntr_tcl_eval(tcl, "clear black; image pntr_tcl_test_image.png 0 0 -sm -sc 4; assert {[pixel 3 0] eq $expected && [pixel 3 0] ne \"#ff0000\"}"), true);

        EQUALS(pntr_tcl_eval(tcl, "image pntr_tcl_test_image.png 0 0 -spin"), false);
        STREQUALS(pntr_tcl_error(tcl), "bad option \"-spin\": must be -rect, -flip, -scale, -rotate, -tint, or -smooth");
        EQUALS(pntr_tcl_eval(tcl, "image pntr_tcl_test_image.png 0 0 -scale 16 8"), false);
        STREQUALS(pntr_tcl_error(tcl), "bad option \"8\": must be -rect, -flip, -scale, -rotate, -tint, or -smooth");
        EQUALS(pntr_tcl_eval(tcl, "image"), false);
        STREQUALS(pntr_tcl_error(tcl), "wrong # args: should be \"image file x y ?options?, image name x y ?options?, image load file ?options?, image size name, or image unload name\"");
        EQUALS(pntr_tcl_eval(tcl, "clear black; image pntr_tcl_test_image.png 0 0 -tint red -tint blue; assert pixel 2 0 blue"), true);

        // Shrinking smoothly averages every pixel, like scale: an 8x8 with one black column is an eighth darker.
        EQUALS(pntr_tcl_eval(tcl, "size 8 8; clear white; fillrect 4 0 1 8 black; screenshot pntr_tcl_test_shrink.png; scale 0.125 smooth; set expected [pixel 0 0]; size 32 16; clear red"), true);
        EQUALS(pntr_tcl_eval(tcl, "image pntr_tcl_test_shrink.png 0 0 -scale 0.125 -smooth; assert pixel 0 0 $expected; assert pixel 0 0 #dfdfdf 1"), true);
        EQUALS(pntr_tcl_eval(tcl, "image [image load pntr_tcl_test_shrink.png] 1 0 -scale 0.125 -smooth; assert pixel 1 0 $expected"), true);

        EQUALS(pntr_tcl_eval(tcl, "image pntr_tcl_test_image.png 0 0 -spin 2"), false);
        STREQUALS(pntr_tcl_error(tcl), "bad option \"-spin\": must be -rect, -flip, -scale, -rotate, -tint, or -smooth");
        EQUALS(pntr_tcl_eval(tcl, "image pntr_tcl_test_image.png 0 0 -rect 0 0 2"), false);
        STREQUALS(pntr_tcl_error(tcl), "-rect needs x y width height");
        EQUALS(pntr_tcl_eval(tcl, "image pntr_tcl_test_image.png 0 0 -scale"), false);
        STREQUALS(pntr_tcl_error(tcl), "-scale needs a value");
        EQUALS(pntr_tcl_eval(tcl, "image pntr_tcl_test_image.png 0 0 -rect 2 0 4 2"), false);
        STREQUALS(pntr_tcl_error(tcl), "2 0 4 2 is outside of the 4x2 image");
        EQUALS(pntr_tcl_eval(tcl, "image pntr_tcl_test_image.png 0 0 -flip sideways"), false);
        STREQUALS(pntr_tcl_error(tcl), "bad direction \"sideways\": must be horizontal, vertical, or both");
        EQUALS(pntr_tcl_eval(tcl, "image pntr_tcl_test_image.png 0 0 -scale 0"), false);
        STREQUALS(pntr_tcl_error(tcl), "the scaled width and height must be from 1 to 1024");
        EQUALS(pntr_tcl_eval(tcl, "image pntr_tcl_test_image.png 0 0 -tint nope"), false);
        STREQUALS(pntr_tcl_error(tcl), "expected a color like red or #ff0000 but got \"nope\"");
        test_unload(tcl);
    });

    IT("image load, image unload", {
        pntr_tcl* tcl = test_tcl();
        EQUALS(pntr_tcl_eval(tcl, "size 4 2; clear black; pixel 0 0 red; pixel 1 0 blue; pixel 2 0 white; screenshot pntr_tcl_test_load.png; size 32 16; clear black"), true);
        EQUALS(pntr_tcl_eval(tcl, "set all [image load pntr_tcl_test_load.png]"), true);
        STREQUALS(pntr_tcl_error(tcl), "image1");
        EQUALS(pntr_tcl_eval(tcl, "set part [image load pntr_tcl_test_load.png -rect 1 0 2 1 -scale 2 -tint blue]"), true);
        STREQUALS(pntr_tcl_error(tcl), "image2");

        // The size is after the options, and can place the image.
        EQUALS(pntr_tcl_eval(tcl, "image size $part"), true);
        STREQUALS(pntr_tcl_error(tcl), "4 2");
        EQUALS(pntr_tcl_eval(tcl, "lassign [image size $all] width height; assert {$width == 4 && $height == 2}"), true);
        EQUALS(pntr_tcl_eval(tcl, "image size"), false);
        EQUALS(pntr_tcl_eval(tcl, "image size pntr_tcl_test_load.png"), false);
        STREQUALS(pntr_tcl_error(tcl), "no loaded image \"pntr_tcl_test_load.png\"");

        // Once loaded, they draw without the file, with the options from when they were loaded.
        EQUALS(remove("pntr_tcl_test_load.png"), 0);
        EQUALS(pntr_tcl_eval(tcl, "image $all 0 0; image $part 0 4; assert pixel 0 0 red; assert pixel 2 0 white; assert pixel 2 5 blue; assert pixel 3 4 blue; assert pixel 4 4 black"), true);

        // Options when drawing change a copy, leaving the loaded image as it was.
        EQUALS(pntr_tcl_eval(tcl, "clear black; image $all 0 0 -flip horizontal; assert pixel 3 0 red; image $all 0 0 -rect 0 0 2 1 -flip horizontal; assert pixel 1 0 red"), true);
        EQUALS(pntr_tcl_eval(tcl, "image $all 0 0 -scale 2; image $all 0 0 -rotate 90 -flip both; image $all 0 0 -tint blue"), true);
        EQUALS(pntr_tcl_eval(tcl, "image $all 0 0 -flip both -spin 2"), false);
        EQUALS(pntr_tcl_eval(tcl, "image $all 0 0 -rect 2 0 4 2"), false);
        EQUALS(pntr_tcl_eval(tcl, "clear black; image $all 0 0; assert pixel 0 0 red; assert pixel 1 0 blue; assert pixel 2 0 white; assert pixel 3 0 black"), true);

        // An unloaded name isn't used again.
        EQUALS(pntr_tcl_eval(tcl, "screenshot pntr_tcl_test_load.png; image unload $all; image load pntr_tcl_test_load.png"), true);
        STREQUALS(pntr_tcl_error(tcl), "image3");
        EQUALS(pntr_tcl_eval(tcl, "image $all 0 0"), false);
        STREQUALS(pntr_tcl_error(tcl), "couldn't load \"image1\"");
        EQUALS(pntr_tcl_eval(tcl, "image unload $all"), false);
        STREQUALS(pntr_tcl_error(tcl), "no loaded image \"image1\"");
        EQUALS(pntr_tcl_eval(tcl, "image unload image99999999999999999999"), false);
        EQUALS(pntr_tcl_eval(tcl, "image unload image02"), false);
        EQUALS(pntr_tcl_eval(tcl, "image unload image2x"), false);

        EQUALS(pntr_tcl_eval(tcl, "image load pntr_tcl_test_missing.png"), false);
        STREQUALS(pntr_tcl_error(tcl), "couldn't load \"pntr_tcl_test_missing.png\"");
        EQUALS(pntr_tcl_eval(tcl, "image load pntr_tcl_test_load.png -spin 2"), false);
        STREQUALS(pntr_tcl_error(tcl), "bad option \"-spin\": must be -rect, -flip, -scale, -rotate, -tint, or -smooth");
        EQUALS(pntr_tcl_eval(tcl, "image load"), false);
        EQUALS(pntr_tcl_eval(tcl, "image unload"), false);

        // Loading in a loop fails, rather than running out of memory, and unloading makes room.
        EQUALS(pntr_tcl_eval(tcl, "while 1 {set last [image load pntr_tcl_test_load.png]}"), false);
        STREQUALS(pntr_tcl_error(tcl), "can only load 256 images, use image unload");
        EQUALS(pntr_tcl_eval(tcl, "image $last 0 0; image unload $last; image load pntr_tcl_test_load.png"), true);
        test_unload(tcl);
    });

    IT("size", {
        pntr_tcl* tcl = test_tcl();
        pntr_image* image = tcl->image;
        EQUALS(pntr_tcl_eval(tcl, "size"), true);
        STREQUALS(pntr_tcl_error(tcl), "32 16");
        EQUALS(pntr_tcl_eval(tcl, "pixel 0 0 red; size 40 20; assert pixel 39 19 #00000000; size 50 30 white; assert pixel 49 29 white; size 8 4; size"), true);
        STREQUALS(pntr_tcl_error(tcl), "8 4");

        // The image is resized in place, keeping the pixels at the top left.
        EQUALS(tcl->image, image);
        EQUALS(pntr_image_get_color(image, 0, 0).value, PNTR_RED.value);
        EQUALS(pntr_tcl_eval(tcl, "size 0 10"), false);
        STREQUALS(pntr_tcl_error(tcl), "width and height must be positive");
        test_unload(tcl);
    });

    IT("flip", {
        pntr_tcl* tcl = test_tcl();
        pntr_image* image = tcl->image;
        EQUALS(pntr_tcl_eval(tcl, "pixel 0 0 red; pixel 1 0 blue; flip; assert pixel 31 0 red; assert pixel 30 0 blue; assert pixel 0 0 black"), true);
        EQUALS(pntr_tcl_eval(tcl, "flip vertical; assert pixel 31 15 red; assert pixel 31 0 black"), true);
        EQUALS(pntr_tcl_eval(tcl, "flip both; assert pixel 0 0 red; assert pixel 1 0 blue; flip horizontal; assert pixel 31 0 red; size"), true);
        STREQUALS(pntr_tcl_error(tcl), "32 16");
        EQUALS(tcl->image, image);
        EQUALS(pntr_tcl_eval(tcl, "flip diagonal"), false);
        STREQUALS(pntr_tcl_error(tcl), "bad direction \"diagonal\": must be horizontal, vertical, or both");
        EQUALS(pntr_tcl_eval(tcl, "flip both both"), false);
        STREQUALS(pntr_tcl_error(tcl), "wrong # args: should be \"flip ?horizontal|vertical|both?\"");
        test_unload(tcl);
    });

    IT("rotate", {
        pntr_tcl* tcl = test_tcl();
        pntr_image* image = tcl->image;

        // A quarter turn clockwise swaps the width and height, taking the top left to the top right.
        EQUALS(pntr_tcl_eval(tcl, "pixel 0 0 red; pixel 1 0 blue; rotate 90; assert pixel 15 0 red; assert pixel 15 1 blue; size"), true);
        STREQUALS(pntr_tcl_error(tcl), "16 32");
        EQUALS(pntr_tcl_eval(tcl, "rotate -90; assert pixel 0 0 red; assert pixel 1 0 blue; rotate 180 smooth; assert pixel 31 15 red; assert pixel 30 15 blue; size"), true);
        STREQUALS(pntr_tcl_error(tcl), "32 16");
        EQUALS(pntr_tcl_eval(tcl, "rotate 360; assert pixel 31 15 red; size"), true);
        STREQUALS(pntr_tcl_error(tcl), "32 16");

        // Other angles grow the canvas to fit, with blank corners.
        EQUALS(pntr_tcl_eval(tcl, "rotate 45; size"), true);
        STREQUALS(pntr_tcl_error(tcl), "34 34");
        EQUALS(pntr_tcl_eval(tcl, "assert pixel 0 0 blank; assert pixel 17 17 black"), true);
        EQUALS(tcl->image, image);

        EQUALS(pntr_tcl_eval(tcl, "rotate"), false);
        STREQUALS(pntr_tcl_error(tcl), "wrong # args: should be \"rotate degrees ?smooth?\"");
        EQUALS(pntr_tcl_eval(tcl, "rotate left"), false);
        STREQUALS(pntr_tcl_error(tcl), "expected floating-point number but got \"left\"");
        EQUALS(pntr_tcl_eval(tcl, "rotate 90 blurry"), false);
        STREQUALS(pntr_tcl_error(tcl), "bad filter \"blurry\": must be smooth");
        EQUALS(pntr_tcl_eval(tcl, "rotate 1000001"), false);
        STREQUALS(pntr_tcl_error(tcl), "degrees must be from -1000000 to 1000000");
        test_unload(tcl);
    });

    IT("scale", {
        pntr_tcl* tcl = test_tcl();
        pntr_image* image = tcl->image;

        // Nearest neighbor by default, so each pixel becomes a sharp block.
        EQUALS(pntr_tcl_eval(tcl, "pixel 0 0 red; pixel 31 15 blue; scale 2; assert pixel 1 1 red; assert pixel 2 2 black; assert pixel 62 30 blue; size"), true);
        STREQUALS(pntr_tcl_error(tcl), "64 32");
        EQUALS(pntr_tcl_eval(tcl, "scale 0.5; assert pixel 0 0 red; assert pixel 31 15 blue; size"), true);
        STREQUALS(pntr_tcl_error(tcl), "32 16");
        EQUALS(pntr_tcl_eval(tcl, "scale 64 8; assert pixel 1 0 red; assert pixel 2 0 black; size"), true);
        STREQUALS(pntr_tcl_error(tcl), "64 8");

        // Smooth blends neighboring pixels.
        EQUALS(pntr_tcl_eval(tcl, "clear black; fillrect 0 0 32 8 white; scale 128 8 smooth; assert pixel 62 0 white; assert pixel 63 0 #808080 2; assert pixel 64 0 black; size"), true);
        STREQUALS(pntr_tcl_error(tcl), "128 8");
        EQUALS(pntr_tcl_eval(tcl, "scale 0.5 smooth; size"), true);
        STREQUALS(pntr_tcl_error(tcl), "64 4");
        EQUALS(tcl->image, image);

        EQUALS(pntr_tcl_eval(tcl, "scale"), false);
        STREQUALS(pntr_tcl_error(tcl), "wrong # args: should be \"scale factor ?smooth?, or scale width height ?smooth?\"");
        EQUALS(pntr_tcl_eval(tcl, "scale smooth"), false);
        STREQUALS(pntr_tcl_error(tcl), "expected floating-point number but got \"smooth\"");
        EQUALS(pntr_tcl_eval(tcl, "scale 0"), false);
        STREQUALS(pntr_tcl_error(tcl), "the scaled width and height must be from 1 to 1024");
        EQUALS(pntr_tcl_eval(tcl, "scale 0.01"), false);
        STREQUALS(pntr_tcl_error(tcl), "the scaled width and height must be from 1 to 1024");
        EQUALS(pntr_tcl_eval(tcl, "scale 100000"), false);
        STREQUALS(pntr_tcl_error(tcl), "the scaled width and height must be from 1 to 1024");
        EQUALS(pntr_tcl_eval(tcl, "scale 0 4"), false);
        STREQUALS(pntr_tcl_error(tcl), "width and height must be positive");
        EQUALS(pntr_tcl_eval(tcl, "scale 4 x"), false);
        STREQUALS(pntr_tcl_error(tcl), "expected integer but got \"x\"");
        EQUALS(pntr_tcl_eval(tcl, "size"), true);
        STREQUALS(pntr_tcl_error(tcl), "64 4");

        // Scaling down smoothly averages every pixel, so thin lines aren't skipped.
        EQUALS(pntr_tcl_eval(tcl, "size 64 8; clear black; fillrect 1 0 1 8 white; scale 0.25 smooth; assert pixel 0 0 #404040 1; assert pixel 1 0 black; size"), true);
        STREQUALS(pntr_tcl_error(tcl), "16 2");
        test_unload(tcl);
    });

    IT("crop", {
        pntr_tcl* tcl = test_tcl();
        pntr_image* image = tcl->image;
        EQUALS(pntr_tcl_eval(tcl, "pixel 5 3 red; pixel 14 6 blue; crop 5 3 10 4; assert pixel 0 0 red; assert pixel 9 3 blue; size"), true);
        STREQUALS(pntr_tcl_error(tcl), "10 4");
        EQUALS(tcl->image, image);
        EQUALS(pntr_tcl_eval(tcl, "crop 0 0 11 4"), false);
        STREQUALS(pntr_tcl_error(tcl), "0 0 11 4 is outside of the 10x4 image");
        EQUALS(pntr_tcl_eval(tcl, "crop -1 0 2 2"), false);
        STREQUALS(pntr_tcl_error(tcl), "-1 0 2 2 is outside of the 10x4 image");
        EQUALS(pntr_tcl_eval(tcl, "crop 0 0 0 2"), false);
        STREQUALS(pntr_tcl_error(tcl), "width and height must be positive");
        EQUALS(pntr_tcl_eval(tcl, "crop 0 0 2"), false);
        STREQUALS(pntr_tcl_error(tcl), "wrong # args: should be \"crop x y width height\"");
        EQUALS(pntr_tcl_eval(tcl, "crop 0 0 10 4; size"), true);
        STREQUALS(pntr_tcl_error(tcl), "10 4");
        test_unload(tcl);
    });

    IT("assert", {
        pntr_tcl* tcl = test_tcl();
        EQUALS(pntr_tcl_eval(tcl, "pixel 2 3 #ff0000; assert pixel 2 3 #ff0000; assert pixel 2 3 #fe0101 1; assert {1 + 1 == 2}"), true);
        EQUALS(pntr_tcl_eval(tcl, "pixel 2 3"), true);
        STREQUALS(pntr_tcl_error(tcl), "#ff0000ff");
        EQUALS(pntr_tcl_eval(tcl, "pixel 0 0"), true);
        STREQUALS(pntr_tcl_error(tcl), "#000000ff");
        EQUALS(pntr_tcl_eval(tcl, "pixel 999 999"), false);
        STREQUALS(pntr_tcl_error(tcl), "999 999 is outside of the 32x16 image");
        EQUALS(pntr_tcl_eval(tcl, "pixel -1 0"), false);
        STREQUALS(pntr_tcl_error(tcl), "-1 0 is outside of the 32x16 image");
        EQUALS(pntr_tcl_eval(tcl, "pixel 31 15"), true);
        EQUALS(pntr_tcl_eval(tcl, "pixel 999 999 red; pixel -1 -1 red"), true);
        EQUALS(pntr_tcl_eval(tcl, "assert pixel 2 3 white"), false);
        STREQUALS(pntr_tcl_error(tcl), "pixel 2 3 is #ff0000ff, not white");
        EQUALS(pntr_tcl_eval(tcl, "assert pixel 40 3 white"), false);
        STREQUALS(pntr_tcl_error(tcl), "40 3 is outside of the 32x16 image");
        EQUALS(pntr_tcl_eval(tcl, "assert pixel 2 3 white 255"), true);
        EQUALS(pntr_tcl_eval(tcl, "assert pixel 2 3 #ff0000 -1"), false);
        STREQUALS(pntr_tcl_error(tcl), "tolerance must be from 0 to 255 but got \"-1\"");
        EQUALS(pntr_tcl_eval(tcl, "assert pixel 2 3 #ff0000 256"), false);
        STREQUALS(pntr_tcl_error(tcl), "tolerance must be from 0 to 255 but got \"256\"");
        EQUALS(pntr_tcl_eval(tcl, "assert {[size] eq \"1 2\"}"), false);
        STREQUALS(pntr_tcl_error(tcl), "assertion failed: [size] eq \"1 2\"");
        EQUALS(pntr_tcl_eval(tcl, "assert {0} {should be true}"), false);
        STREQUALS(pntr_tcl_error(tcl), "should be true");
        test_unload(tcl);
    });

    IT("filter", {
        pntr_tcl* tcl = test_tcl();
        pntr_image* image = tcl->image;
        EQUALS(pntr_tcl_eval(tcl, "clear black; pixel 1 0 white; filter invert; assert pixel 0 0 white; assert pixel 1 0 black"), true);
        EQUALS(pntr_tcl_eval(tcl, "clear red; filter grayscale; assert pixel 0 0 #636363"), true);
        EQUALS(pntr_tcl_eval(tcl, "clear white; pixel 1 0 black; filter tint blue; assert pixel 0 0 blue; assert pixel 1 0 black"), true);
        EQUALS(pntr_tcl_eval(tcl, "clear black; pixel 1 0 red; filter replace red green; assert pixel 1 0 green; assert pixel 0 0 black"), true);
        EQUALS(pntr_tcl_eval(tcl, "clear #808080; filter brightness 0.5; assert pixel 0 0 #bfbfbf; filter brightness -1; assert pixel 0 0 black"), true);
        EQUALS(pntr_tcl_eval(tcl, "clear #c0c0c0; filter contrast 0.5; assert pixel 0 0 white"), true);
        EQUALS(pntr_tcl_eval(tcl, "clear white; filter fade -0.5; assert pixel 0 0 #ffffff7f"), true);
        EQUALS(tcl->image, image);

        EQUALS(pntr_tcl_eval(tcl, "filter blur"), false);
        STREQUALS(pntr_tcl_error(tcl), "bad filter \"blur\": must be grayscale, invert, tint, brightness, contrast, fade, or replace");
        EQUALS(pntr_tcl_eval(tcl, "filter brightness 2"), false);
        STREQUALS(pntr_tcl_error(tcl), "amount must be from -1 to 1");
        EQUALS(pntr_tcl_eval(tcl, "filter brightness"), false);
        STREQUALS(pntr_tcl_error(tcl), "wrong # args: should be \"filter grayscale|invert, filter tint color, filter brightness|contrast|fade amount, or filter replace color with\"");
        EQUALS(pntr_tcl_eval(tcl, "filter invert now"), false);
        EQUALS(pntr_tcl_eval(tcl, "filter replace red"), false);
        EQUALS(pntr_tcl_eval(tcl, "filter tint nope"), false);
        STREQUALS(pntr_tcl_error(tcl), "expected a color like red or #ff0000 but got \"nope\"");
        test_unload(tcl);
    });

    IT("clip", {
        pntr_tcl* tcl = test_tcl();
        EQUALS(pntr_tcl_eval(tcl, "clip"), true);
        STREQUALS(pntr_tcl_error(tcl), "0 0 32 16");

        // Drawing stays inside the clip, while clear still fills the whole image.
        EQUALS(pntr_tcl_eval(tcl, "clip 2 2 4 4"), true);
        STREQUALS(pntr_tcl_error(tcl), "2 2 4 4");
        EQUALS(pntr_tcl_eval(tcl, "clear black; fillrect 0 0 32 16 blue; assert pixel 2 2 blue; assert pixel 5 5 blue; assert pixel 1 1 black; assert pixel 6 6 black"), true);
        EQUALS(pntr_tcl_eval(tcl, "clear red; assert pixel 0 0 red"), true);

        // It's kept within the image, and none clears it.
        EQUALS(pntr_tcl_eval(tcl, "clip -5 -5 100 100"), true);
        STREQUALS(pntr_tcl_error(tcl), "0 0 32 16");
        EQUALS(pntr_tcl_eval(tcl, "clip 1 1 2 2; clip none"), true);
        STREQUALS(pntr_tcl_error(tcl), "0 0 32 16");
        EQUALS(pntr_tcl_eval(tcl, "clip 1 1 2 2; crop 0 0 8 8; clip"), true);
        STREQUALS(pntr_tcl_error(tcl), "0 0 8 8");

        EQUALS(pntr_tcl_eval(tcl, "clip 1 1 2"), false);
        STREQUALS(pntr_tcl_error(tcl), "wrong # args: should be \"clip ?x y width height?, or clip none\"");
        EQUALS(pntr_tcl_eval(tcl, "clip 0 0 -1 2"), false);
        STREQUALS(pntr_tcl_error(tcl), "width and height must be positive");
        EQUALS(pntr_tcl_eval(tcl, "clip 0 0 2 0"), false);
        STREQUALS(pntr_tcl_error(tcl), "width and height must be positive");

        // One that's outside fails, keeping the clip from before.
        EQUALS(pntr_tcl_eval(tcl, "size 16 8; clip 1 1 2 2; clip 16 0 4 4"), false);
        STREQUALS(pntr_tcl_error(tcl), "16 0 4 4 is outside of the 16x8 image");
        EQUALS(pntr_tcl_eval(tcl, "clip 0 -4 4 4"), false);
        STREQUALS(pntr_tcl_error(tcl), "0 -4 4 4 is outside of the 16x8 image");
        EQUALS(pntr_tcl_eval(tcl, "clip"), true);
        STREQUALS(pntr_tcl_error(tcl), "1 1 2 2");
        EQUALS(pntr_tcl_eval(tcl, "clip 15 7 10 10"), true);
        STREQUALS(pntr_tcl_error(tcl), "15 7 1 1");

        // filter stays inside the clip, while flip doesn't.
        EQUALS(pntr_tcl_eval(tcl, "clip none; clear white; clip 1 1 2 2; filter invert; assert pixel 0 0 white; assert pixel 1 1 black"), true);
        EQUALS(pntr_tcl_eval(tcl, "filter replace black red; filter tint blue; assert pixel 0 0 white; flip; assert pixel 1 1 white; assert {[pixel 14 1] ne [pixel 0 0]}"), true);
        EQUALS(pntr_tcl_eval(tcl, "clip all"), false);

        // Images, text and thick lines stay inside too.
        EQUALS(pntr_tcl_eval(tcl, "clip none; size 8 8; clear red; screenshot pntr_tcl_test_clip.png; clear black; clip 2 2 4 4"), true);
        EQUALS(pntr_tcl_eval(tcl, "image pntr_tcl_test_clip.png 0 0; assert pixel 2 2 red; assert pixel 5 5 red; assert pixel 1 2 black; assert pixel 6 5 black"), true);
        EQUALS(pntr_tcl_eval(tcl, "line 0 4 8 4 white 7; text 0 0 white WW; assert pixel 1 4 black; assert pixel 6 4 black; assert pixel 4 1 black; assert pixel 4 6 black; assert pixel 4 4 white"), true);
        test_unload(tcl);
    });

    IT("screenshot, assert image, ignore", {
        pntr_tcl* tcl = test_tcl();
        EQUALS(pntr_tcl_eval(tcl, "pixel 0 0 red; screenshot pntr_tcl_test.png; screenshot pntr_tcl_test_2x.png 2; assert image pntr_tcl_test.png"), true);
        pntr_image* scaled = pntr_load_image("pntr_tcl_test_2x.png");
        NEQUALS(scaled, NULL);
        EQUALS(scaled->width, 64);
        pntr_unload_image(scaled);

        // An extension that can't be saved is refused, rather than saving a PNG in it.
        EQUALS(pntr_tcl_eval(tcl, "screenshot pntr_tcl_test.gif"), false);
        STREQUALS(pntr_tcl_error(tcl), "can't save \"pntr_tcl_test.gif\", use .png, .jpg or .bmp");
        EQUALS(pntr_tcl_eval(tcl, "screenshot missing.dir/pntr_tcl_test.gif"), false);
        STREQUALS(pntr_tcl_error(tcl), "can't save \"missing.dir/pntr_tcl_test.gif\", use .png, .jpg or .bmp");

        // A dot in the directory's name isn't an extension.
        EQUALS(pntr_tcl_eval(tcl, "screenshot missing.dir/pntr_tcl_test"), false);
        STREQUALS(pntr_tcl_error(tcl), "couldn't save \"missing.dir/pntr_tcl_test\"");
        EQUALS(pntr_tcl_eval(tcl, "assert image pntr_tcl_test.png 0 pntr_tcl_test_diff.gif"), false);

        // Two pixels differ, and the diff shows them.
        EQUALS(pntr_tcl_eval(tcl, "pixel 0 0 blue; pixel 1 0 white; assert image pntr_tcl_test.png 0 pntr_tcl_test_diff.png"), false);
        STREQUALS(pntr_tcl_error(tcl), "2 pixels differ from \"pntr_tcl_test.png\"");
        pntr_image* diff = pntr_load_image("pntr_tcl_test_diff.png");
        NEQUALS(diff, NULL);
        EQUALS(pntr_image_get_color(diff, 1, 0).value, PNTR_MAGENTA.value);
        pntr_unload_image(diff);
        remove("pntr_tcl_test_diff.png");

        // A size mismatch still saves a diff covering both images.
        EQUALS(pntr_tcl_eval(tcl, "size 4 20; clear black; pixel 1 1 white; assert image pntr_tcl_test.png"), false);
        STREQUALS(pntr_tcl_error(tcl), "\"pntr_tcl_test.png\" is 32x16, not 4x20");
        diff = pntr_load_image("pntr_tcl_test_diff.png");
        EQUALS(diff, NULL);
        EQUALS(pntr_tcl_eval(tcl, "assert image pntr_tcl_test.png 0 pntr_tcl_test_diff.png"), false);
        STREQUALS(pntr_tcl_error(tcl), "\"pntr_tcl_test.png\" is 32x16, not 4x20");
        diff = pntr_load_image("pntr_tcl_test_diff.png");
        NEQUALS(diff, NULL);
        EQUALS(diff->width, 32);
        EQUALS(diff->height, 20);
        EQUALS(pntr_image_get_color(diff, 0, 0).value, PNTR_MAGENTA.value);
        EQUALS(pntr_image_get_color(diff, 2, 2).value, PNTR_BLACK.value);
        EQUALS(pntr_image_get_color(diff, 1, 1).value, PNTR_MAGENTA.value);
        EQUALS(pntr_image_get_color(diff, 10, 2).value, PNTR_MAGENTA.value);
        EQUALS(pntr_image_get_color(diff, 2, 18).value, PNTR_MAGENTA.value);
        pntr_unload_image(diff);
        EQUALS(pntr_tcl_eval(tcl, "ignore 10 0 1 1; assert image pntr_tcl_test.png 0 pntr_tcl_test_diff.png; ignore none"), false);
        diff = pntr_load_image("pntr_tcl_test_diff.png");
        NEQUALS(diff, NULL);
        EQUALS(pntr_image_get_color(diff, 10, 0).value, pntr_new_color(0, 0, 96, 255).value);
        pntr_unload_image(diff);
        remove("pntr_tcl_test_diff.png");
        EQUALS(pntr_tcl_eval(tcl, "size 32 16; clear black; pixel 0 0 blue; pixel 1 0 white"), true);

        // Ignored areas don't count.
        EQUALS(pntr_tcl_eval(tcl, "ignore 0 0 2 1; assert image pntr_tcl_test.png; ignore none"), true);
        EQUALS(tcl->ignoredCount, 0);
        EQUALS(pntr_tcl_eval(tcl, "ignore 0 0 0 1"), false);
        STREQUALS(pntr_tcl_error(tcl), "width and height must be positive");
        EQUALS(pntr_tcl_eval(tcl, "ignore 0 0 2 -1"), false);
        STREQUALS(pntr_tcl_error(tcl), "width and height must be positive");
        EQUALS(tcl->ignoredCount, 0);
        EQUALS(pntr_tcl_eval(tcl, "assert image pntr_tcl_test.png -1"), false);
        STREQUALS(pntr_tcl_error(tcl), "tolerance must be from 0 to 255 but got \"-1\"");
        EQUALS(pntr_tcl_eval(tcl, "assert image pntr_tcl_test.png 256"), false);
        STREQUALS(pntr_tcl_error(tcl), "tolerance must be from 0 to 255 but got \"256\"");
        EQUALS(pntr_tcl_eval(tcl, "assert image pntr_tcl_test_missing.png"), false);
        STREQUALS(pntr_tcl_error(tcl), "couldn't load \"pntr_tcl_test_missing.png\"");

        // With update, the image is saved as the reference instead.
        tcl->update = true;
        EQUALS(pntr_tcl_eval(tcl, "assert image pntr_tcl_test.png"), true);
        tcl->update = false;
        EQUALS(pntr_tcl_eval(tcl, "assert image pntr_tcl_test.png"), true);
        test_unload(tcl);
        remove("pntr_tcl_test.png");
        remove("pntr_tcl_test_2x.png");
        remove("pntr_tcl_test_diff.png");
    });

    IT("ascii", {
        pntr_tcl* tcl = test_tcl();
        EQUALS(pntr_tcl_eval(tcl, "clear white; fillrect 0 0 16 16 black; ascii 8"), true);
        STREQUALS(pntr_tcl_error(tcl), "    $$$$\n    $$$$");
        test_unload(tcl);
    });

    IT("pntr_tcl_eval_file(), source", {
        pntr_tcl* tcl = test_tcl();
        EQUALS(pntr_tcl_eval_file(tcl, "resources/script.tcl"), false);
        STREQUALS(pntr_tcl_error(tcl), "resources/script.tcl:6: invalid command name \"nope\"");
        EQUALS(pntr_image_get_color(tcl->image, 1, 1).value, PNTR_RED.value);
        EQUALS(tcl->fileName, NULL);

        // An error in a sourced file says where it is in that file.
        EQUALS(pntr_tcl_eval_file(tcl, "resources/script_sources_error.tcl"), false);
        STREQUALS(pntr_tcl_error(tcl), "resources/script_error.tcl:3: invalid command name \"nope\"");
        EQUALS(pntr_tcl_eval(tcl, "catch {source resources/script_error.tcl} message; set message"), true);
        STREQUALS(pntr_tcl_error(tcl), "invalid command name \"nope\"");
        EQUALS(pntr_tcl_eval(tcl, "source resources/script_error.tcl"), false);
        STREQUALS(pntr_tcl_error(tcl), "resources/script_error.tcl:3: invalid command name \"nope\"");
        EQUALS(pntr_tcl_eval(tcl, "set a 1\nnope"), false);
        STREQUALS(pntr_tcl_error(tcl), "line 2: invalid command name \"nope\"");

        // So does an error in a procedure that a sourced file defined, wherever it's called from.
        EQUALS(pntr_tcl_eval_named(tcl, "source resources/script_proc.tcl\n\nfails", "main.tcl"), false);
        STREQUALS(pntr_tcl_error(tcl), "resources/script_proc.tcl:4: invalid command name \"nope\"");
        EQUALS(pntr_tcl_eval(tcl, "fails"), false);
        STREQUALS(pntr_tcl_error(tcl), "resources/script_proc.tcl:4: invalid command name \"nope\"");

        EQUALS(pntr_tcl_eval_file(tcl, "resources/missing.tcl"), false);
        STREQUALS(pntr_tcl_error(tcl), "couldn't read file \"resources/missing.tcl\"");
        test_unload(tcl);
    });

    IT("pntr_tcl_eval_named()", {
        pntr_tcl* tcl = test_tcl();
        EQUALS(pntr_tcl_eval_named(NULL, "clear red", "sandbox.tcl"), false);
        EQUALS(pntr_tcl_eval_named(tcl, NULL, "sandbox.tcl"), false);

        // Errors say where they are in the script, by its name, even on its first line.
        EQUALS(pntr_tcl_eval_named(tcl, "nope", "sandbox.tcl"), false);
        STREQUALS(pntr_tcl_error(tcl), "sandbox.tcl:1: invalid command name \"nope\"");
        EQUALS(pntr_tcl_eval_named(tcl, "set a 1\n\nnope", "sandbox.tcl"), false);
        STREQUALS(pntr_tcl_error(tcl), "sandbox.tcl:3: invalid command name \"nope\"");
        EQUALS(tcl->fileName, NULL);
        EQUALS(pntr_tcl_eval_named(tcl, "set x [expr {6 * 7}]", "sandbox.tcl"), true);
        STREQUALS(pntr_tcl_error(tcl), "42");

        // Sources are relative to the script's directory, and their errors say where they are in them.
        EQUALS(pntr_tcl_eval_named(tcl, "clear black\nsource script_included.tcl", "resources/sandbox.tcl"), true);
        EQUALS(pntr_image_get_color(tcl->image, 1, 1).value, PNTR_RED.value);
        EQUALS(pntr_tcl_eval_named(tcl, "set a 1\nsource script_error.tcl", "resources/sandbox.tcl"), false);
        STREQUALS(pntr_tcl_error(tcl), "resources/script_error.tcl:3: invalid command name \"nope\"");
        EQUALS(pntr_tcl_eval_named(tcl, "source missing.tcl", "resources/sandbox.tcl"), false);
        STREQUALS(pntr_tcl_error(tcl), "resources/sandbox.tcl:1: couldn't read file \"resources/missing.tcl\"");
        EQUALS(tcl->fileName, NULL);

        // Without a name, it's like pntr_tcl_eval().
        EQUALS(pntr_tcl_eval_named(tcl, "nope", NULL), false);
        STREQUALS(pntr_tcl_error(tcl), "invalid command name \"nope\"");
        EQUALS(pntr_tcl_eval_named(tcl, "set a 1\nnope", NULL), false);
        STREQUALS(pntr_tcl_error(tcl), "line 2: invalid command name \"nope\"");
        EQUALS(pntr_tcl_eval_named(tcl, "source resources/script_included.tcl", NULL), true);
        test_unload(tcl);
    });

    IT("files relative to the script", {
        pntr_tcl* tcl = test_tcl();
        EQUALS(pntr_tcl_eval_file(tcl, "resources/relative/script_relative.tcl"), true);
        pntr_image* saved = pntr_load_image("resources/relative/script_relative.png");
        NEQUALS(saved, NULL);
        pntr_unload_image(saved);
        pntr_image* diff = pntr_load_image("resources/relative/script_relative_diff.png");
        NEQUALS(diff, NULL);
        pntr_unload_image(diff);

        // Outside of a script file, they're relative to the current directory.
        EQUALS(pntr_tcl_eval(tcl, "image resources/font.png 0 0; assert image script_relative.png"), false);
        STREQUALS(pntr_tcl_error(tcl), "couldn't load \"script_relative.png\"");
        remove("resources/relative/script_relative.png");
        remove("resources/relative/script_relative_diff.png");
        test_unload(tcl);
    });

    IT("the application's own commands", {
        pntr_tcl* tcl = test_tcl();
        EQUALS(TCL_CreateCommand(tcl->tcl, "width", test_width, NULL, NULL), TCL_OK);
        EQUALS(pntr_tcl_eval(tcl, "expr {[width] * 2}"), true);
        STREQUALS(pntr_tcl_error(tcl), "64");
        test_unload(tcl);
    });

    IT("pntr_tcl::resized", {
        pntr_tcl* tcl = test_tcl();
        EQUALS(pntr_tcl_eval(tcl, "size 16 8"), true);
        STREQUALS(pntr_tcl_error(tcl), "16 8");
        tcl->resized = test_resized;
        test_resizes = 0;
        EQUALS(pntr_tcl_eval(tcl, "size 20 10"), true);
        EQUALS(test_resizes, 1);
        EQUALS(test_resized_width, 20);
        EQUALS(pntr_tcl_eval(tcl, "scale 2"), true);
        EQUALS(test_resized_width, 40);
        EQUALS(pntr_tcl_eval(tcl, "rotate 90"), true);
        EQUALS(test_resized_width, 20);
        EQUALS(pntr_tcl_eval(tcl, "crop 0 0 5 5"), true);
        EQUALS(test_resized_width, 5);
        EQUALS(test_resizes, 4);

        // Not when nothing is resized.
        EQUALS(pntr_tcl_eval(tcl, "size; flip; clear red"), true);
        EQUALS(pntr_tcl_eval(tcl, "size 0 1"), false);
        EQUALS(pntr_tcl_eval(tcl, "crop 0 0 50 50"), false);
        EQUALS(test_resizes, 4);
        test_unload(tcl);
    });

    IT("pntr_tcl_eval_stdin()", {
        pntr_tcl* tcl = test_tcl();
        EQUALS(TCL_CreateCommand(tcl->tcl, "exit", test_exit, NULL, NULL), TCL_OK);
        test_input = "size\nproc f {} {\n  nope\n}\nset x a\\nb\\\\c\r\nreturn 5";
        test_replies[0] = '\0';
        EQUALS(pntr_tcl_eval_stdin(tcl), true);
        STREQUALS(test_replies, "32 16\n\na\\nb\\\\c\n5\n");

        // Errors don't stop it, while TCL_Stop() does, without replying.
        test_input = "\n\nf\nnope\n";
        test_replies[0] = '\0';
        EQUALS(pntr_tcl_eval_stdin(tcl), false);
        STREQUALS(test_replies, "\n\nerror: stdin:3: invalid command name \"nope\"\nerror: stdin:4: invalid command name \"nope\"\n");
        test_input = "exit\nnope\n";
        test_replies[0] = '\0';
        EQUALS(pntr_tcl_eval_stdin(tcl), true);
        STREQUALS(test_replies, "");

        // Nothing to read, and no interpreter.
        test_input = "";
        EQUALS(pntr_tcl_eval_stdin(tcl), true);
        EQUALS(pntr_tcl_eval_stdin(NULL), false);
        test_unload(tcl);
    });

    IT("pntr_tcl_path()", {
        pntr_tcl* tcl = test_tcl();
        char* path = pntr_tcl_path(tcl, "a.png");
        STREQUALS(path, "a.png");
        pntr_unload_memory(path);
        tcl->fileName = "scripts/face.tcl";
        path = pntr_tcl_path(tcl, "a.png");
        STREQUALS(path, "scripts/a.png");
        pntr_unload_memory(path);
        path = pntr_tcl_path(tcl, "/tmp/a.png");
        STREQUALS(path, "/tmp/a.png");
        pntr_unload_memory(path);
        tcl->fileName = NULL;
        EQUALS(pntr_tcl_path(tcl, NULL), NULL);
        EQUALS(pntr_tcl_path(NULL, "a.png"), NULL);
        test_unload(tcl);
    });

    IT("pntr_tcl_has_extension()", {
        EQUALS(pntr_tcl_has_extension("steps.tcl", ".tcl"), true);
        EQUALS(pntr_tcl_has_extension("STEPS.TCL", ".tcl"), true);
        EQUALS(pntr_tcl_has_extension("steps.tcl", ".TCL"), true);
        EQUALS(pntr_tcl_has_extension(".tcl", ".tcl"), true);
        EQUALS(pntr_tcl_has_extension("steps.tcl.txt", ".tcl"), false);
        EQUALS(pntr_tcl_has_extension("stepstcl", ".tcl"), false);
        EQUALS(pntr_tcl_has_extension("tcl", ".tcl"), false);
        EQUALS(pntr_tcl_has_extension("", ".tcl"), false);
        EQUALS(pntr_tcl_has_extension(NULL, ".tcl"), false);
        EQUALS(pntr_tcl_has_extension("steps.tcl", NULL), false);
    });

    IT("pntr_tcl_call()", {
        pntr_tcl* tcl = test_tcl();
        const char* args[2];

        // The words aren't parsed, and the result is kept.
        EQUALS(pntr_tcl_eval(tcl, "proc greet {name} { return \"hello $name\" }"), true);
        args[0] = "greet";
        args[1] = "$two [words]";
        EQUALS(pntr_tcl_call(tcl, 2, args), true);
        STREQUALS(pntr_tcl_error(tcl), "hello $two [words]");

        // An error says where it is in the file that the procedure is from, however long it is.
        EQUALS(pntr_tcl_eval_file(tcl, "resources/script_proc.tcl"), true);
        args[0] = "fails";
        EQUALS(pntr_tcl_call(tcl, 1, args), false);
        STREQUALS(pntr_tcl_error(tcl), "resources/script_proc.tcl:4: invalid command name \"nope\"");
        EQUALS(pntr_tcl_eval_named(tcl, "proc long {} { error [string repeat x 2000] }", "long.tcl"), true);
        args[0] = "long";
        EQUALS(pntr_tcl_call(tcl, 1, args), false);
        EQUALS(strlen(pntr_tcl_error(tcl)), strlen("long.tcl:1: ") + 2000);

        // One that isn't in a procedure has no place.
        args[0] = "nope";
        EQUALS(pntr_tcl_call(tcl, 1, args), false);
        STREQUALS(pntr_tcl_error(tcl), "invalid command name \"nope\"");

        // Stopping isn't a failure.
        EQUALS(TCL_CreateCommand(tcl->tcl, "exit", test_exit, NULL, NULL), TCL_OK);
        EQUALS(pntr_tcl_eval(tcl, "proc stops {} { exit; nope }"), true);
        args[0] = "stops";
        EQUALS(pntr_tcl_call(tcl, 1, args), true);
        STREQUALS(pntr_tcl_error(tcl), "");

        EQUALS(pntr_tcl_call(NULL, 1, args), false);
        EQUALS(pntr_tcl_call(tcl, 0, args), false);
        EQUALS(pntr_tcl_call(tcl, 1, NULL), false);
        test_unload(tcl);
    });

    IT("pntr_tcl_set_args()", {
        pntr_tcl* tcl = test_tcl();
        const char* args[2];
        args[0] = "two words";
        args[1] = "gold";
        EQUALS(pntr_tcl_set_args(tcl, "face.tcl", 2, args), true);
        EQUALS(pntr_tcl_eval(tcl, "list $argv0 $argc [lindex $argv 0] [lindex $argv 1]"), true);
        STREQUALS(pntr_tcl_error(tcl), "face.tcl 2 {two words} gold");
        EQUALS(pntr_tcl_set_args(tcl, "face.tcl", 0, NULL), true);
        EQUALS(pntr_tcl_eval(tcl, "list $argc $argv"), true);
        STREQUALS(pntr_tcl_error(tcl), "0 {}");
        EQUALS(pntr_tcl_set_args(tcl, NULL, 0, NULL), false);
        EQUALS(pntr_tcl_set_args(tcl, "face.tcl", 1, NULL), false);
        EQUALS(pntr_tcl_set_args(NULL, "face.tcl", 0, NULL), false);
        test_unload(tcl);
    });

    IT("a command that returns TCL_Stop()", {
        pntr_tcl* tcl = test_tcl();
        EQUALS(TCL_CreateCommand(tcl->tcl, "exit", test_exit, NULL, NULL), TCL_OK);
        EQUALS(pntr_tcl_eval(tcl, "set a 1; catch {exit}; set a 2"), true);
        STREQUALS(pntr_tcl_error(tcl), "");
        EQUALS(pntr_tcl_eval(tcl, "set a"), true);
        STREQUALS(pntr_tcl_error(tcl), "1");
        EQUALS(pntr_tcl_eval_named(tcl, "set b 1\nexit\nnope", "sandbox.tcl"), true);
        STREQUALS(pntr_tcl_error(tcl), "");
        EQUALS(pntr_tcl_eval_file(tcl, "resources/script_exit.tcl"), true);
        STREQUALS(pntr_tcl_error(tcl), "");
        EQUALS(pntr_tcl_eval(tcl, "set stopped"), true);
        STREQUALS(pntr_tcl_error(tcl), "1");

        // It stops the script that sourced it too.
        EQUALS(pntr_tcl_eval(tcl, "source resources/script_exit.tcl\nset after 1"), true);
        STREQUALS(pntr_tcl_error(tcl), "");
        EQUALS(pntr_tcl_eval(tcl, "info exists after"), true);
        STREQUALS(pntr_tcl_error(tcl), "0");

        // Running again works as before.
        EQUALS(pntr_tcl_eval(tcl, "nope"), false);
        STREQUALS(pntr_tcl_error(tcl), "invalid command name \"nope\"");
        test_unload(tcl);
    });

    IT("puts, through PNTR_TCL_PUTS", {
        pntr_tcl* tcl = pntr_load_tcl(pntr_gen_image_color(32, 16, PNTR_BLACK));
        EQUALS(pntr_tcl_eval(tcl, "lassign [size] w h; puts -nonewline [format \"%dx%d\" $w $h]; puts !"), true);
        STREQUALS(test_output, "32x16!\n");
        EQUALS(pntr_tcl_eval(tcl, "puts -nonewline stderr oops; puts stdout ."), true);
        STREQUALS(test_output, "32x16!\n!oops.\n");
        test_unload(tcl);
    });

    IT("MicroTCL's memory, through PNTR_MALLOC", {
        pntr_tcl* tcl = test_tcl();
        int before = test_allocations;
        EQUALS(TCL_Eval(tcl->tcl, "set s [string repeat abc 100]; string length $s"), TCL_OK);
        STREQUALS(TCL_GetResult(tcl->tcl), "300");
        EQUALS((test_allocations > before), true);
        test_unload(tcl);
    });

    IT("pntr_tcl_get_color(), pntr_tcl_get_int()", {
        pntr_tcl* tcl = test_tcl();
        pntr_color color;
        int value = 0;
        EQUALS(pntr_tcl_get_color(tcl->tcl, "#ff000080", &color), TCL_OK);
        EQUALS(color.value, pntr_new_color(255, 0, 0, 128).value);
        EQUALS(pntr_tcl_get_color(tcl->tcl, "skyblue", &color), TCL_OK);
        EQUALS(color.value, PNTR_SKYBLUE.value);
        EQUALS(pntr_tcl_get_int(tcl->tcl, "-12", &value), TCL_OK);
        EQUALS(value, -12);
        EQUALS(pntr_tcl_get_int(tcl->tcl, "5000000000", &value), TCL_ERROR);
        EQUALS(pntr_tcl_get_int(tcl->tcl, "1000000", &value), TCL_OK);
        EQUALS(pntr_tcl_get_int(tcl->tcl, "1000001", &value), TCL_ERROR);
        STREQUALS(TCL_GetResult(tcl->tcl), "expected integer from -1000000 to 1000000 but got \"1000001\"");

        // Short hex, and pntr's other names.
        EQUALS(pntr_tcl_get_color(tcl->tcl, "#f00", &color), TCL_OK);
        EQUALS(color.value, pntr_new_color(255, 0, 0, 255).value);
        EQUALS(pntr_tcl_get_color(tcl->tcl, "#0f08", &color), TCL_OK);
        EQUALS(color.value, pntr_new_color(0, 255, 0, 136).value);
        EQUALS(pntr_tcl_get_color(tcl->tcl, "darkpurple", &color), TCL_OK);
        EQUALS(color.value, PNTR_DARKPURPLE.value);
        EQUALS(pntr_tcl_get_color(tcl->tcl, "#f0", &color), TCL_ERROR);
        EQUALS(pntr_tcl_get_color(tcl->tcl, "#ggg", &color), TCL_ERROR);
        test_unload(tcl);
    });

    IT("pntr_tcl_is_complete()", {
        EQUALS(pntr_tcl_is_complete("clear red"), true);
        EQUALS(pntr_tcl_is_complete("proc f {} {\n"), false);
        EQUALS(pntr_tcl_is_complete("proc f {} {\n}\n"), true);
        EQUALS(pntr_tcl_is_complete("puts [size"), false);
        EQUALS(pntr_tcl_is_complete("puts \"a"), false);
        EQUALS(pntr_tcl_is_complete("clear \\"), false);
        EQUALS(pntr_tcl_is_complete("puts {\\}}"), true);
        EQUALS(pntr_tcl_is_complete(NULL), false);

        // Brackets nested too deeply are left for the evaluation to report, rather than using up the stack.
        static char deep[200001];
        memset(deep, '[', sizeof(deep) - 1);
        EQUALS(pntr_tcl_is_complete(deep), true);
    });

    IT("limits, so drawing stays fast", {
        pntr_tcl* tcl = test_tcl();
        EQUALS(pntr_tcl_eval(tcl, "line 0 0 5 5 red 65"), false);
        STREQUALS(pntr_tcl_error(tcl), "thickness must be from 1 to 64 but got \"65\"");
        EQUALS(pntr_tcl_eval(tcl, "polyline red 0 0 0 5 5"), false);
        STREQUALS(pntr_tcl_error(tcl), "thickness must be from 1 to 64 but got \"0\"");
        EQUALS(pntr_tcl_eval(tcl, "ellipse 5 5 30001 5 red"), false);
        STREQUALS(pntr_tcl_error(tcl), "an ellipse's radii must be from 0 to 30000");
        EQUALS(pntr_tcl_eval(tcl, "roundrect 0 0 10 10 30001 red"), false);
        STREQUALS(pntr_tcl_error(tcl), "radius must be from 0 to 30000");
        EQUALS(pntr_tcl_eval(tcl, "arc 5 5 -1 0 90 red"), false);
        STREQUALS(pntr_tcl_error(tcl), "radius must be from 0 to 1000000");
        EQUALS(pntr_tcl_eval(tcl, "circle 10 10 1000000 red; fillcircle 10 10 1000000 red; line -1000000 -1000000 1000000 1000000 red 64"), true);
        test_unload(tcl);
    });

    IT("PNTR_TCL_MAX_SIZE, checked before allocating", {
        pntr_tcl* tcl = test_tcl();
        EQUALS(pntr_tcl_eval(tcl, "size 1020 100; screenshot pntr_tcl_test_wide.png; size 1024 1024; size"), true);
        STREQUALS(pntr_tcl_error(tcl), "1024 1024");

        // Nothing as big as the image is allocated by the commands that fail.
        test_largest_allocation = 0;
        EQUALS(pntr_tcl_eval(tcl, "size 1025 10"), false);
        STREQUALS(pntr_tcl_error(tcl), "the size must be from 1x1 to 1024x1024, not 1025x10");
        EQUALS(pntr_tcl_eval(tcl, "size 10 1000000"), false);
        STREQUALS(pntr_tcl_error(tcl), "the size must be from 1x1 to 1024x1024, not 10x1000000");
        EQUALS(pntr_tcl_eval(tcl, "scale 1025 1024"), false);
        STREQUALS(pntr_tcl_error(tcl), "the size must be from 1x1 to 1024x1024, not 1025x1024");
        EQUALS(pntr_tcl_eval(tcl, "scale 1.01"), false);
        STREQUALS(pntr_tcl_error(tcl), "the scaled width and height must be from 1 to 1024");
        EQUALS(pntr_tcl_eval(tcl, "rotate 45"), false);
        STREQUALS(pntr_tcl_error(tcl), "the size must be from 1x1 to 1024x1024, not 1449x1449");
        EQUALS(pntr_tcl_eval(tcl, "rotate -1 smooth"), false);
        STREQUALS(pntr_tcl_error(tcl), "the size must be from 1x1 to 1024x1024, not 1042x1042");

        // A scaled screenshot and the options of image have the same limit.
        EQUALS(pntr_tcl_eval(tcl, "screenshot pntr_tcl_test_big.png 2"), false);
        STREQUALS(pntr_tcl_error(tcl), "the scaled width and height must be from 1 to 1024");
        EQUALS(pntr_tcl_eval(tcl, "screenshot pntr_tcl_test_big.png 1000000"), false);
        STREQUALS(pntr_tcl_error(tcl), "the scaled width and height must be from 1 to 1024");
        EQUALS(pntr_tcl_eval(tcl, "image pntr_tcl_test_wide.png 0 0 -scale 1.1"), false);
        STREQUALS(pntr_tcl_error(tcl), "the scaled width and height must be from 1 to 1024");
        EQUALS(pntr_tcl_eval(tcl, "image load pntr_tcl_test_wide.png -rotate 5.6"), false);
        STREQUALS(pntr_tcl_error(tcl), "the size must be from 1x1 to 1024x1024, not 1025x200");
        EQUALS((test_largest_allocation < (size_t)1024 * 1024), true);
        EQUALS(pntr_tcl_eval(tcl, "size"), true);
        STREQUALS(pntr_tcl_error(tcl), "1024 1024");

        // Right angles keep the size, and so do sizes and turns that fit.
        EQUALS(pntr_tcl_eval(tcl, "size 1024 512; rotate 90; rotate -270; rotate 180; size"), true);
        STREQUALS(pntr_tcl_error(tcl), "1024 512");
        EQUALS(pntr_tcl_eval(tcl, "size 600 600; rotate 45; size"), true);
        STREQUALS(pntr_tcl_error(tcl), "849 849");
        EQUALS(pntr_tcl_eval(tcl, "size 512 100; screenshot pntr_tcl_test_big.png 2; image size [image load pntr_tcl_test_big.png]"), true);
        STREQUALS(pntr_tcl_error(tcl), "1024 200");
        EQUALS(pntr_tcl_eval(tcl, "scale 1024 1024; size"), true);
        STREQUALS(pntr_tcl_error(tcl), "1024 1024");
        test_unload(tcl);
    });
})

int main(void) {
    UNIT_CREATE("pntr_tcl");
    UNIT_MODULE(pntr_tcl);
    return UNIT_RUN();
}
