// A project that links only pntr_tcl, which still gets what expr's math functions need.
#include <stdio.h>

#define PNTR_IMPLEMENTATION
#include "pntr.h"

#define PNTR_TCL_IMPLEMENTATION
#include "pntr_tcl.h"

int main(void) {
    pntr_tcl* tcl = pntr_load_tcl(pntr_gen_image_color(8, 8, PNTR_BLACK));
    bool passed = pntr_tcl_eval(tcl, "if {[expr {sqrt(16)}] != 4.0} { error \"sqrt(16) is not 4\" }");
    if (!passed) {
        printf("%s\n", pntr_tcl_error(tcl));
    }
    pntr_unload_image(tcl->image);
    pntr_unload_tcl(tcl);
    return passed ? 0 : 1;
}
