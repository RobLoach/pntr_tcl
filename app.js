/**
 * The pntr_tcl sandbox: runs the script in worker.js, and draws the image it makes on the canvas.
 */
const sample = document.getElementById("sample");
const script = document.getElementById("script");
const output = document.getElementById("output");
const canvas = document.getElementById("canvas");
const width = document.getElementById("width");
const height = document.getElementById("height");
const runButton = document.getElementById("run");
const downloadButton = document.getElementById("download");

const worker = new Worker("worker.js");
let samples = [];
let running = false;
let queued = false;

function run() {
    if (running) {
        queued = true;
        return;
    }
    running = true;
    runButton.setAttribute("aria-busy", "true");

    // The script goes in the link, so it can be shared.
    history.replaceState(null, "", "#" + encodeURIComponent(script.value));
    worker.postMessage({
        script: script.value,
        width: parseInt(width.value, 10) || 256,
        height: parseInt(height.value, 10) || 256,
    });
}

function loadSample(name) {
    const found = samples.find((s) => s.name === name);
    if (found) {
        sample.value = found.name;
        script.value = found.script;
        run();
    }
}

worker.onmessage = (event) => {
    const data = event.data;
    if (data.type === "ready") {
        samples = data.samples;
        for (const s of samples) {
            sample.add(new Option(s.name, s.name));
        }
        runButton.disabled = false;
        downloadButton.disabled = false;

        // The script from the link, or the face.
        const hash = location.hash.slice(1);
        if (hash) {
            sample.selectedIndex = -1;
            script.value = decodeURIComponent(hash);
            run();
        }
        else {
            loadSample(samples.some((s) => s.name === "face.tcl") ? "face.tcl" : samples[0].name);
        }
        return;
    }

    running = false;
    runButton.removeAttribute("aria-busy");
    if (data.width > 0 && data.height > 0) {
        canvas.width = data.width;
        canvas.height = data.height;
        const pixels = new Uint8ClampedArray(data.pixels.buffer);
        canvas.getContext("2d").putImageData(new ImageData(pixels, data.width, data.height), 0, 0);
    }
    output.classList.toggle("error", !data.succeeded);
    output.textContent = data.output + (data.succeeded ? "" : "error: " + data.error);
    if (!output.textContent) {
        output.textContent = "Done, " + data.width + "x" + data.height + ".";
    }
    if (queued) {
        queued = false;
        run();
    }
};

worker.onerror = (event) => {
    running = false;
    runButton.removeAttribute("aria-busy");
    output.classList.add("error");
    output.textContent = "error: " + event.message;
};

sample.addEventListener("change", () => loadSample(sample.value));
runButton.addEventListener("click", run);

// Each change runs it again. One that comes in while it's running waits for it, so only the latest runs next.
script.addEventListener("input", run);
script.addEventListener("keydown", (event) => {
    if (event.key === "Enter" && (event.ctrlKey || event.metaKey)) {
        event.preventDefault();
        run();
    }
});
width.addEventListener("input", run);
height.addEventListener("input", run);
downloadButton.addEventListener("click", () => {
    canvas.toBlob((blob) => {
        const link = document.createElement("a");
        link.href = URL.createObjectURL(blob);
        link.download = (sample.value || "sandbox.tcl").replace(/\.tcl$/, "") + ".png";
        link.click();
        URL.revokeObjectURL(link.href);
    });
});

// The command reference, from the README's table of them.
const commands = document.getElementById("commands");

function escapeHtml(text) {
    return text.replace(/[&<>"']/g, (c) => ({ "&": "&amp;", "<": "&lt;", ">": "&gt;", "\"": "&quot;", "'": "&#39;" })[c]);
}

// The README's markdown, with `code` in <code>.
function markdown(text) {
    return escapeHtml(text).replace(/`([^`]+)`/g, "<code>$1</code>");
}

fetch("commands.json").then((response) => response.json()).then((reference) => {
    commands.querySelector("tbody").innerHTML = reference.commands
        .map(([command, description]) => "<tr><td>" + markdown(command) + "</td><td>" + markdown(description) + "</td></tr>")
        .join("");
    document.getElementById("colors").innerHTML = markdown(reference.colors);
});

// Clicking a command puts its name in the script, where the cursor is.
commands.querySelector("tbody").addEventListener("click", (event) => {
    const code = event.target.closest("td:first-child code");
    if (code) {
        script.setRangeText(code.textContent.split(" ")[0] + " ", script.selectionStart, script.selectionEnd, "end");
        script.focus();
        run();
    }
});

// The header's link opens the reference, without changing the link's script.
document.getElementById("commands-link").addEventListener("click", (event) => {
    event.preventDefault();
    commands.open = true;
    commands.scrollIntoView({ behavior: "smooth" });
});
