#!/bin/sh
# Builds the sandbox with Emscripten, and puts the page together in dist/.
set -e
cd "$(dirname "$0")"

emcmake cmake -B build -S . -DCMAKE_BUILD_TYPE=Release
cmake --build build

rm -rf dist
mkdir -p dist
cp index.html app.js worker.js style.css dist/
cp build/pntr_tcl_web.js build/pntr_tcl_web.wasm build/pntr_tcl_web.data dist/
cp node_modules/pico-reloaded/css/pico.min.css dist/
node commands.js ../../README.md > dist/commands.json
