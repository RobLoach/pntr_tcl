/**
 * Runs the scripts with pntr_tcl_web, away from the page, so that it never freezes.
 *
 * Says { type: "ready", samples } once loaded, with the samples' names and scripts. Given
 * { script, width, height }, it runs the script and replies with
 * { type: "result", succeeded, error, output, width, height, pixels }.
 */
importScripts("pntr_tcl_web.js");

createPntrTclWeb().then((Module) => {
    const run = Module.cwrap("pntr_tcl_web_run", "number", ["string", "number", "number"]);

    const samples = Module.FS.readdir("/samples")
        .filter((name) => name.endsWith(".tcl"))
        .sort()
        .map((name) => ({ name, script: Module.FS.readFile("/samples/" + name, { encoding: "utf8" }) }));
    postMessage({ type: "ready", samples });

    onmessage = (event) => {
        const { script, width, height } = event.data;
        const succeeded = run(script, width, height) === 1;
        const w = Module._pntr_tcl_web_width();
        const h = Module._pntr_tcl_web_height();
        const pointer = Module._pntr_tcl_web_pixels();
        const pixels = pointer ? Module.HEAPU8.slice(pointer, pointer + w * h * 4) : new Uint8Array(0);
        postMessage({
            type: "result",
            succeeded,
            error: Module.UTF8ToString(Module._pntr_tcl_web_error()),
            output: Module.UTF8ToString(Module._pntr_tcl_web_output()),
            width: w,
            height: h,
            pixels,
        }, [pixels.buffer]);
    };
});
